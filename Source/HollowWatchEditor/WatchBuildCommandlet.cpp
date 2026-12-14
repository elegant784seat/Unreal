#include "WatchBuildCommandlet.h"
#include "WatchAnimInstance.h"
#include "WatchArena.h"
#include "WatchMage.h"
#include "WatchMode.h"
#include "WatchZombie.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace.h"
#include "Animation/BlendSpace1D.h"
#include "AnimationGraphSchema.h"
#include "AnimGraphNode_BlendSpacePlayer.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_Slot.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Builders/CubeBuilder.h"
#include "Components/BrushComponent.h"
#include "Editor.h"
#include "Model.h"
#include "Engine/Polys.h"
#include "Engine/SkeletalMesh.h"
#include "Factories/AnimBlueprintFactory.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/SavePackage.h"

namespace
{
    const TCHAR* LevelPath = TEXT("/Game/Maps/WatchCourtyard");

    template <class T>
    T* Asset(const FString& Folder, const FString& Name)
    {
        return LoadObject<T>(nullptr, *(Folder / Name + TEXT(".") + Name), nullptr, LOAD_NoWarn);
    }

    bool Save(UObject& AssetObject)
    {
        UPackage* Package = AssetObject.GetOutermost();
        const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(),
            FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        Args.SaveFlags = SAVE_NoError;
        FAssetRegistryModule::AssetCreated(&AssetObject);
        Package->MarkPackageDirty();
        return UPackage::SavePackage(Package, &AssetObject, *File, Args);
    }

    UAnimSequence* Clip(const FString& Character, const FString& Name)
    {
        return Asset<UAnimSequence>(TEXT("/Game/Characters") / Character, Character + Character + TEXT("_") + Name);
    }

    struct FSample
    {
        const TCHAR* ClipName;
        float X;
        float Y;
    };

    UBlendSpace* BuildBlendSpace(const FString& Character, USkeletalMesh& Mesh, bool bHero)
    {
        const FString Folder = TEXT("/Game/Characters") / Character;
        const FString Name = TEXT("BS_") + Character;
        if (UBlendSpace* Existing = Asset<UBlendSpace>(Folder, Name))
        {
            return Existing;
        }

        UPackage* Package = CreatePackage(*(Folder / Name));
        UClass* BlendClass = bHero ? UBlendSpace::StaticClass() : UBlendSpace1D::StaticClass();
        UBlendSpace* Space = NewObject<UBlendSpace>(Package, BlendClass, *Name, RF_Public | RF_Standalone);
        Space->SetSkeleton(Mesh.GetSkeleton());
        Space->SetPreviewMesh(&Mesh);
        for (int32 Axis = 0; Axis < (bHero ? 2 : 1); ++Axis)
        {
            FBlendParameter& Parameter = const_cast<FBlendParameter&>(Space->GetBlendParameter(Axis));
            Parameter.DisplayName = Axis == 0 ? TEXT("Forward speed") : TEXT("Right speed");
            Parameter.Min = bHero ? -405 : 0;
            Parameter.Max = bHero ? 405 : 342;
            Parameter.GridNum = bHero ? 8 : 6;
        }
        const FSample HeroSamples[] = {
            { TEXT("Idle"), 0, 0 },
            { TEXT("Walking"), 194, 0 }, { TEXT("WalkBack"), -194, 0 },
            { TEXT("WalkLeft"), 0, -194 }, { TEXT("WalkRight"), 0, 194 },
            { TEXT("Running"), 405, 0 }, { TEXT("RunBack"), -405, 0 },
            { TEXT("RunLeft"), 0, -405 }, { TEXT("RunRight"), 0, 405 }
        };
        const FSample ZombieSamples[] = {
            { TEXT("Idle"), 0, 0 }, { TEXT("DragMove"), 102, 0 },
            { TEXT("Walk"), 182, 0 }, { TEXT("Running"), 342, 0 }
        };
        const TArrayView<const FSample> Samples = bHero ? MakeArrayView(HeroSamples) : MakeArrayView(ZombieSamples);
        for (const FSample& Sample : Samples)
        {
            UAnimSequence* Sequence = Clip(Character, Sample.ClipName);
            if (!Sequence || Space->AddSample(Sequence, FVector(Sample.X, Sample.Y, 0)) == INDEX_NONE)
            {
                UE_LOG(LogTemp, Error, TEXT("Missing/invalid sample %s / %s"), *Character, Sample.ClipName);
                return nullptr;
            }
        }
        Space->ResampleData();
        Space->PostEditChange();
        return Save(*Space) ? Space : nullptr;
    }

    UEdGraphPin* Pin(UEdGraphNode& Node, EEdGraphPinDirection Direction, bool bPose)
    {
        for (UEdGraphPin* Candidate : Node.Pins)
        {
            if (Candidate->Direction == Direction && (!bPose || UAnimationGraphSchema::IsPosePin(Candidate->PinType)))
            {
                return Candidate;
            }
        }
        return nullptr;
    }

    bool WireSpeed(UEdGraph& Graph, UEdGraphNode& Player, FName Property, FName Input, int32 Y)
    {
        FGraphNodeCreator<UK2Node_VariableGet> Creator(Graph);
        UK2Node_VariableGet* Getter = Creator.CreateNode();
        Getter->VariableReference.SetSelfMember(Property);
        Getter->NodePosX = -680;
        Getter->NodePosY = Y;
        Creator.Finalize();
        UEdGraphPin* Target = Player.FindPin(Input);
        return Target && Graph.GetSchema()->TryCreateConnection(Getter->GetValuePin(), Target);
    }

    UAnimBlueprint* BuildAnimGraph(const FString& Character, USkeletalMesh& Mesh, UBlendSpace& Space, bool bHero)
    {
        const FString Folder = TEXT("/Game/Characters") / Character;
        const FString Name = TEXT("ABP_") + Character;
        if (UAnimBlueprint* Existing = Asset<UAnimBlueprint>(Folder, Name))
        {
            return Existing;
        }

        UPackage* Package = CreatePackage(*(Folder / Name));
        UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
        Factory->ParentClass = UWatchAnimInstance::StaticClass();
        Factory->TargetSkeleton = Mesh.GetSkeleton();
        Factory->PreviewSkeletalMesh = &Mesh;
        UAnimBlueprint* BP = Cast<UAnimBlueprint>(Factory->FactoryCreateNew(UAnimBlueprint::StaticClass(),
            Package, *Name, RF_Public | RF_Standalone, nullptr, GWarn));
        if (!BP)
        {
            return nullptr;
        }

        UEdGraph& Graph = *BP->FunctionGraphs[0];
        TArray<UAnimGraphNode_Root*> Roots;
        Graph.GetNodesOfClass(Roots);
        if (Roots.Num() != 1)
        {
            return nullptr;
        }

        FGraphNodeCreator<UAnimGraphNode_BlendSpacePlayer> PlayerCreator(Graph);
        UAnimGraphNode_BlendSpacePlayer* Player = PlayerCreator.CreateNode();
        Player->SetAnimationAsset(&Space);
        Player->NodePosX = -430;
        Player->NodePosY = 0;
        PlayerCreator.Finalize();

        FGraphNodeCreator<UAnimGraphNode_Slot> SlotCreator(Graph);
        UAnimGraphNode_Slot* Slot = SlotCreator.CreateNode();
        Slot->Node.SlotName = TEXT("DefaultSlot");
        Slot->Node.bAlwaysUpdateSourcePose = true;
        Slot->NodePosX = -165;
        Slot->NodePosY = 0;
        SlotCreator.Finalize();

        Roots[0]->NodePosX = 105;
        Roots[0]->NodePosY = 0;
        const UEdGraphSchema* Schema = Graph.GetSchema();
        if (!Schema->TryCreateConnection(Pin(*Player, EGPD_Output, true), Pin(*Slot, EGPD_Input, true)) ||
            !Schema->TryCreateConnection(Pin(*Slot, EGPD_Output, true), Pin(*Roots[0], EGPD_Input, true)) ||
            !WireSpeed(Graph, *Player, TEXT("ForwardSpeed"), TEXT("X"), 40) ||
            (bHero && !WireSpeed(Graph, *Player, TEXT("RightSpeed"), TEXT("Y"), 100)))
        {
            UE_LOG(LogTemp, Error, TEXT("Could not wire AnimGraph for %s"), *Character);
            return nullptr;
        }

        FKismetEditorUtilities::CompileBlueprint(BP);
        return BP->Status != BS_Error && Save(*BP) ? BP : nullptr;
    }

    UBlueprint* CreateBlueprint(const FString& Folder, const FString& Name, UClass* Base)
    {
        return FKismetEditorUtilities::CreateBlueprint(Base, CreatePackage(*(Folder / Name)), *Name,
            BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());
    }

    bool SetAsset(UObject& Object, const TCHAR* PropertyName, UObject* Value)
    {
        if (FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Object.GetClass(), PropertyName))
        {
            if (Value)
            {
                Property->SetObjectPropertyValue_InContainer(&Object, Value);
                return true;
            }
        }
        UE_LOG(LogTemp, Error, TEXT("Could not assign %s on %s"), PropertyName, *Object.GetName());
        return false;
    }

    UClass* BuildCharacter(const FString& Character, bool bHero)
    {
        const FString Folder = TEXT("/Game/Characters") / Character;
        const FString Name = bHero ? TEXT("BP_Mage") : TEXT("BP_Zombie");
        if (UBlueprint* Existing = Asset<UBlueprint>(Folder, Name))
        {
            return Existing->GeneratedClass;
        }

        USkeletalMesh* Mesh = Asset<USkeletalMesh>(Folder, Character);
        if (!Mesh)
        {
            return nullptr;
        }
        const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
        UE_LOG(LogTemp, Display, TEXT("%s mesh bounds %s"), *Character, *Mesh->GetBounds().ToString());
        for (const FMeshBoneInfo& Bone : Skeleton.GetRefBoneInfo())
        {
            if (Bone.Name.ToString().EndsWith(TEXT("RightHand")) || Bone.ParentIndex == INDEX_NONE)
            {
                UE_LOG(LogTemp, Display, TEXT("%s bone %s"), *Character, *Bone.Name.ToString());
            }
        }

        UBlendSpace* Space = BuildBlendSpace(Character, *Mesh, bHero);
        UAnimBlueprint* Animation = Space ? BuildAnimGraph(Character, *Mesh, *Space, bHero) : nullptr;
        if (!Animation)
        {
            return nullptr;
        }

        UBlueprint* BP = CreateBlueprint(Folder, Name, bHero ? AWatchMage::StaticClass() : AWatchZombie::StaticClass());
        UObject& Defaults = *BP->GeneratedClass->GetDefaultObject();
        bool bOk = SetAsset(Defaults, TEXT("CharacterMesh"), Mesh) &&
            SetAsset(Defaults, TEXT("CharacterAnimation"), Animation->GeneratedClass) &&
            SetAsset(Defaults, TEXT("DeathAnimation"), Clip(Character, bHero ? TEXT("Death") : TEXT("FallBack")));
        if (bHero)
        {
            bOk &= SetAsset(Defaults, TEXT("FireAnimation"), Clip(Character, TEXT("SpellCast")));
            bOk &= SetAsset(Defaults, TEXT("FrostAnimation"), Clip(Character, TEXT("SpellBurst")));
        }
        else
        {
            bOk &= SetAsset(Defaults, TEXT("SwingAnimation"), Clip(Character, TEXT("HitRight")));
            bOk &= SetAsset(Defaults, TEXT("RoarAnimation"), Clip(Character, TEXT("Roar")));
            bOk &= SetAsset(Defaults, TEXT("StaggerAnimation"), Clip(Character, TEXT("FallForward")));
            bOk &= SetAsset(Defaults, TEXT("RoarSound"), Asset<USoundBase>(TEXT("/Game/Audio"), TEXT("S_Roar")));
        }
        return bOk && Save(*BP) ? BP->GeneratedClass : nullptr;
    }

    UClass* BuildMode(UClass& Hero, UClass& Zombie)
    {
        const FString Folder = TEXT("/Game/Blueprints");
        const FString Name = TEXT("BP_WatchMode");
        if (UBlueprint* Existing = Asset<UBlueprint>(Folder, Name))
        {
            return Existing->GeneratedClass;
        }

        UBlueprint* BP = CreateBlueprint(Folder, Name, AWatchMode::StaticClass());
        AWatchMode* Defaults = BP->GeneratedClass->GetDefaultObject<AWatchMode>();
        Defaults->DefaultPawnClass = &Hero;
        Defaults->ZombieClass = &Zombie;
        return Save(*BP) ? BP->GeneratedClass : nullptr;
    }

    bool BuildMap(UClass& Mode)
    {
        if (FPackageName::DoesPackageExist(LevelPath))
        {
            return true;
        }

        UWorld* World = UEditorLoadingAndSavingUtils::NewBlankMap(false);
        if (!World)
        {
            return false;
        }
        World->GetWorldSettings()->DefaultGameMode = &Mode;
        AWatchArena* Arena = World->SpawnActor<AWatchArena>(FVector::ZeroVector, FRotator::ZeroRotator);
        Arena->SetActorLabel(TEXT("Courtyard geometry and lighting"));
        World->SpawnActor<APlayerStart>(FVector(-1130, 0, 94), FRotator(-9, 0, 0));

        ANavMeshBoundsVolume* Volume = World->SpawnActor<ANavMeshBoundsVolume>(FVector(0,0,180), FRotator::ZeroRotator);
        Volume->Brush = NewObject<UModel>(Volume, NAME_None, RF_Transactional);
        Volume->Brush->Initialize(Volume, false);
        Volume->GetBrushComponent()->Brush = Volume->Brush;
        UCubeBuilder* Builder = NewObject<UCubeBuilder>(Volume);
        Builder->X = 5140;
        Builder->Y = 4300;
        Builder->Z = 620;
        Volume->BrushBuilder = Builder;
        Builder->Build(World, Volume);
        Volume->GetBrushComponent()->BuildSimpleBrushCollision();
        Volume->GetBrushComponent()->UpdateBounds();
        UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
        if (!Nav)
        {
            UE_LOG(LogTemp, Error, TEXT("The courtyard has no navigation system."));
            return false;
        }
        Nav->OnNavigationBoundsUpdated(Volume);
        // The commandlet saves the map before the editor's next tick.
        Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
        Nav->Tick(0.0f);
        Nav->Build();

        const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
            World, FVector(-1130, 0, 94), FVector(440, -300, 94));
        if (!Path || !Path->IsValid() || Path->IsPartial())
        {
            UE_LOG(LogTemp, Error, TEXT("Could not build a complete route across the courtyard."));
            return false;
        }
        return UEditorLoadingAndSavingUtils::SaveMap(World, LevelPath);
    }
}

UWatchBuildCommandlet::UWatchBuildCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UWatchBuildCommandlet::Main(const FString& Params)
{
    UClass* Hero = BuildCharacter(TEXT("Hero"), true);
    UClass* Zombie = BuildCharacter(TEXT("Zombie"), false);
    UClass* Mode = Hero && Zombie ? BuildMode(*Hero, *Zombie) : nullptr;
    return Mode && BuildMap(*Mode) ? 0 : 1;
}

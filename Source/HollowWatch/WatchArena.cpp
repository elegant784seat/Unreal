#include "WatchArena.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AWatchArena::AWatchArena()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Courtyard")));
    RootComponent->SetMobility(EComponentMobility::Static);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Cube = Shape.Object;
    const auto FindMaterial = [](const TCHAR* Name)
    {
        const FString Path = FString::Printf(TEXT("/Game/Art/%s.%s"), Name, Name);
        return LoadObject<UMaterialInterface>(nullptr, *Path);
    };
    UMaterialInterface* Ground = FindMaterial(TEXT("MI_Courtyard"));
    UMaterialInterface* Wall = FindMaterial(TEXT("MI_Basalt"));
    UMaterialInterface* Cap = FindMaterial(TEXT("MI_StoneEdge"));
    UMaterialInterface* Seal = FindMaterial(TEXT("MI_Seal"));
    FlameMaterial = FindMaterial(TEXT("MI_Brazier"));

    Stone(TEXT("CourtyardFloor"), FVector(0,0,-38), FVector(5250, 4350, 76), Ground);
    Stone(TEXT("NorthWall"), FVector(0,2120,150), FVector(5100,105,300), Wall);
    Stone(TEXT("SouthWall"), FVector(0,-2120,150), FVector(5100,105,300), Wall);
    Stone(TEXT("EastWall"), FVector(2520,0,150), FVector(105,4300,300), Wall);
    Stone(TEXT("WestWall"), FVector(-2520,0,150), FVector(105,4300,300), Wall);
    Stone(TEXT("NorthCoping"), FVector(0,2120,308), FVector(5160,138,26), Cap);
    Stone(TEXT("SouthCoping"), FVector(0,-2120,308), FVector(5160,138,26), Cap);
    Stone(TEXT("EastCoping"), FVector(2520,0,308), FVector(138,4260,26), Cap);
    Stone(TEXT("WestCoping"), FVector(-2520,0,308), FVector(138,4260,26), Cap);

    Stone(TEXT("EastGate_LeftTower"), FVector(2402,-425,268), FVector(218,245,536), Wall);
    Stone(TEXT("EastGate_RightTower"), FVector(2402,425,268), FVector(218,245,536), Wall);
    Stone(TEXT("EastGate_LeftCornice"), FVector(2402,-425,541), FVector(263,280,32), Cap);
    Stone(TEXT("EastGate_RightCornice"), FVector(2402,425,541), FVector(263,280,32), Cap);
    Stone(TEXT("EastGate_Architrave"), FVector(2399,0,367), FVector(136,690,74), Wall);
    Stone(TEXT("EastGate_Crown"), FVector(2399,0,410), FVector(172,745,25), Cap);
    Stone(TEXT("EastGate_Crest"), FVector(2308,0,420), FVector(67,110,110), Cap, 15, false);
    Stone(TEXT("EastGate_Rune"), FVector(2272,0,420), FVector(3,27,83), Seal, 0, false);
    Lamp(TEXT("EastGateLight"), FVector(2235,0,290), FLinearColor(0.21f,0.64f,1.0f), 5800, 775);

    const FVector Bastions[] = {
        { -660, -650, 0 }, { -660, 650, 0 }, { 790, -650, 0 }, { 790, 650, 0 },
        { -1620, -1170, 0 }, { -1670, 1180, 0 }, { 1730, -1060, 0 }, { 1720, 1080, 0 }
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Bastions); ++Index)
    {
        const FVector P = Bastions[Index];
        const float Height = Index < 4 ? 235 : 390;
        Stone(*FString::Printf(TEXT("Pier_%d"), Index), P + FVector(0,0,Height * 0.5f),
            FVector(148,148,Height), Wall, 45);
        Stone(*FString::Printf(TEXT("PierBase_%d"), Index), P + FVector(0,0,23),
            FVector(188,188,46), Cap, 45);
        Stone(*FString::Printf(TEXT("PierCap_%d"), Index), P + FVector(0,0,Height + 10),
            FVector(185,185,24), Cap, 45);
    }

    const float Sign[] = {-1.0f, 1.0f};
    for (int32 Side = 0; Side < 2; ++Side)
    {
        const float S = Sign[Side];
        Stone(*FString::Printf(TEXT("BrokenScreen_%d"), Side), FVector(-90,S*1120,79),
            FVector(690,100,158), Wall, S*11.0f);
        Stone(*FString::Printf(TEXT("ScreenLedge_%d"), Side), FVector(-90,S*1120,164),
            FVector(720,126,14), Cap, S*11.0f);
        Stone(*FString::Printf(TEXT("Sarcophagus_%d"), Side), FVector(1390,S*1400,49),
            FVector(330,145,98), Wall, -S*27.0f);
        Stone(*FString::Printf(TEXT("SarcophagusLid_%d"), Side), FVector(1390,S*1400,103),
            FVector(349,162,20), Cap, -S*27.0f);
        for (int32 Index = 0; Index < 7; ++Index)
        {
            const float X = (Index - 3) * 700;
            Stone(*FString::Printf(TEXT("Buttress_%d_%d"), Side, Index), FVector(X,S*2094,169),
                FVector(119,185,338), Cap);
        }
    }

    for (int32 Mark = 0; Mark < 48; ++Mark)
    {
        const float Yaw = Mark * 7.5f;
        const FVector Ray = FRotator(0,Yaw,0).Vector();
        const FVector Pos = Ray * 526 + FVector(0,0,2);
        Stone(*FString::Printf(TEXT("SealArc_%d"), Mark), Pos, FVector(14,65,3), Seal, Yaw, false);
        if (Mark % 4 == 0)
        {
            Stone(*FString::Printf(TEXT("SealMark_%d"), Mark), Ray * 600 + FVector(0,0,3),
                FVector(Mark % 12 == 0 ? 93 : 52, 12, 4), Seal, Yaw, false);
        }
    }

    const FVector FirePositions[] = {
        {-2020,-480,0}, {-2020,480,0}, {2040,-650,0}, {2040,650,0},
        {-1240,-1660,0}, {-1240,1660,0}, {630,-1760,0}, {630,1760,0}
    };
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(FirePositions); ++Index)
    {
        Torch(Index, FirePositions[Index]);
    }

    UDirectionalLightComponent* Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moonlight"));
    Moon->SetupAttachment(RootComponent);
    Moon->SetRelativeRotation(FRotator(-47, -38, 0));
    Moon->SetMobility(EComponentMobility::Movable);
    Moon->SetIntensity(2.9f);
    Moon->SetLightColor(FLinearColor(0.52f, 0.72f, 1.0f));

    UDirectionalLightComponent* Fill = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("BlueFill"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetRelativeRotation(FRotator(-34, 138, 0));
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetIntensity(0.75f);
    Fill->SetLightColor(FLinearColor(0.42f, 0.61f, 0.83f));
    Fill->SetCastShadows(false);

    Lamp(TEXT("SealLight"), FVector(100, 50, 165), FLinearColor(0.12f,0.70f,0.86f), 3700, 860);
    Lamp(TEXT("EntryLight"), FVector(-1080, 130, 210), FLinearColor(0.34f,0.69f,1.0f), 2600, 880);
    UExponentialHeightFogComponent* Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("NightMist"));
    Fog->SetupAttachment(RootComponent);
    Fog->SetFogDensity(0.019f);
    Fog->SetFogHeightFalloff(0.23f);
    Fog->SetFogInscatteringColor(FLinearColor(0.055f,0.085f,0.14f));
    Fog->SetStartDistance(470);
}

void AWatchArena::Stone(const TCHAR* Name, FVector Location, FVector Size, UMaterialInterface* Material,
    float Yaw, bool bBlocking)
{
    UStaticMeshComponent* StoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
    StoneMesh->SetupAttachment(RootComponent);
    StoneMesh->SetMobility(EComponentMobility::Static);
    StoneMesh->SetStaticMesh(Cube);
    StoneMesh->SetRelativeLocation(Location);
    StoneMesh->SetRelativeRotation(FRotator(0, Yaw, 0));
    StoneMesh->SetRelativeScale3D(Size / 100.0f);
    StoneMesh->SetMaterial(0, Material);
    StoneMesh->SetCollisionProfileName(bBlocking ? TEXT("BlockAll") : TEXT("NoCollision"));
    StoneMesh->SetCanEverAffectNavigation(bBlocking);
    StoneMesh->SetCastShadow(bBlocking);
}

void AWatchArena::Lamp(const TCHAR* Name, FVector Location, FLinearColor Colour, float Power, float Radius, bool bShadow)
{
    UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(FName(Name));
    Light->SetupAttachment(RootComponent);
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetRelativeLocation(Location);
    Light->SetIntensity(Power);
    Light->SetAttenuationRadius(Radius);
    Light->SetLightColor(Colour);
    Light->SetCastShadows(bShadow);
}

void AWatchArena::Torch(int32 Index, FVector Position)
{
    Stone(*FString::Printf(TEXT("BrazierPlinth_%d"), Index), Position + FVector(0,0,70),
        FVector(65,65,140), nullptr, 45);
    Stone(*FString::Printf(TEXT("BrazierBowl_%d"), Index), Position + FVector(0,0,148),
        FVector(110,110,24), nullptr, 45);
    Stone(*FString::Printf(TEXT("BrazierFlame_%d"), Index), Position + FVector(0,0,178),
        FVector(42,42,55), FlameMaterial, 45, false);
    Stone(*FString::Printf(TEXT("BrazierEmber_%d"), Index), Position + FVector(0,0,204),
        FVector(19,19,32), FlameMaterial, 70, false);
    Lamp(*FString::Printf(TEXT("BrazierLight_%d"), Index), Position + FVector(0,0,227),
        FLinearColor(1.0f,0.36f,0.10f), 4800, 930, Index < 2);
}

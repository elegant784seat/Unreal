#include "WatchMagic.h"
#include "WatchMage.h"
#include "WatchZombie.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr float BlastRadius = 345;
    const FLinearColor Ember(1.0f, 0.26f, 0.055f);
    const FLinearColor Gold(1.0f, 0.82f, 0.39f);
    const FLinearColor Ice(0.19f, 0.78f, 1.0f);

    UStaticMesh* ShapeAsset(bool bCrystal)
    {
        return LoadObject<UStaticMesh>(nullptr, bCrystal ?
            TEXT("/Engine/BasicShapes/Cone.Cone") : TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    }

    void Glow(UStaticMeshComponent& Mesh, const FLinearColor& Colour, float Amount)
    {
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(
            nullptr, TEXT("/Game/Art/M_SpellLight.M_SpellLight")))
        {
            UMaterialInstanceDynamic* Instance = Mesh.CreateDynamicMaterialInstance(0, Material);
            Instance->SetVectorParameterValue(TEXT("Tint"), Colour);
            Instance->SetScalarParameterValue(TEXT("Power"), Amount);
        }
    }

    void Sound(AActor& Context, const TCHAR* Asset, const FVector& Position, float Volume)
    {
        if (USoundBase* Wave = LoadObject<USoundBase>(nullptr, Asset))
        {
            UGameplayStatics::PlaySoundAtLocation(&Context, Wave, Position, Volume);
        }
    }

    bool ClearPath(AWatchMage& Mage, const FVector& Origin, const FVector& Target)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellCover), false, &Mage);
        return !Mage.GetWorld()->LineTraceTestByObjectType(Origin, Target,
            FCollisionObjectQueryParams(ECC_WorldStatic), Query);
    }

    TArray<FOverlapResult> Gather(AWatchMage& Mage, const FVector& Origin, float Radius)
    {
        TArray<FOverlapResult> Results;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellTargets), false, &Mage);
        Mage.GetWorld()->OverlapMultiByObjectType(Results, Origin, FQuat::Identity,
            FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius), Query);
        return Results;
    }

    struct FSpark
    {
        UStaticMeshComponent* Mesh = nullptr;
        FVector From;
        FVector To;
        FVector Scale;
    };

    // These meshes only visualise the query. They never participate in collision.
    void Effects(AWatchMage& Mage, const FVector& Origin, const FVector& Forward,
        float Range, float HalfAngle, bool bFrost)
    {
        UWorld* World = Mage.GetWorld();
        AActor* Effect = World->SpawnActor<AActor>(Origin, FRotator::ZeroRotator);
        if (!Effect)
        {
            return;
        }
        USceneComponent* Root = NewObject<USceneComponent>(Effect);
        Effect->SetRootComponent(Root);
        Root->RegisterComponent();
        Effect->SetActorLocation(Origin);

        UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Effect);
        Lamp->SetupAttachment(Root);
        Lamp->SetLightColor(bFrost ? Ice : Ember);
        Lamp->SetIntensity(bFrost ? 6400.0f : 10000.0f);
        Lamp->SetAttenuationRadius(Range * 1.3f);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();

        const float Duration = bFrost ? 0.63f : 0.49f;
        const float Facing = Forward.Rotation().Yaw;
        TArray<FSpark> Sparks;
        FRandomStream Random(547);
        const int32 Count = bFrost ? 36 : 28;
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const float Fraction = float(Index) / (Count - 1);
            const float Yaw = bFrost ? Facing + FMath::Lerp(-HalfAngle, HalfAngle, Fraction) : Fraction * 360;
            const FVector Ray = FRotator(0, Yaw, 0).Vector();
            FVector From = Ray * (bFrost ? 22.0f : 11.0f);
            FVector To = Ray * Range * (Index % 3 == 0 ? 1.0f : Random.FRandRange(0.33f, 0.85f));
            To.Z = bFrost ? Random.FRandRange(-48, 31) : Random.FRandRange(-33, 100);
            if (!ClearPath(Mage, Origin, Origin + To))
            {
                FHitResult Wall;
                World->LineTraceSingleByObjectType(Wall, Origin, Origin + To,
                    FCollisionObjectQueryParams(ECC_WorldStatic));
                To = Wall.ImpactPoint - Origin;
            }

            UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Effect);
            Mesh->SetStaticMesh(ShapeAsset(bFrost));
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(false);
            Mesh->SetupAttachment(Root);
            Mesh->SetRelativeLocation(From);
            Mesh->SetRelativeRotation(bFrost ? FRotator(62, Yaw, 0) : Ray.Rotation());
            Mesh->RegisterComponent();
            Glow(*Mesh, bFrost ? (Index % 4 == 0 ? FLinearColor(0.68f, 1, 1) : Ice) :
                (Index % 3 == 0 ? Gold : Ember), bFrost ? 2.85f : 5.2f);
            const FVector Scale = bFrost ? FVector(0.11, 0.10, Random.FRandRange(0.36, 0.76)) :
                FVector(Random.FRandRange(0.18, 0.56), 0.079, 0.079);
            Mesh->SetRelativeScale3D(Scale);
            Sparks.Add({Mesh, From, To, Scale});
        }

        FTimerHandle Update;
        const float Born = World->GetTimeSeconds();
        World->GetTimerManager().SetTimer(Update, FTimerDelegate::CreateWeakLambda(Effect,
            [Sparks = MoveTemp(Sparks), Lamp, World, Born, Duration, bFrost]
            {
                const float Alpha = FMath::Clamp((World->GetTimeSeconds() - Born) / Duration, 0.0f, 1.0f);
                const float Spread = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, bFrost ? 2.8f : 2.0f);
                Lamp->SetIntensity((bFrost ? 6400.0f : 10000.0f) * FMath::Square(1.0f - Alpha));
                for (const FSpark& Spark : Sparks)
                {
                    Spark.Mesh->SetRelativeLocation(FMath::Lerp(Spark.From, Spark.To, Spread));
                    Spark.Mesh->SetRelativeScale3D(Spark.Scale * FMath::Max(0.01f, 1.0f - Alpha));
                }
            }), 0.025f, true);
        Effect->SetLifeSpan(Duration);
    }
}

AWatchFireball::AWatchFireball()
{
    Shape = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    Shape->InitSphereRadius(15.0f);
    Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Shape->SetCollisionObjectType(ECC_WorldDynamic);
    Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
    Shape->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Shape->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Shape->OnComponentHit.AddDynamic(this, &AWatchFireball::OnHit);
    SetRootComponent(Shape);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
    Core->SetupAttachment(Shape);
    Core->SetStaticMesh(Sphere.Object);
    Core->SetRelativeScale3D(FVector(0.29));
    Core->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Core->SetCastShadow(false);

    Tail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trail"));
    Tail->SetupAttachment(Shape);
    Tail->SetStaticMesh(Sphere.Object);
    Tail->SetRelativeLocation(FVector(-30, 0, 0));
    Tail->SetRelativeScale3D(FVector(0.80, 0.13, 0.13));
    Tail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tail->SetCastShadow(false);

    Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmLight"));
    Light->SetupAttachment(Shape);
    Light->SetLightColor(Ember);
    Light->SetIntensity(5500);
    Light->SetAttenuationRadius(450);
    Light->SetCastShadows(false);

    Projectile = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Flight"));
    Projectile->SetUpdatedComponent(Shape);
    Projectile->InitialSpeed = 1520;
    Projectile->MaxSpeed = 1520;
    Projectile->ProjectileGravityScale = 0;
    Projectile->bRotationFollowsVelocity = true;
    InitialLifeSpan = 3.2f;
}

void AWatchFireball::BeginPlay()
{
    Super::BeginPlay();
    Shape->IgnoreActorWhenMoving(GetOwner(), true);
    Glow(*Core, Gold, 8.0f);
    Glow(*Tail, Ember, 5.0f);
}

void AWatchFireball::Launch(AWatchMage& Mage, const FVector& Origin, const FVector& Direction)
{
    FActorSpawnParameters Params;
    Params.Owner = &Mage;
    Params.Instigator = &Mage;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Mage.GetWorld()->SpawnActor<AWatchFireball>(Origin, Direction.Rotation(), Params);
    Sound(Mage, TEXT("/Game/Audio/S_FireCast.S_FireCast"), Origin, 0.64f);
}

void AWatchFireball::OnHit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent,
    FVector NormalImpulse, const FHitResult& Hit)
{
    if (bSpent || Other == GetOwner())
    {
        return;
    }
    bSpent = true;
    Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (AWatchMage* Mage = Cast<AWatchMage>(GetOwner()))
    {
        WatchMagic::Burst(*Mage, GetActorLocation() + Hit.ImpactNormal * 6.0f, Cast<AWatchZombie>(Other));
    }
    Destroy();
}

void WatchMagic::Burst(AWatchMage& Mage, const FVector& Origin, AWatchZombie* DirectHit)
{
    if (DirectHit && !DirectHit->IsDead())
    {
        DirectHit->TakeDamage(100000.0f, FDamageEvent(), Mage.GetController(), &Mage);
    }

    TSet<AWatchZombie*> Affected;
    for (const FOverlapResult& Overlap : Gather(Mage, Origin, BlastRadius))
    {
        AWatchZombie* Zombie = Cast<AWatchZombie>(Overlap.GetActor());
        if (!Zombie || Zombie == DirectHit || Zombie->IsDead() || Affected.Contains(Zombie))
        {
            continue;
        }

        const FVector Target = Zombie->GetActorLocation();
        const float Falloff = 1.0f - FVector::Distance(Origin, Target) / BlastRadius;
        if (Falloff > 0.0f && ClearPath(Mage, Origin, Target))
        {
            Affected.Add(Zombie);
            Zombie->OnBlast(68.0f * Falloff, Mage.GetController(), &Mage);
        }
    }

    Effects(Mage, Origin, FVector::ForwardVector, BlastRadius, 0, false);
    Sound(Mage, TEXT("/Game/Audio/S_FireHit.S_FireHit"), Origin, 0.9f);
}

void WatchMagic::CastFrost(AWatchMage& Mage, const FVector& Origin, const FVector& Forward, float Range, float HalfAngle)
{
    const float MinDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));
    TSet<AWatchZombie*> Affected;
    for (const FOverlapResult& Overlap : Gather(Mage, Origin, Range))
    {
        AWatchZombie* Zombie = Cast<AWatchZombie>(Overlap.GetActor());
        if (!Zombie || Zombie->IsDead() || Affected.Contains(Zombie))
        {
            continue;
        }

        const FVector Target = Zombie->GetActorLocation();
        const FVector Offset = Target - Origin;
        if (Offset.SizeSquared2D() <= FMath::Square(Range) && FMath::Abs(Offset.Z) < 165.0f &&
            FVector::DotProduct(Offset.GetSafeNormal2D(), Forward) >= MinDot && ClearPath(Mage, Origin, Target))
        {
            Affected.Add(Zombie);
            Zombie->OnFrost(Mage.GetController(), &Mage);
        }
    }

    Effects(Mage, Origin, Forward, Range, HalfAngle, true);
    Sound(Mage, TEXT("/Game/Audio/S_Frost.S_Frost"), Origin, 0.86f);
}

#include "WatchZombie.h"
#include "WatchMage.h"
#include "WatchMode.h"
#include "AIController.h"
#include "Components/SphereComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AWatchZombie::AWatchZombie()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    AIControllerClass = AAIController::StaticClass();
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0, 620, 0);
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

    Claw = CreateDefaultSubobject<USphereComponent>(TEXT("RightClaw"));
    Claw->SetupAttachment(GetMesh());
    Claw->InitSphereRadius(38.0f);
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Claw->SetCollisionObjectType(ECC_WorldDynamic);
    Claw->SetCollisionResponseToAllChannels(ECR_Ignore);
    Claw->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Claw->SetGenerateOverlapEvents(true);
    Claw->OnComponentBeginOverlap.AddDynamic(this, &AWatchZombie::OnClawOverlap);
}

void AWatchZombie::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (GetMesh()->DoesSocketExist(TEXT("RightHand")))
    {
        Claw->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetIncludingScale, TEXT("RightHand"));
    }
}

void AWatchZombie::SetState(EWatchZombieState Next)
{
    if (State != Next)
    {
        State = Next;
        NextPathAt = 0.0f;
    }
}

void AWatchZombie::StopHere()
{
    if (AAIController* AI = Cast<AAIController>(GetController()))
    {
        AI->StopMovement();
    }
    GetCharacterMovement()->StopMovementImmediately();
}

bool AWatchZombie::CanSee(const AWatchMage& Mage) const
{
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ClawSight), false, this);
    return !GetWorld()->LineTraceTestByObjectType(GetActorLocation(), Mage.GetActorLocation(),
        FCollisionObjectQueryParams(ECC_WorldStatic), Query);
}

void AWatchZombie::Pursue(AWatchMage& Mage, float Speed, float Now)
{
    GetCharacterMovement()->MaxWalkSpeed = Speed;
    if (Now >= NextPathAt)
    {
        NextPathAt = Now + 0.33f;
        if (AAIController* AI = Cast<AAIController>(GetController()))
        {
            AI->MoveToActor(&Mage, 57.0f, false, true, true, nullptr, true);
        }
    }
}

void AWatchZombie::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsDead())
    {
        return;
    }

    AWatchMage* Mage = Cast<AWatchMage>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Mage || Mage->IsDead())
    {
        if (State != EWatchZombieState::Idle)
        {
            CloseClaw();
            StopAction();
            StopHere();
            SetState(EWatchZombieState::Idle);
        }
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    const float Distance = FVector::Dist2D(GetActorLocation(), Mage->GetActorLocation());
    if (Now < StunnedUntil)
    {
        return;
    }
    if (State == EWatchZombieState::Stunned)
    {
        StopAction(0.15f);
    }
    if (State == EWatchZombieState::Swing && Now < ActionEnds)
    {
        UpdateSwing(Now);
        return;
    }
    if (State == EWatchZombieState::Roar && Now < ActionEnds)
    {
        return;
    }
    CloseClaw();

    bAwake |= Distance <= DetectionRadius;
    if (!bAwake)
    {
        return;
    }

    const bool bSlowed = Now < SlowedUntil;
    const bool bInReach = Distance <= AttackRange &&
        FMath::Abs(GetActorLocation().Z - Mage->GetActorLocation().Z) <= 95.0f && CanSee(*Mage);
    const FVector Facing = Mage->GetActorLocation() - GetActorLocation();
    if (bInReach && Now >= NextSwingAt)
    {
        SetActorRotation(FRotator(0, Facing.Rotation().Yaw, 0));
        StartSwing(Now);
        return;
    }

    if (!bSlowed && !bHasRoared && !bEnraged && Distance <= RoarRadius && CanSee(*Mage))
    {
        bHasRoared = true;
        bEnraged = true;
        StopHere();
        SetActorRotation(FRotator(0, Facing.Rotation().Yaw, 0));
        SetState(EWatchZombieState::Roar);
        ActionEnds = Now + PlayAction(RoarAnimation, 1.45f) * 0.78f;
        if (RoarSound)
        {
            UGameplayStatics::PlaySoundAtLocation(this, RoarSound, GetActorLocation(), 0.7f);
        }
        return;
    }

    SetState(bSlowed ? EWatchZombieState::Slowed :
        bEnraged ? EWatchZombieState::Rush : EWatchZombieState::Stalk);
    Pursue(*Mage, bSlowed ? FrostSpeed : bEnraged ? RushSpeed : WalkSpeed, Now);
}

void AWatchZombie::StartSwing(float Now)
{
    StopHere();
    SetState(EWatchZombieState::Swing);
    bDidSwingDamage = false;
    const float Duration = PlayAction(SwingAnimation, 1.2f);
    ActionEnds = Now + Duration * 0.90f;
    ClawOpensAt = Now + Duration * 0.27f;
    ClawClosesAt = Now + Duration * 0.60f;
    NextSwingAt = ActionEnds + 0.28f;
}

void AWatchZombie::UpdateSwing(float Now)
{
    if (Now >= ClawOpensAt && Now < ClawClosesAt)
    {
        OpenClaw();
        if (!bDidSwingDamage)
        {
            TArray<AActor*> Overlaps;
            Claw->GetOverlappingActors(Overlaps, AWatchMage::StaticClass());
            for (AActor* Other : Overlaps)
            {
                TryClawHit(Other);
            }
        }
    }
    else
    {
        CloseClaw();
    }
}

void AWatchZombie::OpenClaw()
{
    if (!bClawOpen)
    {
        bClawOpen = true;
        Claw->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
}

void AWatchZombie::CloseClaw()
{
    if (bClawOpen)
    {
        bClawOpen = false;
        Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}

void AWatchZombie::OnClawOverlap(UPrimitiveComponent* Component, AActor* Other,
    UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
    TryClawHit(Other);
}

void AWatchZombie::TryClawHit(AActor* Other)
{
    AWatchMage* Mage = Cast<AWatchMage>(Other);
    if (bClawOpen && !bDidSwingDamage && Mage && !Mage->IsDead() && CanSee(*Mage))
    {
        bDidSwingDamage = true;
        UGameplayStatics::ApplyDamage(Mage, AttackDamage, GetController(), this, nullptr);
    }
}

void AWatchZombie::OnBlast(float Damage, AController* Instigator, AActor* Source)
{
    if (IsDead())
    {
        return;
    }

    // Only the projectile's direct impact can kill at the moment of detonation.
    TakeDamage(FMath::Min(Damage, FMath::Max(0.0f, Health - 1.0f)), FDamageEvent(), Instigator, Source);
    bAwake = true;
    bEnraged = GetWorld()->GetTimeSeconds() >= SlowedUntil;
    CloseClaw();
    StopHere();
    StunnedUntil = GetWorld()->GetTimeSeconds() + 0.57f;
    SetState(EWatchZombieState::Stunned);
    PlayAction(StaggerAnimation, 1.65f);
}

void AWatchZombie::OnFrost(AController* Instigator, AActor* Source)
{
    if (IsDead() || TakeDamage(22.0f, FDamageEvent(), Instigator, Source) <= 0.0f || IsDead())
    {
        return;
    }

    const float Now = GetWorld()->GetTimeSeconds();
    bAwake = true;
    bEnraged = false;
    bHasRoared = true;
    StunnedUntil = Now + 0.92f;
    SlowedUntil = Now + 5.2f;
    CloseClaw();
    StopHere();
    StopAction();
    SetState(EWatchZombieState::Stunned);
}

void AWatchZombie::Die(AController* Instigator)
{
    CloseClaw();
    StopHere();
    Super::Die(Instigator);
    SetState(EWatchZombieState::Dead);
    if (AWatchMode* Mode = GetWorld()->GetAuthGameMode<AWatchMode>())
    {
        Mode->RecordKill();
    }
    SetLifeSpan(9.0f);
}

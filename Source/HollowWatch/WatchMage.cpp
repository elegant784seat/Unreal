#include "WatchMage.h"
#include "WatchMagic.h"
#include "WatchMode.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

AWatchMage::AWatchMage()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCharacterMovement()->MaxWalkSpeed = 405.0f;
    GetCharacterMovement()->JumpZVelocity = 455.0f;
    GetCharacterMovement()->AirControl = 0.34f;

    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(RootComponent);
    CameraArm->TargetArmLength = 400;
    CameraArm->TargetOffset = FVector(0, 0, 74);
    CameraArm->SocketOffset = FVector(0, 62, 0);
    CameraArm->bUsePawnControlRotation = true;
    CameraArm->bEnableCameraLag = true;
    CameraArm->CameraLagSpeed = 16;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    Camera->SetFieldOfView(84.0f);
}

void AWatchMage::BeginPlay()
{
    Super::BeginPlay();
    LookReadyAt = GetWorld()->GetTimeSeconds() + 0.35f;
}

FRotator AWatchMage::AimYaw() const
{
    return FRotator(0, GetControlRotation().Yaw, 0);
}

void AWatchMage::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsDead() && Controller)
    {
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), AimYaw(), DeltaSeconds, 18.0f));
    }
}

void AWatchMage::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("MoveForward", this, &AWatchMage::MoveForward);
    Input->BindAxis("MoveRight", this, &AWatchMage::MoveRight);
    Input->BindAxis("Turn", this, &AWatchMage::LookYaw);
    Input->BindAxis("Look", this, &AWatchMage::LookPitch);
    Input->BindAction("Jump", IE_Pressed, this, &AWatchMage::Jump);
    Input->BindAction("Jump", IE_Released, this, &AWatchMage::StopJumping);
    Input->BindAction("Fire", IE_Pressed, this, &AWatchMage::CastFire);
    Input->BindAction("Frost", IE_Pressed, this, &AWatchMage::CastFrost);
    Input->BindAction("Restart", IE_Pressed, this, &AWatchMage::RestartRun);
}

void AWatchMage::MoveForward(float Value)
{
    if (!IsDead())
    {
        AddMovementInput(AimYaw().Vector(), Value);
    }
}

void AWatchMage::MoveRight(float Value)
{
    if (!IsDead())
    {
        AddMovementInput(FRotationMatrix(AimYaw()).GetUnitAxis(EAxis::Y), Value);
    }
}

bool AWatchMage::CanLook(float Value) const
{
    // Ignore the synthetic pointer-recentring delta when the Mac viewport takes focus.
    return GetWorld()->GetTimeSeconds() >= LookReadyAt && FMath::Abs(Value) < 35.0f;
}

void AWatchMage::LookYaw(float Value)
{
    if (CanLook(Value))
    {
        AddControllerYawInput(Value);
    }
}

void AWatchMage::LookPitch(float Value)
{
    if (CanLook(Value))
    {
        AddControllerPitchInput(Value);
    }
}

void AWatchMage::CastFire() { StartCast(false); }
void AWatchMage::CastFrost() { StartCast(true); }

void AWatchMage::StartCast(bool bFrost)
{
    const float Now = GetWorld()->GetTimeSeconds();
    if (IsDead() || Now < ReadyAt[bFrost] || Now < CastUntil)
    {
        return;
    }

    GetCharacterMovement()->MaxWalkSpeed = 200.0f;
    const float Duration = PlayAction(bFrost ? FrostAnimation : FireAnimation, bFrost ? 1.58f : 1.24f);
    CastUntil = Now + Duration * 0.84f;
    ReadyAt[bFrost] = Now + FMath::Max(bFrost ? FrostCooldown : FireCooldown, Duration * 0.84f);
    GetWorldTimerManager().SetTimer(ReleaseTimer,
        FTimerDelegate::CreateUObject(this, &AWatchMage::ReleaseSpell, bFrost),
        Duration * (bFrost ? 0.43f : 0.39f), false);
    FTimerHandle Recovery;
    GetWorldTimerManager().SetTimer(Recovery, FTimerDelegate::CreateWeakLambda(this, [this]
    {
        if (!IsDead())
        {
            GetCharacterMovement()->MaxWalkSpeed = 405.0f;
        }
    }), Duration * 0.83f, false);
}

void AWatchMage::ReleaseSpell(bool bFrost)
{
    if (IsDead())
    {
        return;
    }

    const FVector Forward = AimYaw().Vector();
    const FVector Right = FRotationMatrix(AimYaw()).GetUnitAxis(EAxis::Y);
    const FVector Centre = GetActorLocation() + FVector(0, 0, 16);
    if (bFrost)
    {
        WatchMagic::CastFrost(*this, Centre, Forward, FrostRange, FrostHalfAngle);
        return;
    }

    const FVector Hand = Centre + Right * 30 + Forward * 46;
    const FVector SightStart = Camera->GetComponentLocation();
    const FVector SightEnd = SightStart + Camera->GetForwardVector() * 5500;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SpellAim), false, this);
    FHitResult Target;
    GetWorld()->LineTraceSingleByChannel(Target, SightStart, SightEnd, ECC_Visibility, Query);

    // Check the release path so the muzzle cannot place a projectile through a wall.
    FHitResult MuzzleBlock;
    const bool bBlocked = GetWorld()->SweepSingleByObjectType(MuzzleBlock, Centre, Hand,
        FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(13), Query);
    if (bBlocked)
    {
        WatchMagic::Burst(*this, MuzzleBlock.ImpactPoint, nullptr);
        return;
    }
    const FVector Aim = ((Target.bBlockingHit ? Target.ImpactPoint : SightEnd) - Hand).GetSafeNormal();
    AWatchFireball::Launch(*this, Hand, FVector::DotProduct(Aim, Forward) > 0.05f ? Aim : Forward);
}

float AWatchMage::SpellCharge(bool bFrost) const
{
    const float Now = GetWorld()->GetTimeSeconds();
    return Now >= ReadyAt[bFrost] ? 1.0f : FMath::Clamp(
        1.0f - (ReadyAt[bFrost] - Now) / (bFrost ? FrostCooldown : FireCooldown), 0.0f, 0.99f);
}

float AWatchMage::HitFlash() const
{
    return FMath::Clamp(1.0f - (GetWorld()->GetTimeSeconds() - LastDamageAt) / 0.32f, 0.0f, 1.0f);
}

float AWatchMage::TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer)
{
    const float Taken = Super::TakeDamage(Amount, Event, Instigator, Causer);
    if (Taken > 0)
    {
        LastDamageAt = GetWorld()->GetTimeSeconds();
    }
    return Taken;
}

void AWatchMage::Die(AController* Instigator)
{
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    StopJumping();
    Super::Die(Instigator);
    if (AWatchMode* Mode = GetWorld()->GetAuthGameMode<AWatchMode>())
    {
        Mode->EndRun();
    }
}

void AWatchMage::RestartRun()
{
    if (IsDead())
    {
        UGameplayStatics::OpenLevel(this, *UGameplayStatics::GetCurrentLevelName(this, true), true);
    }
}

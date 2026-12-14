#include "WatchCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

AWatchCharacter::AWatchCharacter()
{
    GetCapsuleComponent()->InitCapsuleSize(34.0f, 90.0f);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetCharacterMovement()->BrakingDecelerationWalking = 1600.0f;
    GetCharacterMovement()->MaxAcceleration = 1800.0f;
    bUseControllerRotationYaw = false;
}

void AWatchCharacter::ConfigureMesh(USkeletalMesh* Mesh, TSubclassOf<UAnimInstance> AnimClass)
{
    GetMesh()->SetSkeletalMesh(Mesh);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    GetMesh()->SetRelativeRotation(FRotator(0, MeshYaw, 0));
    if (Mesh && Mesh->GetBounds().BoxExtent.Z > 1.0f)
    {
        const float Scale = MeshHeight / (2.0f * Mesh->GetBounds().BoxExtent.Z);
        GetMesh()->SetRelativeScale3D(FVector(Scale));
    }
    GetMesh()->SetAnimInstanceClass(AnimClass);
}

void AWatchCharacter::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (CharacterMesh)
    {
        ConfigureMesh(CharacterMesh, CharacterAnimation);
    }
}

void AWatchCharacter::BeginPlay()
{
    Super::BeginPlay();
    Health = MaxHealth;
}

float AWatchCharacter::TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer)
{
    if (bDead || Amount <= 0.0f)
    {
        return 0.0f;
    }

    const float Taken = FMath::Min(Health, Amount);
    Health -= Taken;
    if (Health <= 0.0f)
    {
        Die(Instigator);
    }
    return Taken;
}

float AWatchCharacter::PlayAction(UAnimSequence* Sequence, float Rate)
{
    if (Sequence && GetMesh()->GetAnimInstance())
    {
        StopAction(0.08f);
        GetMesh()->GetAnimInstance()->PlaySlotAnimationAsDynamicMontage(
            Sequence, TEXT("DefaultSlot"), 0.09f, 0.14f, Rate);
        return Sequence->GetPlayLength() / Rate;
    }
    return 0.8f;
}

void AWatchCharacter::StopAction(float BlendTime)
{
    if (UAnimInstance* Anim = GetMesh()->GetAnimInstance())
    {
        Anim->StopSlotAnimation(BlendTime, TEXT("DefaultSlot"));
    }
}

void AWatchCharacter::Die(AController* Instigator)
{
    bDead = true;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (DeathAnimation)
    {
        GetMesh()->PlayAnimation(DeathAnimation, false);
    }
}

#pragma once

#include "GameFramework/Character.h"
#include "WatchCharacter.generated.h"

class UAnimSequence;
class USkeletalMesh;

UCLASS(Abstract)
class HOLLOWWATCH_API AWatchCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AWatchCharacter();
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;
    bool IsDead() const { return bDead; }
    virtual void OnConstruction(const FTransform& Transform) override;
    float HealthRatio() const { return Health / MaxHealth; }

protected:
    virtual void BeginPlay() override;
    virtual void Die(AController* Instigator);
    float PlayAction(UAnimSequence* Sequence, float Rate = 1.0f);
    void StopAction(float BlendTime = 0.12f);
    void ConfigureMesh(USkeletalMesh* Mesh, TSubclassOf<UAnimInstance> AnimClass);

    UPROPERTY(EditDefaultsOnly, Category="Character", meta=(ClampMin="1"))
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<USkeletalMesh> CharacterMesh;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TSubclassOf<UAnimInstance> CharacterAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> DeathAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    float MeshYaw = -90.0f;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    float MeshHeight = 178.0f;

    float Health = 100.0f;
    bool bDead = false;
};

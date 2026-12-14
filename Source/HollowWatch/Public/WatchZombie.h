#pragma once

#include "WatchCharacter.h"
#include "WatchZombie.generated.h"

class AWatchMage;
class USoundBase;
class USphereComponent;

UENUM(BlueprintType)
enum class EWatchZombieState : uint8
{
    Idle, Stalk, Roar, Rush, Stunned, Slowed, Swing, Dead
};

UCLASS()
class HOLLOWWATCH_API AWatchZombie : public AWatchCharacter
{
    GENERATED_BODY()

public:
    AWatchZombie();
    virtual void Tick(float DeltaSeconds) override;
    void OnBlast(float Damage, AController* Instigator, AActor* Source);
    void OnFrost(AController* Instigator, AActor* Source);
    EWatchZombieState GetState() const { return State; }
    bool IsClawOpen() const { return bClawOpen; }

    UPROPERTY(EditAnywhere, Category="Zombie|Senses", meta=(ClampMin="300"))
    float DetectionRadius = 1600.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Senses", meta=(ClampMin="150"))
    float RoarRadius = 660.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Attack", meta=(ClampMin="60"))
    float AttackRange = 128.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Attack", meta=(ClampMin="1"))
    float AttackDamage = 17.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Movement")
    float WalkSpeed = 182.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Movement")
    float RushSpeed = 342.0f;

    UPROPERTY(EditAnywhere, Category="Zombie|Movement")
    float FrostSpeed = 102.0f;

protected:
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Die(AController* Instigator) override;

private:
    void SetState(EWatchZombieState Next);
    void StopHere();
    void Pursue(AWatchMage& Mage, float Speed, float Now);
    void StartSwing(float Now);
    void UpdateSwing(float Now);
    void OpenClaw();
    void CloseClaw();
    void TryClawHit(AActor* Other);
    bool CanSee(const AWatchMage& Mage) const;

    UFUNCTION()
    void OnClawOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent,
        int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USphereComponent> Claw;

    UPROPERTY(VisibleInstanceOnly, Category="Zombie")
    EWatchZombieState State = EWatchZombieState::Idle;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> SwingAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> RoarAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> StaggerAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Zombie|Audio")
    TObjectPtr<USoundBase> RoarSound;

    float NextPathAt = 0.0f;
    float ActionEnds = 0.0f;
    float ClawOpensAt = 0.0f;
    float ClawClosesAt = 0.0f;
    float NextSwingAt = 0.0f;
    float StunnedUntil = 0.0f;
    float SlowedUntil = 0.0f;
    bool bClawOpen = false;
    bool bDidSwingDamage = false;
    bool bAwake = false;
    bool bHasRoared = false;
    bool bEnraged = false;
};

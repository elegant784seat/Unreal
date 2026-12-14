#pragma once

#include "WatchCharacter.h"
#include "WatchMage.generated.h"

class UCameraComponent;
class USpringArmComponent;

UCLASS()
class HOLLOWWATCH_API AWatchMage : public AWatchCharacter
{
    GENERATED_BODY()

public:
    AWatchMage();
    virtual void Tick(float DeltaSeconds) override;
    float SpellCharge(bool bFrost) const;
    float HitFlash() const;
    virtual float TakeDamage(float Amount, const FDamageEvent& Event, AController* Instigator, AActor* Causer) override;

    UPROPERTY(EditDefaultsOnly, Category="Spells", meta=(ClampMin="0.5"))
    float FireCooldown = 1.25f;

    UPROPERTY(EditDefaultsOnly, Category="Spells", meta=(ClampMin="0.5"))
    float FrostCooldown = 4.0f;

    UPROPERTY(EditDefaultsOnly, Category="Spells")
    float FrostRange = 690.0f;

    UPROPERTY(EditDefaultsOnly, Category="Spells", meta=(ClampMin="5", ClampMax="85"))
    float FrostHalfAngle = 38.0f;

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Die(AController* Instigator) override;

private:
    void MoveForward(float Value);
    void MoveRight(float Value);
    void LookYaw(float Value);
    void LookPitch(float Value);
    bool CanLook(float Value) const;
    void CastFire();
    void CastFrost();
    void StartCast(bool bFrost);
    void ReleaseSpell(bool bFrost);
    void RestartRun();
    FRotator AimYaw() const;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USpringArmComponent> CameraArm;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> FireAnimation;

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimSequence> FrostAnimation;

    FTimerHandle ReleaseTimer;
    float ReadyAt[2] = {};
    float LookReadyAt = 0.0f;
    float CastUntil = 0.0f;
    float LastDamageAt = -100.0f;
};

#pragma once

#include "GameFramework/Actor.h"
#include "WatchMagic.generated.h"

class AWatchMage;
class AWatchZombie;
class UPointLightComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

namespace WatchMagic
{
    void Burst(AWatchMage& Mage, const FVector& Origin, AWatchZombie* DirectHit);
    void CastFrost(AWatchMage& Mage, const FVector& Origin, const FVector& Forward, float Range, float HalfAngle);
}

UCLASS()
class AWatchFireball : public AActor
{
    GENERATED_BODY()

public:
    AWatchFireball();
    virtual void BeginPlay() override;
    static void Launch(AWatchMage& Mage, const FVector& Origin, const FVector& Direction);

private:
    UFUNCTION()
    void OnHit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent,
        FVector NormalImpulse, const FHitResult& Hit);

    UPROPERTY()
    TObjectPtr<USphereComponent> Shape;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Core;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Tail;

    UPROPERTY()
    TObjectPtr<UPointLightComponent> Light;

    UPROPERTY()
    TObjectPtr<UProjectileMovementComponent> Projectile;

    bool bSpent = false;
};

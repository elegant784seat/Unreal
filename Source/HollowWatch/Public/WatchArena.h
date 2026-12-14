#pragma once

#include "GameFramework/Actor.h"
#include "WatchArena.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class HOLLOWWATCH_API AWatchArena : public AActor
{
    GENERATED_BODY()

public:
    AWatchArena();

private:
    void Stone(const TCHAR* Name, FVector Location, FVector Size, UMaterialInterface* Material,
        float Yaw = 0.0f, bool bBlocking = true);
    void Lamp(const TCHAR* Name, FVector Location, FLinearColor Colour, float Power, float Radius,
        bool bShadow = false);
    void Torch(int32 Index, FVector Position);

    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> FlameMaterial;
};

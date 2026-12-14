#pragma once

#include "Animation/AnimInstance.h"
#include "WatchAnimInstance.generated.h"

UCLASS()
class HOLLOWWATCH_API UWatchAnimInstance : public UAnimInstance
{
    GENERATED_BODY()

public:
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;

    UPROPERTY(BlueprintReadOnly, Category="Locomotion")
    float ForwardSpeed = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category="Locomotion")
    float RightSpeed = 0.0f;
};

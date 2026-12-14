#include "WatchAnimInstance.h"
#include "GameFramework/Pawn.h"

void UWatchAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    if (const APawn* Pawn = TryGetPawnOwner())
    {
        const FVector Velocity = Pawn->GetVelocity();
        ForwardSpeed = FVector::DotProduct(Velocity, Pawn->GetActorForwardVector());
        RightSpeed = FVector::DotProduct(Velocity, Pawn->GetActorRightVector());
    }
}

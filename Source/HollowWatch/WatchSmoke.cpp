#include "WatchSmoke.h"

#if !UE_BUILD_SHIPPING
#include "WatchAnimInstance.h"
#include "WatchMage.h"
#include "WatchMode.h"
#include "WatchZombie.h"
#include "Engine/DamageEvents.h"
#include "UnrealClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace
{
    struct FRun
    {
        AWatchMode& Mode;
        AWatchMage& Mage;
        APlayerController& Controller;
        TWeakObjectPtr<AWatchZombie> Direct;
        TWeakObjectPtr<AWatchZombie> Splash;
        TWeakObjectPtr<AWatchZombie> Outside;
        TWeakObjectPtr<AWatchZombie> Claw;
        FVector Start = FVector::ZeroVector;
        int32 Failures = 0;

        void Check(bool bPass, const TCHAR* Description)
        {
            UE_LOG(LogTemp, Display, TEXT("WATCH_SMOKE %s %s"), bPass ? TEXT("PASS") : TEXT("FAIL"), Description);
            Failures += bPass ? 0 : 1;
        }

        void Key(const FKey& Key, bool bPressed)
        {
            Controller.InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0),
                Key, bPressed ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
        }

        AWatchZombie* Spawn(FVector Position)
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            return Mode.GetWorld()->SpawnActor<AWatchZombie>(Mode.ZombieClass, Position, FRotator::ZeroRotator, Params);
        }

        void ParkMage(FVector Position)
        {
            Mage.GetCharacterMovement()->StopMovementImmediately();
            Mage.SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
            Controller.SetControlRotation(FRotator(-3, 0, 0));
        }
    };
}

void RunWatchSmoke(AWatchMode& Mode)
{
    APlayerController* Controller = Mode.GetWorld()->GetFirstPlayerController();
    AWatchMage* Mage = Controller ? Cast<AWatchMage>(Controller->GetPawn()) : nullptr;
    if (!Mage)
    {
        UE_LOG(LogTemp, Error, TEXT("WATCH_SMOKE FAIL no player mage"));
        RequestEngineExit(TEXT("Watch smoke test could not find a player"));
        return;
    }

    const TSharedRef<FRun> Run = MakeShared<FRun>(FRun{Mode, *Mage, *Controller});
    const auto After = [&Mode, Run](float Seconds, TFunction<void(FRun&)> Callback)
    {
        FTimerHandle Timer;
        Mode.GetWorldTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(&Mode,
            [Run, Callback = MoveTemp(Callback)] { Callback(*Run); }), Seconds, false);
    };

    After(1.0f, [](FRun& R)
    {
        FVector Eye;
        FRotator View;
        R.Controller.GetPlayerViewPoint(Eye, View);
        R.Check(FMath::Abs(FRotator::NormalizeAxis(View.Pitch)) < 45.0f,
            TEXT("the default third-person camera looks across the arena"));
        R.ParkMage(FVector(-1130, 0, 94));
        R.Start = R.Mage.GetActorLocation();
        const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
            &R.Mode, FVector(-310, 840, 94), FVector(-310, 1450, 94));
        R.Check(Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num() >= 3,
            TEXT("navigation makes a complete detour around a courtyard wall"));
        R.Check(Cast<UWatchAnimInstance>(R.Mage.GetMesh()->GetAnimInstance()) != nullptr,
            TEXT("mage's Animation Blueprint initialises"));
        R.Key(EKeys::W, true);
    });
    After(1.48f, [](FRun& R)
    {
        const UWatchAnimInstance* Anim = Cast<UWatchAnimInstance>(R.Mage.GetMesh()->GetAnimInstance());
        R.Check(Anim && Anim->ForwardSpeed > 250 && R.Mage.GetActorLocation().X > R.Start.X + 100,
            TEXT("W drives character movement and the forward blend input"));
        R.Key(EKeys::W, false);
        R.Key(EKeys::A, true);
    });
    After(1.94f, [](FRun& R)
    {
        const UWatchAnimInstance* Anim = Cast<UWatchAnimInstance>(R.Mage.GetMesh()->GetAnimInstance());
        R.Check(Anim && Anim->RightSpeed < -250, TEXT("A reaches the left strafe blend input"));
        R.Key(EKeys::A, false);
        R.Key(EKeys::D, true);
    });
    After(2.40f, [](FRun& R)
    {
        const UWatchAnimInstance* Anim = Cast<UWatchAnimInstance>(R.Mage.GetMesh()->GetAnimInstance());
        R.Check(Anim && Anim->RightSpeed > 250, TEXT("D reaches the right strafe blend input"));
        R.Key(EKeys::D, false);
        R.Key(EKeys::S, true);
    });
    After(2.86f, [](FRun& R)
    {
        const UWatchAnimInstance* Anim = Cast<UWatchAnimInstance>(R.Mage.GetMesh()->GetAnimInstance());
        R.Check(Anim && Anim->ForwardSpeed < -250, TEXT("S reaches the backwards blend input"));
        R.Key(EKeys::S, false);
        R.ParkMage(FVector(-1440, 0, 94));
    });
    After(3.20f, [](FRun& R)
    {
        FVector Eye;
        FRotator View;
        R.Controller.GetPlayerViewPoint(Eye, View);
        FVector AimTarget = Eye + View.Vector() * 1010.0f;
        AimTarget.Z = 94.0f;
        R.Direct = R.Spawn(AimTarget);
        R.Splash = R.Spawn(AimTarget + FVector(50, 160, 0));
        R.Outside = R.Spawn(FVector(720, 990, 94));
        for (auto Target : {R.Direct, R.Splash, R.Outside})
        {
            if (Target.IsValid())
            {
                Target->DetectionRadius = 240.0f;
                Target->RoarRadius = 100.0f;
            }
        }
        R.Key(EKeys::LeftMouseButton, true);
    });
    After(3.32f, [](FRun& R)
    {
        R.Key(EKeys::LeftMouseButton, false);
        R.Check(R.Direct.IsValid() && R.Direct->GetState() == EWatchZombieState::Idle,
            TEXT("out-of-radius zombie stays idle during cast wind-up"));
    });
    After(4.32f, [](FRun& R)
    {
        R.Check(R.Direct.IsValid() && R.Direct->IsDead() && R.Mode.GetKills() == 1,
            TEXT("fireball spawned by left mouse kills on direct impact and counts one kill"));
        R.Check(R.Splash.IsValid() && R.Splash->HealthRatio() > 0.0f && R.Splash->HealthRatio() < 1.0f,
            TEXT("blast damages a nearby zombie without killing it"));
        R.Check(R.Outside.IsValid() && R.Outside->HealthRatio() == 1.0f,
            TEXT("a zombie outside the blast takes no damage"));
    });
    After(5.02f, [](FRun& R)
    {
        R.Check(R.Splash.IsValid() && R.Splash->GetState() == EWatchZombieState::Rush,
            TEXT("blast survivor rushes even outside detection radius"));
        R.Key(EKeys::RightMouseButton, true);
    });
    After(5.16f, [](FRun& R) { R.Key(EKeys::RightMouseButton, false); });
    After(5.99f, [](FRun& R)
    {
        if (FParse::Param(FCommandLine::Get(), TEXT("WatchCapture")))
        {
            FScreenshotRequest::RequestScreenshot(TEXT("HollowWatch_Frost.png"), false, false);
        }
    });
    After(6.13f, [](FRun& R)
    {
        R.Check(R.Splash.IsValid() && R.Splash->GetState() == EWatchZombieState::Stunned,
            TEXT("right mouse frost cast stops the charging zombie"));
    });
    After(7.23f, [](FRun& R)
    {
        R.Check(R.Splash.IsValid() && R.Splash->GetState() == EWatchZombieState::Slowed,
            TEXT("frost victim recovers into slow pursuit"));
        if (R.Splash.IsValid())
        {
            R.Splash->Destroy();
        }
        R.ParkMage(FVector(-1440, 0, 94));
        R.Claw = R.Spawn(FVector(-1533, 0, 94));
        R.Check(R.Claw.IsValid() && !R.Claw->IsClawOpen(), TEXT("claw collision starts disabled"));
    });
    After(8.86f, [](FRun& R)
    {
        const bool bSingleHit = R.Mage.HealthRatio() > 0.80f && R.Mage.HealthRatio() < 0.99f;
        R.Check(bSingleHit, TEXT("the animated claw damages the player once during its first swing"));
        R.Mage.TakeDamage(1000, FDamageEvent(), nullptr, nullptr);
        R.Check(R.Mage.IsDead() && R.Mage.GetVelocity().IsNearlyZero() && R.Mode.HasEnded(),
            TEXT("player death stops movement and ends the run"));
    });
    After(9.39f, [](FRun& R)
    {
        R.Check(!R.Claw.IsValid() || !R.Claw->IsClawOpen(), TEXT("claw collision closes when play ends"));
        UE_LOG(LogTemp, Display, TEXT("WATCH_SMOKE complete, %d failures"), R.Failures);
        RequestEngineExit(TEXT("Watch smoke test finished"));
    });
}
#endif

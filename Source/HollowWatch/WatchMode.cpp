#include "WatchMode.h"
#include "WatchHUD.h"
#include "WatchMage.h"
#include "WatchSmoke.h"
#include "WatchZombie.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    const FVector Gates[] = {
        {2140,-1640,94}, {2140,1590,94}, {-690,1800,94}, {450,-1870,94},
        {-2130,-1420,94}, {1230,1820,94}, {-2110,1420,94}, {2090,0,94}
    };
}

AWatchMode::AWatchMode()
{
    DefaultPawnClass = AWatchMage::StaticClass();
    HUDClass = AWatchHUD::StaticClass();
    ZombieClass = AWatchZombie::StaticClass();
}

void AWatchMode::StartPlay()
{
    Super::StartPlay();
    StartedAt = GetWorld()->GetTimeSeconds();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("WatchSmoke")))
    {
        Wave = 1;
        RunWatchSmoke(*this);
        return;
    }
#endif
    RaiseWave();
    GetWorldTimerManager().SetTimer(WaveTimer, this, &AWatchMode::RaiseWave, 17.0f, true);
}

void AWatchMode::RaiseWave()
{
    if (bEnded)
    {
        return;
    }

    ++Wave;
    Spawned.RemoveAll([](const TWeakObjectPtr<AWatchZombie>& Zombie)
    {
        return !Zombie.IsValid() || Zombie->IsDead();
    });

    if (Wave == 1)
    {
        SpawnAt(FVector(440, -300, 94));
        SpawnAt(FVector(580, 350, 94));
        SpawnAt(FVector(1190, 240, 94));
        SpawnAt(FVector(1420, -380, 94));
        SpawnAt(Gates[0]);
        return;
    }

    const APawn* Mage = UGameplayStatics::GetPlayerPawn(this, 0);
    int32 Remaining = FMath::Min(20 - Spawned.Num(), FMath::Min(3 + Wave, 9));
    for (int32 Attempt = 0; Attempt < UE_ARRAY_COUNT(Gates) && Remaining > 0; ++Attempt)
    {
        const FVector Position = Gates[Portal++ % UE_ARRAY_COUNT(Gates)];
        if (!Mage || FVector::DistSquared2D(Mage->GetActorLocation(), Position) >= FMath::Square(490.0f))
        {
            SpawnAt(Position);
            --Remaining;
        }
    }
}

void AWatchMode::SpawnAt(const FVector& Position)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    if (AWatchZombie* Zombie = GetWorld()->SpawnActor<AWatchZombie>(ZombieClass, Position, FRotator::ZeroRotator, Params))
    {
        Zombie->DetectionRadius = DetectionRadius;
        Zombie->RoarRadius = RoarRadius;
        Spawned.Add(Zombie);
    }
}

void AWatchMode::RecordKill()
{
    if (!bEnded)
    {
        ++Kills;
    }
}

void AWatchMode::EndRun()
{
    if (!bEnded)
    {
        FinalTime = Elapsed();
        bEnded = true;
        GetWorldTimerManager().ClearTimer(WaveTimer);
    }
}

float AWatchMode::Elapsed() const
{
    return bEnded ? FinalTime : FMath::Max(0.0f, GetWorld()->GetTimeSeconds() - StartedAt);
}

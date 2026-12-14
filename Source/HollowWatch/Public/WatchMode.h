#pragma once

#include "GameFramework/GameModeBase.h"
#include "WatchMode.generated.h"

class AWatchZombie;

UCLASS()
class HOLLOWWATCH_API AWatchMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AWatchMode();
    virtual void StartPlay() override;
    void RecordKill();
    void EndRun();

    int32 GetKills() const { return Kills; }
    int32 GetWave() const { return Wave; }
    float Elapsed() const;
    bool HasEnded() const { return bEnded; }

    UPROPERTY(EditDefaultsOnly, Category="Waves")
    TSubclassOf<AWatchZombie> ZombieClass;

    UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="300"))
    float DetectionRadius = 1600.0f;

    UPROPERTY(EditDefaultsOnly, Category="Waves", meta=(ClampMin="150"))
    float RoarRadius = 660.0f;

private:
    void RaiseWave();
    void SpawnAt(const FVector& Position);

    FTimerHandle WaveTimer;
    TArray<TWeakObjectPtr<AWatchZombie>> Spawned;
    int32 Kills = 0;
    int32 Wave = 0;
    int32 Portal = 0;
    float StartedAt = 0.0f;
    float FinalTime = 0.0f;
    bool bEnded = false;
};

#pragma once

#include "Commandlets/Commandlet.h"
#include "WatchBuildCommandlet.generated.h"

UCLASS()
class UWatchBuildCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UWatchBuildCommandlet();
    virtual int32 Main(const FString& Params) override;
};

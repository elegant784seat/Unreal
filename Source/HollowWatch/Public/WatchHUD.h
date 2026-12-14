#pragma once

#include "GameFramework/HUD.h"
#include "WatchHUD.generated.h"

UCLASS()
class AWatchHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void Panel(float X, float Y, float W, float H, const FLinearColor& Accent);
    void Label(const FString& Value, float X, float Y, const FLinearColor& Colour, float Scale = 1.0f);
    void Spell(float X, float Y, const FString& Key, const FString& Name, const FLinearColor& Colour, float Charge);
};

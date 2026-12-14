#include "WatchHUD.h"
#include "WatchMage.h"
#include "WatchMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

namespace
{
    const FLinearColor Text(0.88f, 0.93f, 0.97f);
    const FLinearColor Soft(0.57f, 0.69f, 0.76f);
    const FLinearColor Warm(1.0f, 0.49f, 0.21f);
    const FLinearColor Cold(0.32f, 0.84f, 0.99f);
    const FLinearColor Health(0.44f, 0.85f, 0.72f);
    const FLinearColor Base(0.010f, 0.023f, 0.036f, 0.82f);

    FString Clock(float Seconds)
    {
        const int32 Whole = FMath::FloorToInt(Seconds);
        return FString::Printf(TEXT("%02d:%02d"), Whole / 60, Whole % 60);
    }
}

void AWatchHUD::Label(const FString& Value, float X, float Y, const FLinearColor& Colour, float Scale)
{
    DrawText(Value, Colour, X, Y, GEngine->GetSmallFont(), Scale, false);
}

void AWatchHUD::Panel(float X, float Y, float W, float H, const FLinearColor& Accent)
{
    DrawRect(Base, X, Y, W, H);
    DrawRect(Accent, X, Y, 2, H);
}

void AWatchHUD::Spell(float X, float Y, const FString& Key, const FString& Name,
    const FLinearColor& Colour, float Charge)
{
    Panel(X, Y, 163, 54, Colour);
    Label(Key, X + 11, Y + 9, Colour, 0.88f);
    Label(Name, X + 11, Y + 25, Text, 1.08f);
    DrawRect(FLinearColor(0.12f,0.16f,0.2f,1), X, Y + 51, 163, 3);
    DrawRect(Colour, X, Y + 51, 163 * Charge, 3);
}

void AWatchHUD::DrawHUD()
{
    Super::DrawHUD();
    const AWatchMage* Mage = Cast<AWatchMage>(GetOwningPawn());
    const AWatchMode* Mode = GetWorld()->GetAuthGameMode<AWatchMode>();
    if (!Canvas || !Mage || !Mode)
    {
        return;
    }

    const float W = Canvas->ClipX;
    const float H = Canvas->ClipY;
    const float Centre = W * 0.5f;
    const float Middle = H * 0.5f;
    if (Mage->HitFlash() > 0)
    {
        DrawRect(FLinearColor(0.6f,0.04f,0.045f,Mage->HitFlash()*0.16f), 0, 0, W, H);
    }

    const float HP = Mage->HealthRatio();
    const FLinearColor HealthColour = HP < 0.3f ? Warm : Health;
    Panel(25, 24, 215, 72, HealthColour);
    Label(TEXT("H O L L O W   W A T C H"), 37, 34, Text, 1.15f);
    Label(FString::Printf(TEXT("Health   %d%%"), FMath::CeilToInt(HP * 100)), 37, 56, HealthColour);
    DrawRect(FLinearColor(0.13f,0.2f,0.22f,1), 37, 78, 190, 5);
    DrawRect(HealthColour, 37, 78, 190 * HP, 5);

    Panel(W - 235, 24, 210, 72, Cold);
    Label(FString::Printf(TEXT("Wave  %02d         Kills  %02d"), Mode->GetWave(), Mode->GetKills()),
        W - 223, 35, Text, 1.1f);
    Label(TEXT("Survived   ") + Clock(Mode->Elapsed()), W - 223, 60, Soft, 1.04f);

    if (Mode->HasEnded())
    {
        DrawRect(FLinearColor(0.008f,0.017f,0.037f,0.71f), 0, 0, W, H);
        Panel(Centre - 169, Middle - 76, 338, 152, Warm);
        Label(TEXT("The watch is over"), Centre - 149, Middle - 56, Text, 1.7f);
        Label(FString::Printf(TEXT("%d banished   /   %s survived"), Mode->GetKills(), *Clock(Mode->Elapsed())),
            Centre - 149, Middle - 18, Soft, 1.18f);
        Label(TEXT("Press R to try again"), Centre - 149, Middle + 25, Warm, 1.12f);
        return;
    }

    DrawRect(Text, Centre - 7, Middle - 1, 4, 2);
    DrawRect(Text, Centre + 3, Middle - 1, 4, 2);
    DrawRect(Text, Centre - 1, Middle - 7, 2, 4);
    DrawRect(Text, Centre - 1, Middle + 3, 2, 4);

    Spell(Centre - 169, H - 83, TEXT("LEFT MOUSE"), TEXT("Ember Bolt"), Warm, Mage->SpellCharge(false));
    Spell(Centre + 7, H - 83, TEXT("RIGHT MOUSE"), TEXT("Frost Fan"), Cold, Mage->SpellCharge(true));

    if (Mode->Elapsed() < 12.0f)
    {
        Panel(25, H - 76, 198, 47, Soft);
        Label(TEXT("WASD  Move     Space  Jump"), 36, H - 62, Text, 0.98f);
    }
}

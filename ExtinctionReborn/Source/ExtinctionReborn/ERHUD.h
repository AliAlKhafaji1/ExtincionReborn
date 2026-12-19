
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ERHUD.generated.h"

class UTexture2D;

struct FERHUDNotification
{
    FName ItemID = NAME_None;

    FString Message;

    int32 Quantity = 0;

    float ExpireTime = 0.0f;

    bool bWarning = false;
};

UCLASS()
class EXTINCTIONREBORN_API AERHUD : public AHUD
{
    GENERATED_BODY()

public:

    AERHUD();

    virtual void DrawHUD() override;

    void AddGatherNotification(
        FName ItemID,
        const FString& ItemName,
        int32 Quantity
    );

    void AddInteractionWarning(
        const FString& Message
    );

protected:

    virtual void BeginPlay() override;

private:

    UPROPERTY()
    TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

    TArray<FERHUDNotification> Notifications;

    void LoadItemIcons();

    UTexture2D* GetItemIcon(
        FName ItemID
    ) const;

    void DrawStatusBar(
        const FString& Label,
        float Value,
        float MaxValue,
        float X,
        float Y,
        float Width,
        float Height,
        const FLinearColor& Color
    );

    void DrawCrosshair();

    void DrawQuickAccess();

    void DrawGameInformation();

    void DrawInteractionPanel();

    void DrawNotifications();
};

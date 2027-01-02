
#include "ERHUD.h"
#include "EROcean.h"
#include "GameFramework/PhysicsVolume.h"
#include "ERItemIconLibrary.h"
#include "ERCharacter.h"
#include "ERSurvivalComponent.h"
#include "ERInventoryComponent.h"
#include "ERResourceNode.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

namespace ERHUDStyle
{
    const FLinearColor Accent(
        1.0f, 0.38f, 0.08f, 1.0f
    );

    const FLinearColor Background(
        0.015f, 0.025f, 0.035f, 0.94f
    );

    const FLinearColor Muted(
        0.48f, 0.56f, 0.62f, 1.0f
    );

    const FLinearColor Border(
        0.16f, 0.21f, 0.25f, 1.0f
    );

    const FLinearColor Success(
        0.42f, 0.90f, 0.55f, 1.0f
    );
}

// ====================================
// CONSTRUCTOR
// ====================================

AERHUD::AERHUD()
{
}

void AERHUD::BeginPlay()
{
    Super::BeginPlay();

    LoadItemIcons();
}

// ====================================
// ITEM ICONS
// ====================================

void AERHUD::LoadItemIcons()
{
    UERItemIconLibrary::LoadAllIcons(ItemIcons);
}

UTexture2D* AERHUD::GetItemIcon(
    FName ItemID) const
{
    const TObjectPtr<UTexture2D>* FoundIcon =
        ItemIcons.Find(ItemID);

    return FoundIcon
        ? FoundIcon->Get()
        : nullptr;
}

// ====================================
// MAIN HUD
// ====================================

void AERHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!Canvas ||
        !PlayerOwner ||
        !GEngine)
    {
        return;
    }

    APawn* Pawn =
        PlayerOwner->GetPawn();

    if (!Pawn)
    {
        return;
    }

    UERInventoryComponent* Inventory =
        Pawn->FindComponentByClass<
        UERInventoryComponent>();

    UERSurvivalComponent* Survival=Pawn->FindComponentByClass<UERSurvivalComponent>();
    const bool InMenu=Inventory && Inventory->IsInventoryOpen();
    if (InMenu) return;
    const APhysicsVolume* Water = Pawn->GetPhysicsVolume();
    if (Water && Water->bWaterVolume && Water->ActorHasTag(TEXT("ER_Coast16")))
    {
        const bool Fresh = EROcean::IsFreshwater(Pawn->GetActorLocation());
        DrawRect(FLinearColor(.01f,.025f,.04f,.78f),18.f,Canvas->ClipY-201.f,177.f,22.f);
        DrawText(Fresh ? TEXT("FRESH WATER") : TEXT("SALT WATER"),
            Fresh ? FLinearColor(.28f,1.f,.8f) : FLinearColor(.45f,.77f,1.f),
            24.f,Canvas->ClipY-198.f,GEngine->GetSmallFont(),1.f);
    }
    if (Survival && (Survival->bUnderwater || Survival->AirSeconds<45.f))
    {
        const float Top=Canvas->ClipY-172.f;
        const float Left=24.f;
        const bool Danger=Survival->bUnderwater && Survival->AirSeconds<=9.f;
        const FString Label=Danger ? TEXT("LOW AIR - RISE") :
            Survival->bUsingTank ? TEXT("OXYGEN / TANK") : TEXT("OXYGEN");
        DrawRect(FLinearColor(.01f,.025f,.04f,.78f),Left-6,Top-3,177,28);
        DrawStatusBar(Label,Survival->AirSeconds,45.f,Left,Top,165.f,6.f,
            Danger ? FLinearColor(1.f,.24f,.08f) : FLinearColor(.1f,.8f,1.f));
    }
    if (Survival)
    {
        const float X = 24.0f;
        const float Y = Canvas->ClipY - 142.0f;

        DrawStatusBar(
            TEXT("HEALTH"),
            Survival->Health,
            100.0f,
            X, Y, 165.0f, 6.0f,
            FLinearColor(0.85f, 0.15f, 0.12f)
        );

        DrawStatusBar(
            TEXT("HUNGER"),
            Survival->Hunger,
            100.0f,
            X, Y + 30.0f, 165.0f, 6.0f,
            FLinearColor(0.95f, 0.55f, 0.12f)
        );

        DrawStatusBar(
            TEXT("THIRST"),
            Survival->Thirst,
            100.0f,
            X, Y + 60.0f, 165.0f, 6.0f,
            FLinearColor(0.12f, 0.55f, 0.95f)
        );

        DrawStatusBar(
            TEXT("STAMINA"),
            Survival->Stamina,
            100.0f,
            X, Y + 90.0f, 165.0f, 6.0f,
            FLinearColor(0.22f, 0.80f, 0.32f)
        );
    }

    DrawCrosshair();
    DrawQuickAccess();
    DrawGameInformation();

    DrawInteractionPanel();
    DrawNotifications();
}

// ====================================
// SURVIVAL STATUS BARS
// ====================================

void AERHUD::DrawStatusBar(
    const FString& Label,
    float Value,
    float MaxValue,
    float X,
    float Y,
    float Width,
    float Height,
    const FLinearColor& Color)
{
    const float Percentage =
        MaxValue > 0.0f
        ? FMath::Clamp(
            Value / MaxValue,
            0.0f,
            1.0f
        )
        : 0.0f;

    DrawText(
        Label,
        FLinearColor::White,
        X,
        Y,
        GEngine->GetSmallFont(),
        0.85f
    );

    DrawText(
        FString::Printf(
            TEXT("%d%%"),
            FMath::RoundToInt(
                Percentage * 100.0f
            )
        ),
        FLinearColor::White,
        X + Width - 32.0f,
        Y,
        GEngine->GetSmallFont(),
        0.85f
    );

    DrawRect(
        FLinearColor(0.02f, 0.03f, 0.04f, 0.85f),
        X,
        Y + 15.0f,
        Width,
        Height
    );

    DrawRect(
        Color,
        X,
        Y + 15.0f,
        Width * Percentage,
        Height
    );
}

// ====================================
// CROSSHAIR
// ====================================

void AERHUD::DrawCrosshair()
{
    const float CenterX =
        Canvas->ClipX * 0.5f;

    const float CenterY =
        Canvas->ClipY * 0.5f;

    DrawRect(
        FLinearColor::White,
        CenterX - 1.5f,
        CenterY - 1.5f,
        3.0f,
        3.0f
    );
}

// ====================================
// QUICK ACCESS
// ====================================

void AERHUD::DrawQuickAccess()
{
    APawn* Pawn =
        PlayerOwner->GetPawn();

    if (!Pawn)
    {
        return;
    }

    UERInventoryComponent* Inventory =
        Pawn->FindComponentByClass<
        UERInventoryComponent>();

    if (!Inventory)
    {
        return;
    }

    const float UIScale =
        FMath::Clamp(
            Canvas->ClipX / 1920.0f,
            0.45f,
            1.25f
        );

    const float SlotSize = 68.0f * UIScale;
    const float Gap = 5.0f * UIScale;

    const int32 SlotCount = 10;

    const float TotalWidth =
        SlotCount * SlotSize +
        (SlotCount - 1) * Gap;

    const float StartX =
        (Canvas->ClipX - TotalWidth) * 0.5f;

    const float Y =
        Canvas->ClipY - SlotSize - 22.0f;

    for (int32 Index = 0;
        Index < SlotCount;
        Index++)
    {
        const float X =
            StartX +
            Index * (SlotSize + Gap);

        const bool bActive =
            Inventory->ActiveHotbarIndex == Index;

        const float BorderSize =
            bActive ? 2.5f : 1.0f;

        DrawRect(
            bActive
            ? ERHUDStyle::Accent
            : ERHUDStyle::Border,
            X,
            Y,
            SlotSize,
            SlotSize
        );

        DrawRect(
            ERHUDStyle::Background,
            X + BorderSize,
            Y + BorderSize,
            SlotSize - BorderSize * 2.0f,
            SlotSize - BorderSize * 2.0f
        );

        const FERInventoryItem Item =
            Inventory->GetHotbarItem(Index);

        if (!Item.IsEmpty())
        {
            UTexture2D* Icon =
                GetItemIcon(Item.ItemID);

            if (Icon)
            {
                const float IconSize =
                    SlotSize * 0.72f;

                DrawTexture(
                    Icon,
                    X + (SlotSize - IconSize) * 0.5f,
                    Y + SlotSize * 0.12f,
                    IconSize,
                    IconSize,
                    0.0f, 0.0f,
                    1.0f, 1.0f,
                    FLinearColor::White,
                    BLEND_Translucent
                );
            }
            else
            {
                DrawText(
                    Item.ItemName.Left(6),
                    FLinearColor::White,
                    X + 4.0f,
                    Y + SlotSize * 0.4f,
                    GEngine->GetSmallFont(),
                    UIScale
                );
            }

            if (Item.IsGatheringTool())
            {
                const float Fraction=FMath::Clamp(Item.WearPercent64()*.01f,0.f,1.f);
                const float Width=SlotSize-12*UIScale;
                const float Left=X+6*UIScale, Top=Y+SlotSize-9*UIScale;
                DrawRect(FLinearColor::Black,Left-UIScale,Top-UIScale,Width+2*UIScale,6*UIScale);
                DrawRect(FERInventoryItem::WearTint64(Fraction),Left,Top,Width*Fraction,4*UIScale);
            }
            else
            {
                const FString QuantityText =                FString::Printf(
                    TEXT("x%d"),
                    Item.Quantity
                );

            float TextWidth = 0.0f;
            float TextHeight = 0.0f;

            GetTextSize(
                QuantityText,
                TextWidth,
                TextHeight,
                GEngine->GetSmallFont(),
                UIScale
            );

            DrawText(
                QuantityText,
                ERHUDStyle::Accent,
                X + SlotSize - TextWidth - 4.0f,
                Y + SlotSize - TextHeight - 3.0f,
                GEngine->GetSmallFont(),
                UIScale
            );
            }
        }

        DrawText(
            FString::FromInt((Index + 1) % 10),
            FLinearColor::White,
            X + 4.0f,
            Y + 3.0f,
            GEngine->GetSmallFont(),
            UIScale
        );
    }
}

// ====================================
// GAME INFORMATION
// ====================================

void AERHUD::DrawGameInformation()
{
    DrawText(
        TEXT("[ I ] INVENTORY"),
        ERHUDStyle::Muted,
        Canvas->ClipX - 150.0f,
        Canvas->ClipY - 60.0f,
        GEngine->GetSmallFont(),
        0.9f
    );

    DrawText(
        TEXT("[ V ] CAMERA"),
        ERHUDStyle::Muted,
        Canvas->ClipX - 150.0f,
        Canvas->ClipY - 38.0f,
        GEngine->GetSmallFont(),
        0.9f
    );
}

// ====================================
// INTERACTION PANEL V2
// ====================================

void AERHUD::DrawInteractionPanel()
{
    AERCharacter* Character =
        Cast<AERCharacter>(
            PlayerOwner->GetPawn()
        );

    if (!Character)
    {
        return;
    }

    AERResourceNode* Resource =
        Character->GetFocusedResource();

    if (!IsValid(Resource) ||
        !Resource->IsAvailable())
    {
        return;
    }

    const float S =
        FMath::Clamp(
            Canvas->ClipX / 1920.0f,
            0.65f,
            1.4f
        );

    const float Width = 330.0f * S;
    const float Height = 126.0f * S;

    // Keep the tool path and aiming reticle unobstructed.
    const float X = 32.f * S;
    const float Y = 68.f * S;

    // PANEL BORDER

    DrawRect(
        ERHUDStyle::Border,
        X, Y, Width, Height
    );

    // PANEL BACKGROUND

    DrawRect(
        ERHUDStyle::Background,
        X + S,
        Y + S,
        Width - S * 2.0f,
        Height - S * 2.0f
    );

    // ORANGE ACCENT

    DrawRect(
        ERHUDStyle::Accent,
        X, Y,
        4.0f * S,
        Height
    );

    // RESOURCE ICON

    UTexture2D* Icon =
        GetItemIcon(
            Resource->GetResourceID()
        );

    if (Icon)
    {
        DrawTexture(
            Icon,
            X + 12.0f * S,
            Y + 16.0f * S,
            64.0f * S,
            64.0f * S,
            0.0f, 0.0f,
            1.0f, 1.0f,
            FLinearColor::White,
            BLEND_Translucent
        );
    }

    const float TextX =
        X + 88.0f * S;

    DrawText(
        TEXT("RESOURCE"),
        ERHUDStyle::Muted,
        TextX,
        Y + 12.0f * S,
        GEngine->GetSmallFont(),
        0.95f * S
    );

    DrawText(
        Resource->GetResourceName().ToUpper(),
        FLinearColor::White,
        TextX,
        Y + 29.0f * S,
        GEngine->GetMediumFont(),
        1.15f * S
    );

    const FString AmountText =
        FString::Printf(
            TEXT("%d / %d"),
            Resource->RemainingResources,
            Resource->MaxResources
        );

    float TextWidth = 0.0f;
    float TextHeight = 0.0f;

    GetTextSize(
        AmountText,
        TextWidth,
        TextHeight,
        GEngine->GetSmallFont(),
        S
    );

    DrawText(
        AmountText,
        ERHUDStyle::Muted,
        X + Width - TextWidth - 14.0f * S,
        Y + 55.0f * S,
        GEngine->GetSmallFont(),
        S
    );

    // RESOURCE BAR

    const float Percentage =
        Resource->MaxResources > 0
        ? FMath::Clamp(
            static_cast<float>(
                Resource->RemainingResources
                ) /
            static_cast<float>(
                Resource->MaxResources
                ),
            0.0f,
            1.0f
        )
        : 0.0f;

    const float BarWidth =
        Width - 102.0f * S;

    DrawRect(
        ERHUDStyle::Border,
        TextX,
        Y + 72.0f * S,
        BarWidth,
        5.0f * S
    );

    DrawRect(
        ERHUDStyle::Accent,
        TextX,
        Y + 72.0f * S,
        BarWidth * Percentage,
        5.0f * S
    );

    // INTERACTION KEY

    DrawRect(
        ERHUDStyle::Accent,
        X + 14.0f * S,
        Y + 92.0f * S,
        24.0f * S,
        24.0f * S
    );

    float KeyWidth = 0.0f;
    float KeyHeight = 0.0f;

    GetTextSize(
        TEXT("E"),
        KeyWidth,
        KeyHeight,
        GEngine->GetMediumFont(),
        S
    );

    DrawText(
        TEXT("E"),
        FLinearColor::Black,
        X + 26.0f * S - KeyWidth * 0.5f,
        Y + 104.0f * S - KeyHeight * 0.5f,
        GEngine->GetMediumFont(),
        S
    );

    DrawText(
        Resource->ResourceType==ERResourceType::Fish?TEXT("ROD / NET / MAGNET"):
        Resource->LooseStone?TEXT("PICK UP STONE"):Resource->NeedsPickaxe()?TEXT("MINE WITH PICKAXE"):
        Resource->NeedsAxe()?TEXT("CHOP WITH AXE"):Resource->LooseWood?TEXT("PICK UP WOOD"):TEXT("GATHER RESOURCE"),
        FLinearColor::White,
        X + 48.0f * S,
        Y + 97.0f * S,
        GEngine->GetSmallFont(),
        1.15f * S
    );
}

// ====================================
// ADD GATHER NOTIFICATION
// ====================================

void AERHUD::AddGatherNotification(
    FName ItemID,
    const FString& ItemName,
    int32 Quantity)
{
    if (!GetWorld() || Quantity <= 0)
    {
        return;
    }

    const float Now =
        GetWorld()->GetTimeSeconds();

    for (FERHUDNotification& Notification
        : Notifications)
    {
        if (!Notification.bWarning &&
            Notification.ItemID == ItemID &&
            Notification.ExpireTime > Now)
        {
            Notification.Quantity += Quantity;

            Notification.Message =
                FString::Printf(
                    TEXT("+%d %s"),
                    Notification.Quantity,
                    *ItemName
                );

            Notification.ExpireTime =
                Now + 3.0f;

            return;
        }
    }

    FERHUDNotification Notification;

    Notification.ItemID = ItemID;
    Notification.Quantity = Quantity;

    Notification.Message =
        FString::Printf(
            TEXT("+%d %s"),
            Quantity,
            *ItemName
        );

    Notification.ExpireTime =
        Now + 3.0f;

    Notifications.Insert(Notification, 0);

    if (Notifications.Num() > 5)
    {
        Notifications.RemoveAt(
            Notifications.Num() - 1
        );
    }
}

// ====================================
// WARNING NOTIFICATION
// ====================================

void AERHUD::AddInteractionWarning(
    const FString& Message)
{
    if (!GetWorld())
    {
        return;
    }

    FERHUDNotification Notification;

    Notification.Message = Message;
    Notification.bWarning = true;

    Notification.ExpireTime =
        GetWorld()->GetTimeSeconds() + 3.0f;

    Notifications.Insert(Notification, 0);

    if (Notifications.Num() > 5)
    {
        Notifications.RemoveAt(
            Notifications.Num() - 1
        );
    }
}

// ====================================
// DRAW NOTIFICATIONS
// ====================================

void AERHUD::DrawNotifications()
{
    if (!GetWorld())
    {
        return;
    }

    const float Now =
        GetWorld()->GetTimeSeconds();

    Notifications.RemoveAll(
        [Now](const FERHUDNotification& Notification)
        {
            return Notification.ExpireTime <= Now;
        }
    );

    const float S =
        FMath::Clamp(
            Canvas->ClipX / 1920.0f,
            0.65f,
            1.4f
        );

    const float Width = 280.0f * S;
    const float Height = 52.0f * S;

    const float X =
        Canvas->ClipX - Width - 24.0f * S;

    const float StartY =
        Canvas->ClipY * 0.24f;

    for (int32 Index = 0;
        Index < Notifications.Num();
        Index++)
    {
        const FERHUDNotification& Notification =
            Notifications[Index];

        const float Y =
            StartY +
            Index * (Height + 6.0f * S);

        const float Alpha =
            FMath::Clamp(
                (Notification.ExpireTime - Now) /
                0.4f,
                0.0f,
                1.0f
            );

        FLinearColor BackgroundColor =
            ERHUDStyle::Background;

        BackgroundColor.A *= Alpha;

        FLinearColor NotificationColor =
            Notification.bWarning
            ? ERHUDStyle::Accent
            : ERHUDStyle::Success;

        NotificationColor.A *= Alpha;

        DrawRect(
            BackgroundColor,
            X, Y, Width, Height
        );

        DrawRect(
            NotificationColor,
            X, Y, 3.0f * S, Height
        );

        UTexture2D* Icon =
            GetItemIcon(Notification.ItemID);

        float MessageX =
            X + 14.0f * S;

        if (Icon)
        {
            DrawTexture(
                Icon,
                X + 10.0f * S,
                Y + 6.0f * S,
                40.0f * S,
                40.0f * S,
                0.0f, 0.0f,
                1.0f, 1.0f,
                FLinearColor(
                    1.0f, 1.0f, 1.0f, Alpha
                ),
                BLEND_Translucent
            );

            MessageX =
                X + 60.0f * S;
        }

        DrawText(
            Notification.Message,
            NotificationColor,
            MessageX,
            Y + 10.0f * S,
            GEngine->GetSmallFont(),
            Notification.bWarning
            ? 0.85f * S
            : 1.25f * S
        );

        if (!Notification.bWarning)
        {
            DrawText(
                TEXT("ADDED TO INVENTORY"),
                FLinearColor(
                    0.48f, 0.56f, 0.62f, Alpha
                ),
                MessageX,
                Y + 30.0f * S,
                GEngine->GetSmallFont(),
                0.85f * S
            );
        }
    }
}

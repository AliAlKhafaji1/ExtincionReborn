
#include "ERHotbarWidget.h"
#include "ERInventoryWidget.h"
#include "ERInventoryComponent.h"
#include "ERInventorySlotWidget.h"
#include "ERItemIconLibrary.h"

#include "Blueprint/WidgetTree.h"

#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"

#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace ERHotbarUI
{
    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);

    const FLinearColor Accent(
        1.0f, 0.38f, 0.08f, 1.0f);
}

// Initialization

void UERHotbarWidget::NativeConstruct()
{
    Super::NativeConstruct();

    LoadItemIcons();
    RefreshHotbar();
}

TSharedRef<SWidget>
UERHotbarWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this,
            TEXT("WidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        LoadItemIcons();
        BuildInterface();
    }

    return Super::RebuildWidget();
}

void UERHotbarWidget::InitializeHotbar(
    UERInventoryWidget* NewOwner,
    UERInventoryComponent* NewInventory)
{
    InventoryOwner = NewOwner;
    InventoryComponent = NewInventory;

    RefreshHotbar();
}

void UERHotbarWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;

    RefreshHotbar();
}

// Item icons

void UERHotbarWidget::LoadItemIcons()
{
    UERItemIconLibrary::LoadAllIcons(
        ItemIcons);
}

UTexture2D* UERHotbarWidget::GetItemIcon(
    FName ItemID) const
{
    const TObjectPtr<UTexture2D>* FoundIcon =
        ItemIcons.Find(ItemID);

    return FoundIcon
        ? FoundIcon->Get()
        : nullptr;
}

// UI helpers

UTextBlock* UERHotbarWidget::CreateText(
    const FString& Text,
    int32 FontSize,
    const FLinearColor& Color)
{
    UTextBlock* TextWidget =
        WidgetTree->ConstructWidget<UTextBlock>();

    TextWidget->SetText(
        FText::FromString(Text));

    TextWidget->SetColorAndOpacity(
        FSlateColor(Color));

    TextWidget->SetFont(
        FCoreStyle::GetDefaultFontStyle(
            TEXT("Regular"),
            FontSize));

    return TextWidget;
}

// Build hotbar interface

void UERHotbarWidget::BuildInterface()
{
    UVerticalBox* Root =
        WidgetTree->ConstructWidget<UVerticalBox>();

    WidgetTree->RootWidget = Root;

    // Quick access title

    UTextBlock* HotbarTitle =
        CreateText(
            TEXT("QUICK ACCESS"),
            15,
            ERHotbarUI::Muted);

    Root->AddChildToVerticalBox(
        HotbarTitle)
        ->SetPadding(
            FMargin(0, 0, 0, 8));

    // Hotbar container

    HotbarContainer =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    Root->AddChildToVerticalBox(
        HotbarContainer);

    RefreshHotbar();
}

// Refresh all hotbar slots

void UERHotbarWidget::RefreshHotbar()
{
    if (!HotbarContainer || !WidgetTree)
    {
        return;
    }

    HotbarContainer->ClearChildren();
    HotbarWidgets.Reset();

    for (int32 Index = 0;
        Index < HotbarSlotCount;
        ++Index)
    {
        FERInventoryItem CurrentItem;

        if (InventoryComponent)
        {
            CurrentItem =
                InventoryComponent
                ->GetHotbarItem(Index);
        }

        UERInventorySlotWidget* ItemWidget =
            CreateWidget<UERInventorySlotWidget>(
                this,
                UERInventorySlotWidget::StaticClass());

        if (!ItemWidget)
        {
            continue;
        }

        ItemWidget->InitializeSlot(
            InventoryOwner.Get(),
            Index,
            CurrentItem.IsGatheringTool()?FString::Printf(TEXT("%s %d%%"),*CurrentItem.ItemName,CurrentItem.Durability):CurrentItem.ItemName,
            CurrentItem.Quantity,
            GetItemIcon(CurrentItem.ItemID),
            true);

        const bool bIsSelected =
            InventoryComponent &&
            InventoryComponent->ActiveHotbarIndex
            == Index;

        ItemWidget->SetSelected(
            bIsSelected);

        HotbarWidgets.Add(ItemWidget);

        UHorizontalBoxSlot* HotbarLayout =
            HotbarContainer
            ->AddChildToHorizontalBox(
                ItemWidget);

        if (HotbarLayout)
        {
            HotbarLayout->SetSize(
                FSlateChildSize(
                    ESlateSizeRule::Fill));

            HotbarLayout->SetPadding(
                FMargin(3));
        }
    }

    UpdateSelection();
}

// Select hotbar slot

void UERHotbarWidget::SelectHotbarSlot(
    int32 Index)
{
    if (!InventoryComponent)
    {
        return;
    }

    if (Index < 0 ||
        Index >= HotbarSlotCount)
    {
        return;
    }

    InventoryComponent->SelectHotbarSlot(
        Index);

    UpdateSelection();
}

// Update selected slot without rebuilding

void UERHotbarWidget::UpdateSelection()
{
    const int32 ActiveIndex =
        GetSelectedHotbarIndex();

    for (UERInventorySlotWidget* ItemWidget :
        HotbarWidgets)
    {
        if (ItemWidget)
        {
            ItemWidget->SetSelected(
                ItemWidget->GetSlotIndex()
                == ActiveIndex);
        }
    }
}

// Get active hotbar slot

int32 UERHotbarWidget::GetSelectedHotbarIndex() const
{
    return InventoryComponent
        ? InventoryComponent->ActiveHotbarIndex
        : INDEX_NONE;
}

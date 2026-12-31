
#include "ERItemDetailsWidget.h"
#include "EREquipmentView.h"
#include "ERCharacter.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ERInventoryComponent.h"
#include "ERItemIconLibrary.h"

#include "Blueprint/WidgetTree.h"

#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"

namespace ERDetailsUI
{
    const FLinearColor Panel(
        0.055f, 0.075f, 0.09f, 1.0f);

    const FLinearColor Accent(
        1.0f, 0.38f, 0.08f, 1.0f);

    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);
}

void UERItemDetailsWidget::NativeConstruct()
{
    Super::NativeConstruct();

    LoadItemIcons();
    RefreshItemDetails();
}

TSharedRef<SWidget>
UERItemDetailsWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this, TEXT("WidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        LoadItemIcons();
        BuildInterface();
    }

    return Super::RebuildWidget();
}

void UERItemDetailsWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;

    RefreshItemDetails();
}

void UERItemDetailsWidget::SelectItem(
    int32 Index)
{
    if (SelectedSlotIndex!=Index)
        if (auto* Scroll=Cast<UScrollBox>(GetParent())) Scroll->ScrollToStart();
    SelectedSlotIndex = Index;

    RefreshItemDetails();
}

void UERItemDetailsWidget::ClearSelection()
{
    SelectedSlotIndex = INDEX_NONE;

    RefreshItemDetails();
}

void UERItemDetailsWidget::LoadItemIcons()
{
    UERItemIconLibrary::LoadAllIcons(
        ItemIcons);
}

UTextBlock* UERItemDetailsWidget::CreateText(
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
            TEXT("Regular"), FontSize));

    TextWidget->SetAutoWrapText(true);

    return TextWidget;
}

UBorder* UERItemDetailsWidget::CreatePanel(
    const FLinearColor& Color,
    float PanelPadding)
{
    UBorder* PanelWidget =
        WidgetTree->ConstructWidget<UBorder>();

    PanelWidget->SetBrushColor(Color);

    PanelWidget->SetPadding(
        FMargin(PanelPadding));

    return PanelWidget;
}

void UERItemDetailsWidget::BuildInterface()
{
    UBorder* Root =
        CreatePanel(
            ERDetailsUI::Panel,
            14.0f);

    WidgetTree->RootWidget = Root;

    UVerticalBox* Content =
        WidgetTree->ConstructWidget<UVerticalBox>();

    Root->SetContent(Content);

    DetailHeading=CreateText(TEXT("ITEM DETAILS"),17,ERDetailsUI::Accent);
    Content->AddChildToVerticalBox(DetailHeading);
    IconSize=WidgetTree->ConstructWidget<USizeBox>();
    IconSize->SetVisibility(ESlateVisibility::Collapsed);
    UScaleBox* IconScale =
        WidgetTree->ConstructWidget<UScaleBox>();

    IconScale->SetStretch(
        EStretch::ScaleToFit);

    ItemImage =
        WidgetTree->ConstructWidget<UImage>();

    ItemImage->SetVisibility(
        ESlateVisibility::Collapsed);

    IconScale->SetContent(ItemImage);
    IconSize->SetContent(IconScale);

    UVerticalBoxSlot* IconLayout =
        Content->AddChildToVerticalBox(
            IconSize);

    IconLayout->SetHorizontalAlignment(
        HAlign_Center);

    IconLayout->SetPadding(
        FMargin(0, 8, 0, 8));

    // Item name

    ItemNameText =
        CreateText(
            TEXT("Select an item"),
            18,
            ERDetailsUI::White);

    Content->AddChildToVerticalBox(
        ItemNameText)
        ->SetPadding(
            FMargin(0, 8, 0, 4));

    // Item category

    CategoryText =
        CreateText(
            TEXT(""),
            12,
            ERDetailsUI::Accent);

    Content->AddChildToVerticalBox(
        CategoryText);

    // Item quantity

    QuantityText =
        CreateText(
            TEXT(""),
            14,
            ERDetailsUI::White);

    Content->AddChildToVerticalBox(
        QuantityText)
        ->SetPadding(
            FMargin(0, 6, 0, 6));

    // Item description

    DescriptionText =
        CreateText(
            TEXT(""),
            13,
            ERDetailsUI::Muted);

    Content->AddChildToVerticalBox(
        DescriptionText);

    RefreshItemDetails();
}

void UERItemDetailsWidget::ShowEmptyDetails(
    const FString& Message)
{
    if (ItemNameText)
    {
        ItemNameText->SetText(
            FText::FromString(Message));
    }

    if (CategoryText)
    {
        CategoryText->SetText(
            FText::GetEmpty());
    }

    if (QuantityText)
    {
        QuantityText->SetText(
            FText::GetEmpty());
    }

    if (DescriptionText)
    {
        DescriptionText->SetText(
            FText::GetEmpty());
    }

    if (ItemNameText) ItemNameText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    bInteractive=false;
    if (IconSize) IconSize->SetVisibility(ESlateVisibility::Collapsed);
    if (DetailHeading) DetailHeading->SetText(FText::FromString(TEXT("ITEM DETAILS")));
    if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()))
        if (Player->EquipmentView) Player->EquipmentView->HideItemInspection();
    if (ItemImage)
    {
        ItemImage->SetToolTip(nullptr);
        ItemImage->SetBrushFromTexture(
            nullptr);

        ItemImage->SetVisibility(
            ESlateVisibility::Collapsed);
    }
}

void UERItemDetailsWidget::RefreshItemDetails()
{
    if (!ItemNameText ||
        !CategoryText ||
        !QuantityText ||
        !DescriptionText ||
        !ItemImage)
    {
        return;
    }

    if (!InventoryComponent ||
        !InventoryComponent->InventorySlots
        .IsValidIndex(SelectedSlotIndex))
    {
        ShowEmptyDetails(
            TEXT("Select an item"));

        return;
    }

    const FERInventoryItem& CurrentItem =
        InventoryComponent
        ->InventorySlots[SelectedSlotIndex];

    if (CurrentItem.IsEmpty())
    {
        ShowEmptyDetails(
            TEXT("Empty inventory slot"));

        return;
    }

    ItemNameText->SetText(
        FText::FromString(
            CurrentItem.ItemName));

    CategoryText->SetText(
        FText::FromString(
            GetItemCategory(
                CurrentItem.ItemID)));

    QuantityText->SetText(FText::FromString(CurrentItem.IsGatheringTool()
        ? FString::Printf(TEXT("%d%% | R: %d %s + 1 Fiber | %.2f kg"), CurrentItem.Durability,InventoryComponent->StationAvailable(TEXT("RepairStation"))?1:2, (CurrentItem.ItemID==TEXT("StoneAxe") || CurrentItem.ItemID==TEXT("StonePickaxe"))?TEXT("Stone"):TEXT("Metal"),FERInventoryItem::Grams(CurrentItem.ItemID)/1000.f)
        : FString::Printf(TEXT("Quantity: %d / %d | %.2f kg"), CurrentItem.Quantity, CurrentItem.MaxStack,CurrentItem.Quantity*FERInventoryItem::Grams(CurrentItem.ItemID)/1000.f)));

    DescriptionText->SetText(
        FText::FromString(
            GetItemDescription(
                CurrentItem.ItemID)));

    if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()))
    {
        if (auto* RT=Player->EquipmentView->Inspect(CurrentItem.ItemID,false,0.f))
        {
            FSlateBrush Brush;
            Brush.SetResourceObject(RT);
            Brush.ImageSize=FVector2D(256,256);
            ItemImage->SetBrush(Brush);
            // The thumbnail and its enlarged tooltip share the same render target.
            ItemImage->SetVisibility(ESlateVisibility::Visible);
            ItemNameText->SetVisibility(ESlateVisibility::Collapsed);
            bInteractive=true;
            DetailHeading->SetText(FText::FromString(CurrentItem.ItemName+TEXT("   /   3D")));
            IconSize->SetVisibility(ESlateVisibility::Visible);
            IconSize->SetWidthOverride(122.f);
            IconSize->SetHeightOverride(122.f);
            if (!Detail) Detail=WidgetTree->ConstructWidget<UImage>();
            Brush.ImageSize=FVector2D(420,420);
            Detail->SetBrush(Brush);
            Detail->SetVisibility(ESlateVisibility::HitTestInvisible);
            ItemImage->SetToolTip(Detail);
            return;
        }
    }
    ItemImage->SetToolTip(nullptr);
    if (ItemNameText) ItemNameText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    bInteractive=false;
    DetailHeading->SetText(FText::FromString(TEXT("ITEM DETAILS")));
    IconSize->SetWidthOverride(72.f);
    IconSize->SetHeightOverride(72.f);
    IconSize->SetVisibility(ESlateVisibility::Visible);
    const TObjectPtr<UTexture2D>* FoundIcon =
        ItemIcons.Find(
            CurrentItem.ItemID);

    if (FoundIcon && FoundIcon->Get())
    {
        ItemImage->SetBrushFromTexture(
            FoundIcon->Get(),
            true);

        ItemImage->SetVisibility(
            ESlateVisibility::HitTestInvisible);
    }
    else
    {
        ItemImage->SetBrushFromTexture(
            nullptr);

        ItemImage->SetVisibility(
            ESlateVisibility::Collapsed);
    }
}

FString UERItemDetailsWidget::GetItemCategory(
    FName ItemID) const
{
    const FName Category=UERInventoryComponent::CategoryOf(ItemID);
    if (Category==TEXT("Gear")) return TEXT("EQUIPMENT");
    if (Category==TEXT("Tools")) return TEXT("TOOL");
    if (Category==TEXT("Stations")) return TEXT("PLACEABLE");
    if (ItemID == TEXT("Berries"))
    {
        return TEXT("FOOD");
    }

    if (ItemID == TEXT("Water"))
    {
        return TEXT("DRINK");
    }

    if (UERItemIconLibrary::IsCraftedItem(
        ItemID))
    {
        return TEXT("CRAFTED MATERIAL");
    }

    if (UERItemIconLibrary::IsResourceItem(
        ItemID))
    {
        return TEXT("RESOURCE");
    }

    return UERInventoryComponent::CategoryOf(ItemID).ToString().ToUpper();
}

FString UERItemDetailsWidget::GetItemDescription(
    FName ItemID) const
{
    if (ItemID == TEXT("WovenPack")) return TEXT("10 extra slots. Close inventory and press B to equip or remove.");
    if (ItemID == TEXT("TrailBoots")) return TEXT("15% lower sprint cost. Close inventory and press J to equip or remove.");
    if (ItemID == TEXT("Wood"))
    {
        return TEXT(
            "Used for crafting and construction.");
    }

    if (ItemID == TEXT("Stone"))
    {
        return TEXT(
            "Basic mineral resource.");
    }

    if (ItemID == TEXT("Fiber"))
    {
        return TEXT(
            "Plant fibers used for crafting.");
    }

    if (ItemID == TEXT("Berries"))
    {
        return TEXT(
            "Restores 10 Hunger.");
    }

    if (ItemID == TEXT("Water"))
    {
        return TEXT(
            "Restores 25 Thirst.");
    }

    if (ItemID == TEXT("Metal"))
    {
        return TEXT(
            "Used for advanced crafting.");
    }

    if (ItemID == TEXT("StoneAxe"))
    {
        return TEXT(
            "Double wood yield while serviceable.");
    }

    if (ItemID == TEXT("StonePickaxe"))
    {
        return TEXT(
            "Double stone and ore yield while serviceable.");
    }

    if (ItemID == TEXT("Rope"))
    {
        return TEXT(
            "Processed crafting material.");
    }

    if (ItemID == TEXT("WoodenPlank"))
    {
        return TEXT(
            "Processed wood used for crafting.");
    }

    if (ItemID == TEXT("Campfire"))
    {
        return TEXT(
            "Unlocks roasting while carried.");
    }

    return TEXT(
        "A useful survival item.");
}

FReply UERItemDetailsWidget::NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (!bInteractive || !ItemImage || !ItemImage->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition()))
        return Super::NativeOnMouseWheel(Geometry,Event);
    const float Step=15.f*Event.GetWheelDelta();
    if (InventoryComponent && InventoryComponent->InventorySlots.IsValidIndex(SelectedSlotIndex))
    {
        if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()))
        {
            if (auto* RT=Player->EquipmentView->Inspect(InventoryComponent->InventorySlots[SelectedSlotIndex].ItemID,false,Step))
            {
                ItemImage->SetBrushResourceObject(RT);
                return FReply::Handled();
            }
        }
    }
    return Super::NativeOnMouseWheel(Geometry,Event);
}

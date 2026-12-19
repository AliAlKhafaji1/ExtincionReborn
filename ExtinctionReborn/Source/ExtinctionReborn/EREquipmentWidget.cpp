
#include "EREquipmentWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#include "Styling/CoreStyle.h"

namespace EREquipmentUI
{
    const FLinearColor Panel(
        0.025f, 0.035f, 0.045f, 0.96f);

    const FLinearColor ItemBackground(
        0.055f, 0.075f, 0.09f, 1.0f);

    const FLinearColor Accent(
        1.0f, 0.38f, 0.08f, 1.0f);

    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);
}

void UEREquipmentWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshEquipment();
}

TSharedRef<SWidget>
UEREquipmentWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this, TEXT("WidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        BuildInterface();
    }

    return Super::RebuildWidget();
}

UTextBlock* UEREquipmentWidget::CreateText(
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

    return TextWidget;
}

UBorder* UEREquipmentWidget::CreatePanel(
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

void UEREquipmentWidget::BuildInterface()
{
    UBorder* Root =
        CreatePanel(
            EREquipmentUI::Panel,
            16.0f);

    WidgetTree->RootWidget = Root;

    EquipmentContainer =
        WidgetTree->ConstructWidget<UVerticalBox>();

    Root->SetContent(
        EquipmentContainer);

    EquipmentContainer->AddChildToVerticalBox(
        CreateText(
            TEXT("EQUIPMENT"),
            23,
            EREquipmentUI::White))
        ->SetPadding(
            FMargin(0, 0, 0, 16));

    EquipmentLabels.Reset();

    CreateEquipmentSlot(
        TEXT("Head"), TEXT("HEAD"));

    CreateEquipmentSlot(
        TEXT("Chest"), TEXT("CHEST"));

    CreateEquipmentSlot(
        TEXT("Hands"), TEXT("HANDS"));

    CreateEquipmentSlot(
        TEXT("Backpack"), TEXT("BACKPACK"));

    CreateEquipmentSlot(
        TEXT("Legs"), TEXT("LEGS"));

    CreateEquipmentSlot(
        TEXT("Feet"), TEXT("FEET"));

    RefreshEquipment();
}

void UEREquipmentWidget::CreateEquipmentSlot(
    FName SlotID,
    const FString& DisplayName)
{
    if (!EquipmentContainer)
    {
        return;
    }

    UBorder* EquipmentEntry =
        CreatePanel(
            EREquipmentUI::ItemBackground,
            12.0f);

    UVerticalBox* EntryContent =
        WidgetTree->ConstructWidget<UVerticalBox>();

    EquipmentEntry->SetContent(
        EntryContent);

    EntryContent->AddChildToVerticalBox(
        CreateText(
            DisplayName,
            15,
            EREquipmentUI::White));

    UTextBlock* ItemLabel =
        CreateText(
            TEXT("EMPTY"),
            11,
            EREquipmentUI::Muted);

    ItemLabel->SetAutoWrapText(true);

    EntryContent->AddChildToVerticalBox(
        ItemLabel)
        ->SetPadding(
            FMargin(0, 4, 0, 0));

    EquipmentLabels.Add(
        SlotID,
        ItemLabel);

    EquipmentContainer->AddChildToVerticalBox(
        EquipmentEntry)
        ->SetPadding(
            FMargin(0, 0, 0, 7));
}

void UEREquipmentWidget::RefreshEquipment()
{
    for (const auto& Entry : EquipmentLabels)
    {
        UTextBlock* ItemLabel =
            Entry.Value.Get();

        if (!ItemLabel)
        {
            continue;
        }

        const FString* EquippedItem =
            EquipmentItems.Find(Entry.Key);

        const bool bHasItem =
            EquippedItem &&
            !EquippedItem->IsEmpty();

        ItemLabel->SetText(
            FText::FromString(
                bHasItem
                ? *EquippedItem
                : TEXT("EMPTY")));

        ItemLabel->SetColorAndOpacity(
            FSlateColor(
                bHasItem
                ? EREquipmentUI::Accent
                : EREquipmentUI::Muted));
    }
}

void UEREquipmentWidget::SetEquipmentItem(
    FName EquipmentSlot,
    const FString& ItemName)
{
    EquipmentItems.Add(
        EquipmentSlot,
        ItemName);

    RefreshEquipment();
}

void UEREquipmentWidget::ClearEquipmentItem(
    FName EquipmentSlot)
{
    EquipmentItems.Remove(
        EquipmentSlot);

    RefreshEquipment();
}

void UEREquipmentWidget::ClearAllEquipment()
{
    EquipmentItems.Reset();

    RefreshEquipment();
}

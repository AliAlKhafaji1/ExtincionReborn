
#include "ERBackpackWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "ERInventoryWidget.h"
#include "ERInventoryComponent.h"
#include "ERInventorySlotWidget.h"
#include "ERItemIconLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/ScrollBox.h"

#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace ERBackpackUI
{
    const FLinearColor Panel(
        0.004f, 0.006f, 0.010f, 0.96f);

    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);
}

// Initialization

void UERBackpackWidget::NativeConstruct()
{
    Super::NativeConstruct();

    LoadItemIcons();
    RefreshBackpack();
}

TSharedRef<SWidget>
UERBackpackWidget::RebuildWidget()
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

void UERBackpackWidget::InitializeBackpack(
    UERInventoryWidget* NewOwner,
    UERInventoryComponent* NewInventory)
{
    InventoryOwner = NewOwner;
    InventoryComponent = NewInventory;

    RefreshBackpack();
}

void UERBackpackWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;

    RefreshBackpack();
}

// Item icons

void UERBackpackWidget::LoadItemIcons()
{
    UERItemIconLibrary::LoadAllIcons(ItemIcons);
}

UTexture2D* UERBackpackWidget::GetItemIcon(
    FName ItemID) const
{
    const TObjectPtr<UTexture2D>* FoundIcon =
        ItemIcons.Find(ItemID);

    return FoundIcon ? FoundIcon->Get() : nullptr;
}

// UI helpers

UTextBlock* UERBackpackWidget::CreateText(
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

UBorder* UERBackpackWidget::CreatePanel(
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

// Backpack interface

void UERBackpackWidget::BuildInterface()
{
    UBorder* Root =
        CreatePanel(
            ERBackpackUI::Panel,
            16.0f);

    Root->SetBrushColor(FLinearColor::White);
    Root->SetBrush(FSlateRoundedBoxBrush(ERBackpackUI::Panel,8.f,FLinearColor(.47f,.29f,.08f),1.f));
    WidgetTree->RootWidget = Root;

    UVerticalBox* BackpackContent =
        WidgetTree->ConstructWidget<UVerticalBox>();

    Root->SetContent(BackpackContent);

    // Backpack title

    BackpackContent->AddChildToVerticalBox(
        CreateText(
            TEXT("BACKPACK"),
            23,
            ERBackpackUI::White));

    // Slot counter

    SlotCounter = CreateText(
        TEXT("0 / 30 SLOTS"),
        13,
        ERBackpackUI::Muted);

    BackpackContent->AddChildToVerticalBox(
        SlotCounter)
        ->SetPadding(FMargin(0, 4, 0, 14));

    auto* Query=WidgetTree->ConstructWidget<UEditableTextBox>();
    Query->SetHintText(FText::FromString(TEXT("Search items")));
    auto Style=Query->GetWidgetStyle();
    Style.BackgroundColor=FSlateColor(FLinearColor(.06f,.09f,.12f,1.f));
    Style.ForegroundColor=FSlateColor(ERBackpackUI::White);
    Style.FocusedForegroundColor=Style.ForegroundColor;
    Style.Padding=FMargin(9,4);
    Query->SetWidgetStyle(Style);
    Query->OnTextChanged.AddDynamic(this,&UERBackpackWidget::SearchChanged);
    BackpackContent->AddChildToVerticalBox(Query);
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
    BackpackContent->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,5,0,4));
    auto MakeControl=[&](UTextBlock* Label){
        auto* Button=WidgetTree->ConstructWidget<UButton>();
        Button->SetContent(Label);
        Button->SetBackgroundColor(FLinearColor(.025f,.026f,.027f,1.f));
        auto* ControlSlot=Row->AddChildToHorizontalBox(Button);
        ControlSlot->SetPadding(FMargin(0,0,3,0));
        ControlSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        return Button;
    };
    FilterLabel=CreateText(TEXT("All"),13,ERBackpackUI::White);
    SortLabel=CreateText(TEXT("Sort"),13,ERBackpackUI::White);
    MakeControl(SortLabel)->OnClicked.AddDynamic(this,&UERBackpackWidget::CycleSort);
    MakeControl(CreateText(TEXT("Unequip"),13,ERBackpackUI::White))->OnClicked.AddDynamic(this,&UERBackpackWidget::Unequip);
    MakeControl(CreateText(TEXT("Withdraw"),13,ERBackpackUI::White))->OnClicked.AddDynamic(this,&UERBackpackWidget::Withdraw);
    BackpackContent->AddChildToVerticalBox(CreateText(TEXT("RMB equip | Shift+RMB split | Ctrl+RMB store | Alt+RMB drop"),12,ERBackpackUI::Muted));
    // Scrollable inventory

    MakeControl(CreateText(TEXT("Next"),13,ERBackpackUI::White))->OnClicked.AddDynamic(this,&UERBackpackWidget::NextStored);
    Row=WidgetTree->ConstructWidget<UHorizontalBox>();
    BackpackContent->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,6,0,6));
    Filters64.Reset();
    Filters64.Add(MakeControl(CreateText(TEXT("All"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::AllItems);
    Filters64.Add(MakeControl(CreateText(TEXT("Tools"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::ToolsItems);
    Filters64.Add(MakeControl(CreateText(TEXT("Gear"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::GearItems);
    Filters64.Add(MakeControl(CreateText(TEXT("Food"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::FoodItems);
    Filters64.Add(MakeControl(CreateText(TEXT("Stations"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::StationItems);
    Filters64.Add(MakeControl(CreateText(TEXT("Materials"),11,ERBackpackUI::White)));
    Filters64.Last()->OnClicked.AddDynamic(this,&UERBackpackWidget::MaterialItems);
    StorageLabel=CreateText(TEXT(""),15,ERBackpackUI::White);
    BackpackContent->AddChildToVerticalBox(StorageLabel);
    UScrollBox* InventoryScroll =
        WidgetTree->ConstructWidget<UScrollBox>();

    BackpackContent->AddChildToVerticalBox(
        InventoryScroll)
        ->SetSize(
            FSlateChildSize(
                ESlateSizeRule::Fill));

    // Inventory grid

    InventoryGrid =
        WidgetTree->ConstructWidget<
        UUniformGridPanel>();

    InventoryGrid->SetSlotPadding(
        FMargin(3));

    InventoryGrid->SetMinDesiredSlotWidth(
        72.0f);

    InventoryGrid->SetMinDesiredSlotHeight(
        72.0f);

    InventoryScroll->AddChild(InventoryGrid);

    RefreshBackpack();
}

// Refresh inventory slots

void UERBackpackWidget::RefreshBackpack()
{
    if (!InventoryGrid || !WidgetTree)
    {
        return;
    }

    InventoryGrid->ClearChildren();
    SlotWidgets.Reset();

    const int32 SlotCount =
        InventoryComponent
        ? InventoryComponent->InventorySlots.Num()
        : 30;

    const int32 Columns = 5;
    static const FName Categories[]={NAME_None,TEXT("Tools"),TEXT("Gear"),TEXT("Food"),TEXT("Stations"),TEXT("Materials")};
    const bool Filtering=InventoryComponent && (!Search.IsEmpty() || FilterIndex!=0);
    TArray<int32> Visible;
    if (Filtering) Visible=InventoryComponent->FindItems(Search,Categories[FilterIndex]);
    for(int32 I=0;I<Filters64.Num();++I)
        Filters64[I]->SetBackgroundColor(I==FilterIndex?FLinearColor(.6f,.24f,.025f):FLinearColor(.025f,.026f,.027f));
    if (FilterLabel) FilterLabel->SetText(FText::FromString(FilterIndex==0?FString(TEXT("All")):Categories[FilterIndex].ToString()));

    if (SelectedSlotIndex >= SlotCount)
    {
        SelectedSlotIndex = INDEX_NONE;
    }

    for (int32 Cell=0;Cell<(Filtering?Visible.Num():SlotCount);++Cell)
    {
        const int32 Index=Filtering ? Visible[Cell] : Cell;
        FERInventoryItem CurrentItem;

        if (InventoryComponent &&
            InventoryComponent->InventorySlots
            .IsValidIndex(Index))
        {
            CurrentItem =
                InventoryComponent
                ->InventorySlots[Index];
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
            CurrentItem.ItemName,
            CurrentItem.Quantity,
            GetItemIcon(CurrentItem.ItemID),
            false,CurrentItem.WearPercent64());

        ItemWidget->SetSelected(
            Index == SelectedSlotIndex);

        SlotWidgets.Add(ItemWidget);

        InventoryGrid->AddChildToUniformGrid(
            ItemWidget,
            Cell / Columns,
            Cell % Columns);
    }

    UpdateSlotCounter();
}

// Slot counter

void UERBackpackWidget::UpdateSlotCounter()
{
    if (!SlotCounter)
    {
        return;
    }

    const int32 TotalSlots =
        InventoryComponent
        ? InventoryComponent->InventorySlots.Num()
        : 30;

    const int32 UsedSlots =
        InventoryComponent
        ? TotalSlots -
        InventoryComponent->GetFreeSlots()
        : 0;

    auto* Items=InventoryComponent ? InventoryComponent->Storage() : nullptr;
    if (StorageLabel)
    {
        StorageLabel->SetVisibility(Items ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        if (Items)
        {
            const int32 N=InventoryComponent->OpenChest;
            const FString Title=N==INDEX_NONE ? TEXT("Packed") : FString::Printf(TEXT("Chest %d"),N+1);
            const int32 I=Items->IsValidIndex(InventoryComponent->StorageIndex) ? InventoryComponent->StorageIndex : Items->Num()-1;
            FString Line=FString::Printf(TEXT("%s  %d/24"),*Title,Items->Num());
            if (I>=0) Line+=FString::Printf(TEXT("   #%d  %s x%d"),I+1,*(*Items)[I].ItemName,(*Items)[I].Quantity);
            StorageLabel->SetText(FText::FromString(Line));
        }
    }
    SlotCounter->SetText(
        FText::FromString(
            FString::Printf(
                TEXT("%d/%d slots   %.1f/%.1f kg   Stored: %d"),
                UsedSlots,TotalSlots, InventoryComponent?InventoryComponent->WeightGrams()/1000.f:0.f,
                InventoryComponent?InventoryComponent->CapacityGrams()/1000.f:0.f,
                Items?Items->Num():0)));
}

// Slot selection

void UERBackpackWidget::SelectSlot(
    int32 Index)
{
    const int32 SlotCount =
        InventoryComponent
        ? InventoryComponent->InventorySlots.Num()
        : 30;

    SelectedSlotIndex =
        Index >= 0 && Index < SlotCount
        ? Index
        : INDEX_NONE;

    for (UERInventorySlotWidget* ItemWidget :
        SlotWidgets)
    {
        if (ItemWidget)
        {
            ItemWidget->SetSelected(
                ItemWidget->GetSlotIndex() ==
                SelectedSlotIndex);
        }
    }
}

int32 UERBackpackWidget::GetSelectedSlotIndex() const
{
    return SelectedSlotIndex;
}

void UERBackpackWidget::SearchChanged(const FText& Value)
{
    Search=Value.ToString().TrimStartAndEnd();
    RefreshBackpack();
}
void UERBackpackWidget::CycleFilter()
{
    FilterIndex=(FilterIndex+1)%6;
    RefreshBackpack();
}
void UERBackpackWidget::CycleSort()
{
    if (!InventoryComponent || !InventoryOwner) return;
    const TCHAR* Labels[]={TEXT("Name"),TEXT("Weight"),TEXT("Amount")};
    InventoryComponent->SortItems(OrderIndex);
    SortLabel->SetText(FText::FromString(Labels[OrderIndex]));
    OrderIndex=(OrderIndex+1)%3;
    InventoryOwner->RefreshInventory();
}
void UERBackpackWidget::Unequip()
{
    if (!InventoryComponent || !InventoryOwner) return;
    auto* B=InventoryComponent.Get();
    FName Gear;
    for (const auto& Pair:B->Clothing) Gear=Pair.Value;
    if (Gear.IsNone() && B->HasBoots()) Gear=TEXT("TrailBoots");
    if (Gear.IsNone() && B->HasBackpack()) Gear=B->bLargePack?TEXT("ExpeditionPack"):TEXT("WovenPack");
    if (!Gear.IsNone() && B->ToggleGear(Gear)) InventoryOwner->RefreshInventory();
}
void UERBackpackWidget::NextStored()
{
    if (InventoryComponent) { InventoryComponent->CycleStorage(); RefreshBackpack(); }
}

void UERBackpackWidget::Withdraw()
{
    if (!InventoryComponent || !InventoryOwner) return;
    FString Message;
    if (InventoryComponent->WithdrawLast()) InventoryOwner->RefreshInventory();
    else if (StorageLabel)
    {
        StorageLabel->SetVisibility(ESlateVisibility::Visible);
        StorageLabel->SetText(FText::FromString(Message));
    }
}

void UERBackpackWidget::AllItems(){ FilterIndex=0;RefreshBackpack(); }

void UERBackpackWidget::ToolsItems(){ FilterIndex=1;RefreshBackpack(); }

void UERBackpackWidget::GearItems(){ FilterIndex=2;RefreshBackpack(); }

void UERBackpackWidget::FoodItems(){ FilterIndex=3;RefreshBackpack(); }

void UERBackpackWidget::StationItems(){ FilterIndex=4;RefreshBackpack(); }

void UERBackpackWidget::MaterialItems(){ FilterIndex=5;RefreshBackpack(); }

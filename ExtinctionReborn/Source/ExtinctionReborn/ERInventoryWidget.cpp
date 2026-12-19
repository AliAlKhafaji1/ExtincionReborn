
#include "ERInventoryWidget.h"
#include "ERSurvivalComponent.h"
#include "ERCharacter.h"
#include "EREquipmentView.h"

#include "ERInventoryComponent.h"
#include "ERCraftingWidget.h"
#include "ERBackpackWidget.h"
#include "ERHotbarWidget.h"
#include "EREquipmentWidget.h"
#include "ERItemDetailsWidget.h"
#include "ERCharacterPreviewWidget.h"

#include "Blueprint/WidgetTree.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"

#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace ERUI
{
    const FLinearColor Background(
        0.008f, 0.012f, 0.018f, 0.96f);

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

// ========================================
// INITIALIZATION
// ========================================

void UERInventoryWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if (!AirLabel) return;
    auto* P=GetOwningPlayerPawn();
    auto* Stats=P ? P->FindComponentByClass<UERSurvivalComponent>() : nullptr;
    if (!Stats || !Stats->bUnderwater)
    {
        if (LastAir>=0) AirLabel->SetVisibility(ESlateVisibility::Collapsed);
        LastAir=-1;
        return;
    }
    const int32 Percent=FMath::CeilToInt(100.f*Stats->AirSeconds/45.f);
    if (LastAir==Percent && LastTank==Stats->bUsingTank) return;
    LastAir=Percent;
    LastTank=Stats->bUsingTank;
    const bool Low=Percent<=20;
    AirLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
    AirLabel->SetColorAndOpacity(FSlateColor(Low ? FLinearColor(1.f,.26f,.08f) : FLinearColor(.25f,.85f,1.f)));
    AirLabel->SetText(FText::FromString(FString::Printf(TEXT("%s  %d%%"),
        Low ? TEXT("LOW AIR  |  CLOSE MENU AND RISE") : LastTank ? TEXT("OXYGEN / TANK") : TEXT("OXYGEN"),Percent)));
}

void UERInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshInventory();
}

TSharedRef<SWidget>
UERInventoryWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this,
            TEXT("WidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        BuildInterface();
    }

    return Super::RebuildWidget();
}

void UERInventoryWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;

    if (BackpackWidget)
    {
        BackpackWidget->InitializeBackpack(
            this,
            InventoryComponent);
    }

    if (HotbarWidget)
    {
        HotbarWidget->InitializeHotbar(
            this,
            InventoryComponent);
    }

    if (CraftingWidget)
    {
        CraftingWidget->SetInventoryComponent(
            InventoryComponent);
    }

    if (ItemDetailsWidget)
    {
        ItemDetailsWidget->SetInventoryComponent(
            InventoryComponent);
    }

    RefreshInventory();
}

// ========================================
// UI HELPERS
// ========================================

UTextBlock* UERInventoryWidget::CreateText(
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

UBorder* UERInventoryWidget::CreatePanel(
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

// ========================================
// MAIN INTERFACE
// ========================================

void UERInventoryWidget::BuildInterface()
{
    UBorder* Root =
        CreatePanel(
            ERUI::Background,
            24.0f);

    WidgetTree->RootWidget = Root;

    UScaleBox* ScreenScale =
        WidgetTree->ConstructWidget<UScaleBox>();

    ScreenScale->SetStretch(
        EStretch::ScaleToFit);

    Root->SetContent(ScreenScale);

    USizeBox* ScreenSize =
        WidgetTree->ConstructWidget<USizeBox>();

    ScreenSize->SetWidthOverride(1440.0f);
    ScreenSize->SetHeightOverride(810.0f);

    ScreenScale->SetContent(ScreenSize);

    UVerticalBox* Main =
        WidgetTree->ConstructWidget<UVerticalBox>();

    ScreenSize->SetContent(Main);

    // ====================================
    // HEADER
    // ====================================

    UHorizontalBox* Header =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    Main->AddChildToVerticalBox(Header);

    Header->AddChildToHorizontalBox(
        CreateText(
            TEXT("EXTINCTION"),
            32,
            ERUI::White));

    Header->AddChildToHorizontalBox(
        CreateText(
            TEXT("REBORN"),
            32,
            ERUI::Accent))
        ->SetPadding(
            FMargin(10, 0, 0, 0));

    // ====================================
    // NAVIGATION
    // ====================================

    AirLabel=CreateText(TEXT(""),22,ERUI::White);
    AirLabel->SetVisibility(ESlateVisibility::Collapsed);
    Header->AddChildToHorizontalBox(AirLabel)->SetPadding(FMargin(38,5,0,0));

    UHorizontalBox* NavigationBar =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    Main->AddChildToVerticalBox(
        NavigationBar)
        ->SetPadding(
            FMargin(0, 24, 0, 20));

    UButton* InventoryButton =
        WidgetTree->ConstructWidget<UButton>();

    InventoryButton->SetBackgroundColor(
        ERUI::ItemBackground);

    InventoryTabText =
        CreateText(
            TEXT("INVENTORY"),
            19,
            ERUI::Accent);

    InventoryButton->SetContent(
        InventoryTabText);

    InventoryButton->OnClicked.AddDynamic(
        this,
        &UERInventoryWidget::ShowInventory);

    NavigationBar->AddChildToHorizontalBox(
        InventoryButton)
        ->SetPadding(
            FMargin(0, 0, 20, 0));

    UButton* CraftingTabButton =
        WidgetTree->ConstructWidget<UButton>();

    CraftingTabButton->SetBackgroundColor(
        ERUI::ItemBackground);

    CraftingTabText =
        CreateText(
            TEXT("CRAFTING"),
            19,
            ERUI::Muted);

    CraftingTabButton->SetContent(
        CraftingTabText);

    CraftingTabButton->OnClicked.AddDynamic(
        this,
        &UERInventoryWidget::ShowCrafting);

    NavigationBar->AddChildToHorizontalBox(
        CraftingTabButton)
        ->SetPadding(
            FMargin(0, 0, 38, 0));

    const TArray<FString> OtherTabs =
    {
        TEXT("CHARACTER"),
        TEXT("SKILLS"),
        TEXT("MAP"),
        TEXT("TRIBE")
    };

    for (const FString& TabName : OtherTabs)
    {
        NavigationBar->AddChildToHorizontalBox(
            CreateText(
                TabName,
                19,
                ERUI::Muted))
            ->SetPadding(
                FMargin(0, 0, 38, 0));
    }

    // ====================================
    // ACCENT LINE
    // ====================================

    USizeBox* AccentLine =
        WidgetTree->ConstructWidget<USizeBox>();

    AccentLine->SetHeightOverride(2.0f);

    AccentLine->SetContent(
        CreatePanel(
            ERUI::Accent,
            0.0f));

    Main->AddChildToVerticalBox(
        AccentLine)
        ->SetPadding(
            FMargin(0, 0, 0, 18));

    // ====================================
    // PAGE SWITCHER
    // ====================================

    PageSwitcher =
        WidgetTree->ConstructWidget<UWidgetSwitcher>();

    PageSwitcher->AddChild(
        CreateInventoryPage());

    CraftingWidget =
        CreateWidget<UERCraftingWidget>(
            this,
            UERCraftingWidget::StaticClass());

    if (CraftingWidget)
    {
        CraftingWidget->SetInventoryComponent(
            InventoryComponent);

        CraftingWidget->OnItemCrafted.AddUObject(
            this,
            &UERInventoryWidget::RefreshInventory);

        PageSwitcher->AddChild(
            CraftingWidget);
    }

    Main->AddChildToVerticalBox(
        PageSwitcher)
        ->SetSize(
            FSlateChildSize(
                ESlateSizeRule::Fill));

    PageSwitcher->SetActiveWidgetIndex(0);

    // ====================================
    // HOTBAR WIDGET
    // ====================================

    HotbarWidget =
        CreateWidget<UERHotbarWidget>(
            this,
            UERHotbarWidget::StaticClass());

    if (HotbarWidget)
    {
        HotbarWidget->InitializeHotbar(
            this,
            InventoryComponent);

        Main->AddChildToVerticalBox(
            HotbarWidget)
            ->SetPadding(
                FMargin(0, 18, 0, 0));
    }

    // ====================================
    // FOOTER
    // ====================================

    Main->AddChildToVerticalBox(
        CreateText(
            TEXT("[ I ] CLOSE     [ LMB ] SELECT     "
                "DRAG TO MOVE / ASSIGN     "
                "[ RMB ] REMOVE SHORTCUT"),
            14,
            ERUI::Muted))
        ->SetPadding(
            FMargin(0, 12, 0, 0));

    RefreshInventory();
}

// ========================================
// INVENTORY PAGE
// ========================================

UHorizontalBox*
UERInventoryWidget::CreateInventoryPage()
{
    UHorizontalBox* Content =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    // ====================================
    // BACKPACK WIDGET
    // ====================================

    BackpackWidget =
        CreateWidget<UERBackpackWidget>(
            this,
            UERBackpackWidget::StaticClass());

    if (BackpackWidget)
    {
        BackpackWidget->InitializeBackpack(
            this,
            InventoryComponent);

        UHorizontalBoxSlot* BackpackLayout =
            Content->AddChildToHorizontalBox(
                BackpackWidget);

        FSlateChildSize BackpackSize(
            ESlateSizeRule::Fill);

        BackpackSize.Value = 1.8f;

        BackpackLayout->SetSize(
            BackpackSize);

        BackpackLayout->SetPadding(
            FMargin(0, 0, 12, 0));
    }

    // ====================================
    // CHARACTER AND ITEM DETAILS
    // ====================================

    UBorder* CharacterBorder =
        CreatePanel(
            ERUI::Panel,
            16.0f);

    CharacterBorder->SetContent(
        CreateCharacterPanel());

    UHorizontalBoxSlot* CharacterLayout =
        Content->AddChildToHorizontalBox(
            CharacterBorder);

    CharacterLayout->SetSize(
        FSlateChildSize(
            ESlateSizeRule::Fill));

    CharacterLayout->SetPadding(
        FMargin(0, 0, 12, 0));

    // ====================================
    // EQUIPMENT WIDGET
    // ====================================

    EquipmentWidget =
        CreateWidget<UEREquipmentWidget>(
            this,
            UEREquipmentWidget::StaticClass());

    if (EquipmentWidget)
    {
        UHorizontalBoxSlot* EquipmentLayout =
            Content->AddChildToHorizontalBox(
                EquipmentWidget);

        EquipmentLayout->SetSize(
            FSlateChildSize(
                ESlateSizeRule::Fill));
    }

    return Content;
}

// ========================================
// CHARACTER PANEL
// ========================================

UVerticalBox*
UERInventoryWidget::CreateCharacterPanel()
{
    UVerticalBox* CharacterPanel =
        WidgetTree->ConstructWidget<UVerticalBox>();

    // ====================================
    // CHARACTER PREVIEW WIDGET
    // ====================================

    CharacterPreviewWidget =
        CreateWidget<UERCharacterPreviewWidget>(
            this,
            UERCharacterPreviewWidget::StaticClass());

    if (CharacterPreviewWidget)
    {
        CharacterPreviewWidget->SetCharacterName(
            TEXT("SURVIVOR"));

        CharacterPreviewWidget->SetCharacterLevel(
            1);

        UVerticalBoxSlot* PreviewLayout =
            CharacterPanel->AddChildToVerticalBox(
                CharacterPreviewWidget);

        FSlateChildSize PreviewSize(
            ESlateSizeRule::Fill);

        PreviewSize.Value = 1.2f;

        PreviewLayout->SetSize(
            PreviewSize);

        PreviewLayout->SetPadding(
            FMargin(0, 0, 0, 12));
    }

    // ====================================
    // ITEM DETAILS WIDGET
    // ====================================

    ItemDetailsWidget =
        CreateWidget<UERItemDetailsWidget>(
            this,
            UERItemDetailsWidget::StaticClass());

    if (ItemDetailsWidget)
    {
        ItemDetailsWidget->SetInventoryComponent(
            InventoryComponent);

        UScrollBox* DetailsScroll =
            WidgetTree->ConstructWidget<UScrollBox>();

        DetailsScroll->AddChild(
            ItemDetailsWidget);

        UVerticalBoxSlot* DetailsLayout =
            CharacterPanel->AddChildToVerticalBox(
                DetailsScroll);

        DetailsLayout->SetSize(
            FSlateChildSize(
                ESlateSizeRule::Fill));
    }

    return CharacterPanel;
}

// ========================================
// NAVIGATION
// ========================================

void UERInventoryWidget::ShowInventory()
{
    if (PageSwitcher)
    {
        PageSwitcher->SetActiveWidgetIndex(0);
    }

    if (InventoryTabText)
    {
        InventoryTabText->SetColorAndOpacity(
            FSlateColor(ERUI::Accent));
    }

    if (CraftingTabText)
    {
        CraftingTabText->SetColorAndOpacity(
            FSlateColor(ERUI::Muted));
    }

    RefreshInventory();
}

void UERInventoryWidget::ShowCrafting()
{
    if (!CraftingWidget || !PageSwitcher)
    {
        return;
    }

    PageSwitcher->SetActiveWidget(
        CraftingWidget);

    if (InventoryTabText)
    {
        InventoryTabText->SetColorAndOpacity(
            FSlateColor(ERUI::Muted));
    }

    if (CraftingTabText)
    {
        CraftingTabText->SetColorAndOpacity(
            FSlateColor(ERUI::Accent));
    }

    CraftingWidget->SetInventoryComponent(
        InventoryComponent);

    CraftingWidget->RefreshCrafting();
}

// ========================================
// REFRESH ALL INVENTORY WIDGETS
// ========================================

void UERInventoryWidget::RefreshInventory()
{
    if (BackpackWidget)
    {
        BackpackWidget->SelectSlot(
            SelectedSlotIndex);

        BackpackWidget->RefreshBackpack();

        SelectedSlotIndex =
            BackpackWidget->GetSelectedSlotIndex();
    }

    UpdateSelectedItem();

    RefreshHotbar();

    if (CraftingWidget)
    {
        CraftingWidget->RefreshCrafting();
    }

    if (EquipmentWidget)
    {
        if (InventoryComponent)
        {
            for (FName K : {FName(TEXT("Head")),FName(TEXT("Chest")),FName(TEXT("Hands")),FName(TEXT("Legs"))})
            {
                FString Wearing;
                for (const auto& P:InventoryComponent->Clothing)
                {
                    const FName Display=(P.Key==TEXT("Torso") || P.Key==TEXT("Outer"))?FName(TEXT("Chest")):
                        P.Key==TEXT("Face")?FName(TEXT("Head")):P.Key;
                    if (Display==K)
                    {
                        if (!Wearing.IsEmpty()) Wearing+=TEXT(" + ");
                        Wearing+=FName::NameToDisplayString(P.Value.ToString(),false);
                    }
                }
                if (Wearing.IsEmpty()) EquipmentWidget->ClearEquipmentItem(K);
                else EquipmentWidget->SetEquipmentItem(K,Wearing);
            }
        }
        FString Back;
        if (InventoryComponent && InventoryComponent->HasBackpack())
            Back=InventoryComponent->bLargePack ? TEXT("Expedition Pack") : TEXT("Woven Pack");
        if (InventoryComponent && InventoryComponent->Clothing.FindRef(TEXT("Air"))==TEXT("DiveTank"))
            Back+=Back.IsEmpty() ? TEXT("Dive Tank") : TEXT(" + Dive Tank");
        if (Back.IsEmpty()) EquipmentWidget->ClearEquipmentItem(TEXT("Backpack"));
        else EquipmentWidget->SetEquipmentItem(TEXT("Backpack"),Back);
        if (InventoryComponent && InventoryComponent->HasBoots())
            EquipmentWidget->SetEquipmentItem(TEXT("Feet"),TEXT("Trail Boots [J]"));
        else EquipmentWidget->ClearEquipmentItem(TEXT("Feet"));
    }

    if (CharacterPreviewWidget)
    {
        if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()))
        {
            if (auto* RT=Player->EquipmentView->Inspect(NAME_None,true,0.f))
                CharacterPreviewWidget->SetPreviewRenderTarget(RT);
        }
        CharacterPreviewWidget->RefreshCharacterPreview();
    }
}

// ========================================
// INVENTORY SELECTION
// ========================================

void UERInventoryWidget::SelectSlot(
    int32 Index)
{
    SelectedSlotIndex = Index;

    if (BackpackWidget)
    {
        BackpackWidget->SelectSlot(Index);

        SelectedSlotIndex =
            BackpackWidget->GetSelectedSlotIndex();
    }

    UpdateSelectedItem();
}

void UERInventoryWidget::UpdateSelectedItem()
{
    if (ItemDetailsWidget)
    {
        ItemDetailsWidget->SelectItem(
            SelectedSlotIndex);
    }
}

// ========================================
// HOTBAR
// ========================================

void UERInventoryWidget::RefreshHotbar()
{
    if (HotbarWidget)
    {
        HotbarWidget->RefreshHotbar();
    }
}

void UERInventoryWidget::SelectHotbarSlot(
    int32 Index)
{
    if (HotbarWidget)
    {
        HotbarWidget->SelectHotbarSlot(
            Index);
    }
    else if (InventoryComponent)
    {
        InventoryComponent->SelectHotbarSlot(
            Index);
    }
}

// ========================================
// INVENTORY DRAG AND DROP
// ========================================

bool UERInventoryWidget::MoveInventoryItem(
    int32 FromIndex,
    int32 ToIndex)
{
    if (InventoryComponent &&
        InventoryComponent->MoveItem(
            FromIndex,
            ToIndex))
    {
        SelectedSlotIndex = ToIndex;

        RefreshInventory();

        return true;
    }

    return false;
}

// ========================================
// ASSIGN TO HOTBAR
// ========================================

bool UERInventoryWidget::AssignToHotbar(
    int32 InventoryIndex,
    int32 HotbarIndex)
{
    if (InventoryComponent &&
        InventoryComponent
        ->AssignInventorySlotToHotbar(
            InventoryIndex,
            HotbarIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

// ========================================
// MOVE HOTBAR SHORTCUT
// ========================================

bool UERInventoryWidget::MoveHotbarShortcut(
    int32 FromIndex,
    int32 ToIndex)
{
    if (InventoryComponent &&
        InventoryComponent->MoveHotbarItem(
            FromIndex,
            ToIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

// ========================================
// REMOVE HOTBAR SHORTCUT
// ========================================

bool UERInventoryWidget::RemoveHotbarShortcut(
    int32 HotbarIndex)
{
    if (InventoryComponent &&
        InventoryComponent->ClearHotbarSlot(
            HotbarIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

void UERInventoryWidget::SlotAction(int32 BagIndex,bool Split,bool Store,bool Drop)
{
    if (!InventoryComponent || !InventoryComponent->InventorySlots.IsValidIndex(BagIndex)) return;
    const auto Item=InventoryComponent->InventorySlots[BagIndex];
    if (Item.IsEmpty()) return;
    if (Drop) InventoryComponent->DropStack(BagIndex);
    else if (Split) InventoryComponent->SplitStack(BagIndex,Item.Quantity/2);
    else if (Store) InventoryComponent->StoreStack(BagIndex);
    else InventoryComponent->ToggleGear(Item.ItemID);
    RefreshInventory();
}

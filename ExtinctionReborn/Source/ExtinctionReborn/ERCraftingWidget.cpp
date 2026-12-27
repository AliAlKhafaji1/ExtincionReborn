
#include "ERCraftingWidget.h"
#include "ERCraftingComponent.h"
#include "ERInventoryComponent.h"
#include "ERItemIconLibrary.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"

#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "Styling/CoreStyle.h"

namespace ERCraftingUI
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

    const FLinearColor Green(
        0.25f, 0.85f, 0.40f, 1.0f);

    const FLinearColor Red(
        0.95f, 0.20f, 0.20f, 1.0f);
}

// Initialization

void UERCraftingWidget::NativeConstruct()
{
    Super::NativeConstruct();

    LoadItemIcons();
    InitializeCrafting();
    RefreshCrafting();
}

TSharedRef<SWidget>
UERCraftingWidget::RebuildWidget()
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

void UERCraftingWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;
    CraftingComponent = nullptr;

    InitializeCrafting();
    RefreshCrafting();
}

void UERCraftingWidget::InitializeCrafting()
{
    if (IsValid(CraftingComponent))
    {
        return;
    }

    if (!IsValid(InventoryComponent))
    {
        return;
    }

    AActor* OwnerActor =
        InventoryComponent->GetOwner();

    if (!IsValid(OwnerActor))
    {
        return;
    }

    CraftingComponent =
        OwnerActor->FindComponentByClass<
        UERCraftingComponent>();

    if (!CraftingComponent)
    {
        CraftingComponent =
            NewObject<UERCraftingComponent>(
                OwnerActor);

        if (CraftingComponent)
        {
            OwnerActor->AddInstanceComponent(
                CraftingComponent);

            CraftingComponent->RegisterComponent();
        }
    }

    if (CraftingComponent &&
        CraftingComponent->GetRecipes().IsEmpty())
    {
        CraftingComponent->InitializeRecipes();
    }
}

// Item icons

void UERCraftingWidget::LoadItemIcons()
{
    UERItemIconLibrary::LoadAllIcons(ItemIcons);
}

UTexture2D* UERCraftingWidget::GetItemIcon(
    FName ItemID) const
{
    const TObjectPtr<UTexture2D>* FoundIcon =
        ItemIcons.Find(ItemID);

    return FoundIcon ? FoundIcon->Get() : nullptr;
}

// UI helpers

UTextBlock* UERCraftingWidget::CreateText(
    const FString& Text,
    int32 FontSize,
    const FLinearColor& Color)
{
    UTextBlock* TextWidget =
        WidgetTree->ConstructWidget<UTextBlock>();

    TextWidget->SetText(FText::FromString(Text));

    TextWidget->SetColorAndOpacity(
        FSlateColor(Color));

    TextWidget->SetFont(
        FCoreStyle::GetDefaultFontStyle(
            TEXT("Regular"), FontSize));

    return TextWidget;
}

UBorder* UERCraftingWidget::CreatePanel(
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

USizeBox* UERCraftingWidget::CreateIcon(
    FName ItemID,
    float IconSize)
{
    USizeBox* IconBox =
        WidgetTree->ConstructWidget<USizeBox>();

    IconBox->SetWidthOverride(IconSize);
    IconBox->SetHeightOverride(IconSize);

    UScaleBox* IconScale =
        WidgetTree->ConstructWidget<UScaleBox>();

    IconScale->SetStretch(
        EStretch::ScaleToFit);

    UImage* IconImage =
        WidgetTree->ConstructWidget<UImage>();

    UTexture2D* Texture = GetItemIcon(ItemID);

    if (Texture)
    {
        IconImage->SetBrushFromTexture(
            Texture, true);
    }
    else
    {
        IconImage->SetVisibility(
            ESlateVisibility::Hidden);
    }

    IconScale->SetContent(IconImage);
    IconBox->SetContent(IconScale);

    IconBox->SetVisibility(
        ESlateVisibility::HitTestInvisible);

    return IconBox;
}

UButton* UERCraftingWidget::CreateRecipeButton(
    FName ItemID,
    const FString& ItemName)
{
    auto* RecipeButton=WidgetTree->ConstructWidget<UERRecipeChoice>();
    RecipeButton->Recipe=ItemID;
    RecipeButton->Menu=this;
    RecipeButton->OnClicked.AddDynamic(RecipeButton,&UERRecipeChoice::Choose);

    RecipeButton->SetBackgroundColor(
        ERCraftingUI::ItemBackground);

    UHorizontalBox* RecipeRow =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    RecipeButton->SetContent(RecipeRow);

    RecipeRow->AddChildToHorizontalBox(
        CreateIcon(ItemID, 48.0f))
        ->SetPadding(FMargin(8, 2, 14, 2));

    UHorizontalBoxSlot* NameLayout =
        RecipeRow->AddChildToHorizontalBox(
            CreateText(
                ItemName,
                17,
                ERCraftingUI::White));

    NameLayout->SetVerticalAlignment(
        VAlign_Center);

    return RecipeButton;
}

// Main crafting interface

void UERCraftingWidget::BuildInterface()
{
    UHorizontalBox* Content =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    WidgetTree->RootWidget = Content;

    // Left recipe panel

    UBorder* RecipesPanel =
        CreatePanel(ERCraftingUI::Panel, 18.0f);

    UHorizontalBoxSlot* RecipesLayout =
        Content->AddChildToHorizontalBox(
            RecipesPanel);

    RecipesLayout->SetSize(
        FSlateChildSize(ESlateSizeRule::Fill));

    RecipesLayout->SetPadding(
        FMargin(0, 0, 12, 0));

    UVerticalBox* RecipesList =
        WidgetTree->ConstructWidget<UVerticalBox>();

    RecipesPanel->SetContent(RecipesList);

    RecipesList->AddChildToVerticalBox(
        CreateText(
            TEXT("CRAFTING RECIPES"),
            24,
            ERCraftingUI::White));

    RecipesList->AddChildToVerticalBox(
        CreateText(
            TEXT("AVAILABLE RECIPES"),
            13,
            ERCraftingUI::Muted))
        ->SetPadding(FMargin(0, 6, 0, 16));

    UScrollBox* RecipeScroll =
        WidgetTree->ConstructWidget<UScrollBox>();

    RecipesList->AddChildToVerticalBox(
        RecipeScroll)
        ->SetSize(
            FSlateChildSize(ESlateSizeRule::Fill));

    TArray<UButton*> RecipeButtons;
    for (const auto& Entry:GetDefault<UERCraftingComponent>()->GetRecipes())
        RecipeButtons.Add(CreateRecipeButton(Entry.RecipeID,Entry.OutputItemName.ToUpper()));

    for (UButton* RecipeButton : RecipeButtons)
    {
        USizeBox* ButtonSize =
            WidgetTree->ConstructWidget<USizeBox>();

        ButtonSize->SetHeightOverride(62.0f);
        ButtonSize->SetContent(RecipeButton);

        UBorder* ButtonBorder =
            CreatePanel(ERCraftingUI::Panel, 4.0f);

        ButtonBorder->SetContent(ButtonSize);

        RecipeScroll->AddChild(ButtonBorder);
    }

    // Right details panel

    UBorder* DetailsPanel =
        CreatePanel(ERCraftingUI::Panel, 24.0f);

    FSlateChildSize DetailsSize(
        ESlateSizeRule::Fill);

    DetailsSize.Value = 1.7f;

    Content->AddChildToHorizontalBox(DetailsPanel)
        ->SetSize(DetailsSize);

    UVerticalBox* DetailsContent =
        WidgetTree->ConstructWidget<UVerticalBox>();

    DetailsPanel->SetContent(DetailsContent);

    RecipeTitle = CreateText(
        TEXT("WOODEN PLANK"),
        30,
        ERCraftingUI::Accent);

    DetailsContent->AddChildToVerticalBox(
        RecipeTitle);

    UScrollBox* DetailsScroll =
        WidgetTree->ConstructWidget<UScrollBox>();

    DetailsContent->AddChildToVerticalBox(
        DetailsScroll)
        ->SetSize(
            FSlateChildSize(ESlateSizeRule::Fill));

    RecipeDetails =
        WidgetTree->ConstructWidget<UVerticalBox>();

    DetailsScroll->AddChild(RecipeDetails);

    CraftingStatus = CreateText(
        TEXT("Select a recipe"),
        16,
        ERCraftingUI::Muted);

    DetailsContent->AddChildToVerticalBox(
        CraftingStatus)
        ->SetPadding(FMargin(0, 10, 0, 14));

    QueueText=CreateText(TEXT(""),14,ERCraftingUI::Muted);
    DetailsContent->AddChildToVerticalBox(QueueText);
    auto* Cancel=WidgetTree->ConstructWidget<UButton>();
    Cancel->SetContent(CreateText(TEXT("CANCEL QUEUE"),14,ERCraftingUI::White));
    Cancel->OnClicked.AddDynamic(this,&UERCraftingWidget::CancelQueue);
    DetailsContent->AddChildToVerticalBox(Cancel);
    CraftButton =
        WidgetTree->ConstructWidget<UButton>();

    CraftButton->SetBackgroundColor(
        ERCraftingUI::Accent);

    UTextBlock* CraftText = CreateText(
        TEXT("CRAFT 1   |   SHIFT 5"),
        20,
        ERCraftingUI::White);

    CraftText->SetJustification(
        ETextJustify::Center);

    CraftButton->SetContent(CraftText);

    CraftButton->OnClicked.AddDynamic(
        this, &UERCraftingWidget::CraftSelectedItem);

    USizeBox* CraftButtonSize =
        WidgetTree->ConstructWidget<USizeBox>();

    CraftButtonSize->SetHeightOverride(64.0f);
    CraftButtonSize->SetContent(CraftButton);

    DetailsContent->AddChildToVerticalBox(
        CraftButtonSize);

    RefreshCrafting();
}

// Recipe selection

void UERCraftingWidget::SelectRecipe(
    FName RecipeID)
{
    SelectedRecipeID = RecipeID;
    RefreshCrafting();
}

void UERCraftingWidget::SelectStoneAxe()
{
    SelectRecipe(TEXT("StoneAxe"));
}

void UERCraftingWidget::SelectStonePickaxe()
{
    SelectRecipe(TEXT("StonePickaxe"));
}

void UERCraftingWidget::SelectRope()
{
    SelectRecipe(TEXT("Rope"));
}

void UERCraftingWidget::SelectWoodenPlank()
{
    SelectRecipe(TEXT("WoodenPlank"));
}

void UERCraftingWidget::SelectCampfire()
{
    SelectRecipe(TEXT("Campfire"));
}

void UERCraftingWidget::SelectPack() { SelectRecipe(TEXT("WovenPack")); }
void UERCraftingWidget::SelectBoots() { SelectRecipe(TEXT("TrailBoots")); }

// Refresh recipe details

void UERCraftingWidget::RefreshCrafting()
{
    if (!RecipeDetails ||
        !RecipeTitle ||
        !CraftingStatus ||
        !CraftButton)
    {
        return;
    }

    RecipeDetails->ClearChildren();
    CraftButton->SetIsEnabled(false);

    if (!IsValid(CraftingComponent) ||
        !IsValid(InventoryComponent))
    {
        CraftingStatus->SetText(
            FText::FromString(
                TEXT("Crafting unavailable")));

        return;
    }

    const FERCraftingRecipe* SelectedRecipe =
        nullptr;

    for (const FERCraftingRecipe& Recipe :
        CraftingComponent->GetRecipes())
    {
        if (Recipe.RecipeID == SelectedRecipeID)
        {
            SelectedRecipe = &Recipe;
            break;
        }
    }

    if (!SelectedRecipe)
    {
        CraftingStatus->SetText(
            FText::FromString(
                TEXT("Recipe not found")));

        return;
    }

    RecipeTitle->SetText(
        FText::FromString(
            SelectedRecipe->OutputItemName.ToUpper()));

    // Selected item preview

    UBorder* PreviewPanel =
        CreatePanel(
            ERCraftingUI::ItemBackground, 8.0f);

    PreviewPanel->SetHorizontalAlignment(
        HAlign_Center);

    PreviewPanel->SetVerticalAlignment(
        VAlign_Center);

    PreviewPanel->SetContent(
        CreateIcon(
            SelectedRecipe->OutputItemID,
            108.0f));

    RecipeDetails->AddChildToVerticalBox(
        PreviewPanel)
        ->SetPadding(FMargin(0, 10, 0, 10));

    RecipeDetails->AddChildToVerticalBox(
        CreateText(
            TEXT("REQUIRED MATERIALS"),
            17,
            ERCraftingUI::Muted))
        ->SetPadding(FMargin(0, 0, 0, 10));



    for (const FERCraftingIngredient& Ingredient :
        SelectedRecipe->Ingredients)
    {
        const int32 Available =
            InventoryComponent->GetUsableCount(
                Ingredient.ItemID);

        const bool bEnough =
            Available >= Ingredient.Quantity;



        UBorder* MaterialPanel =
            CreatePanel(
                ERCraftingUI::ItemBackground, 8.0f);

        UHorizontalBox* MaterialRow =
            WidgetTree->ConstructWidget<UHorizontalBox>();

        MaterialPanel->SetContent(MaterialRow);

        MaterialRow->AddChildToHorizontalBox(
            CreateIcon(Ingredient.ItemID, 32.0f))
            ->SetPadding(FMargin(0, 0, 12, 0));

        UHorizontalBoxSlot* NameLayout =
            MaterialRow->AddChildToHorizontalBox(
                CreateText(
                    Ingredient.ItemID.ToString(),
                    17,
                    ERCraftingUI::White));

        NameLayout->SetSize(
            FSlateChildSize(ESlateSizeRule::Fill));

        NameLayout->SetVerticalAlignment(
            VAlign_Center);

        UHorizontalBoxSlot* QuantityLayout =
            MaterialRow->AddChildToHorizontalBox(
                CreateText(
                    FString::Printf(
                        TEXT("%d / %d"),
                        Available,
                        Ingredient.Quantity),
                    17,
                    bEnough
                    ? ERCraftingUI::Green
                    : ERCraftingUI::Red));

        QuantityLayout->SetVerticalAlignment(
            VAlign_Center);

        RecipeDetails->AddChildToVerticalBox(
            MaterialPanel)
            ->SetPadding(FMargin(0, 0, 0, 6));
    }

    RecipeDetails->AddChildToVerticalBox(
        CreateText(
            FString::Printf(
                TEXT("OUTPUT: %d x %s"),
                SelectedRecipe->OutputQuantity,
                *SelectedRecipe->OutputItemName),
            16,
            ERCraftingUI::White))
        ->SetPadding(FMargin(0, 10, 0, 0));

    FString StatusText;
    const bool bCanCraft=CraftingComponent->CanCraft(SelectedRecipeID,InventoryComponent,&StatusText);
    CraftButton->SetIsEnabled(bCanCraft);
    if (bCanCraft) StatusText=TEXT("READY TO CRAFT");

    CraftingStatus->SetText(
        FText::FromString(StatusText));

    CraftingStatus->SetColorAndOpacity(
        FSlateColor(
            bCanCraft
            ? ERCraftingUI::Green
            : ERCraftingUI::Red));
}

// Craft item

void UERCraftingWidget::CraftSelectedItem()
{
    if (!IsValid(CraftingComponent) ||
        !IsValid(InventoryComponent))
    {
        return;
    }

    const auto* PC=GetOwningPlayer();
    const int32 Count=PC && (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift))?5:1;
    CraftingComponent->OnFinished.RemoveAll(this);
    CraftingComponent->OnFinished.AddUObject(this,&UERCraftingWidget::JobDone);
    if (!CraftingComponent->Enqueue(SelectedRecipeID,Count,InventoryComponent))
    {
        CraftingStatus->SetText(FText::FromString(TEXT("Check materials, space or queue limit")));
        return;
    }
    RefreshCrafting();
}

void UERRecipeChoice::Choose(){ if (Menu.IsValid()) Menu->SelectRecipe(Recipe); }
void UERCraftingWidget::JobDone(){ OnItemCrafted.Broadcast(); RefreshCrafting(); }
void UERCraftingWidget::CancelQueue(){ if (CraftingComponent) CraftingComponent->CancelJobs(); RefreshCrafting(); }
void UERCraftingWidget::NativeTick(const FGeometry& G,float Delta)
{
    Super::NativeTick(G,Delta);
    NextUpdate-=Delta;
    if (NextUpdate<=0.f && QueueText && CraftingComponent)
    {
        NextUpdate=.2f;
        QueueText->SetText(FText::FromString(CraftingComponent->Describe(SelectedRecipeID,InventoryComponent)));
    }
}

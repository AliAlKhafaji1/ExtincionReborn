#include "ERCharacterPreviewWidget.h"
#include "EREquipmentView.h"
#include "ERCharacter.h"
#include "ERSurvivalComponent.h"
#include "Blueprint/WidgetTree.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"

namespace ERCharacterPreviewUI
{
    const FLinearColor PreviewBackground(
        0.015f, 0.022f, 0.03f, 1.0f);

    const FLinearColor Accent(
        1.0f, 0.38f, 0.08f, 1.0f);

    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);
}

void UERCharacterPreviewWidget::NativeConstruct()
{
    Super::NativeConstruct();

    RefreshCharacterPreview();
}

TSharedRef<SWidget>
UERCharacterPreviewWidget::RebuildWidget()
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

UTextBlock* UERCharacterPreviewWidget::CreateText(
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

UBorder* UERCharacterPreviewWidget::CreatePanel(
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

void UERCharacterPreviewWidget::BuildInterface()
{
    UVerticalBox* Root =
        WidgetTree->ConstructWidget<UVerticalBox>();

    WidgetTree->RootWidget = Root;

    // Character title

    Root->AddChildToVerticalBox(
        CreateText(
            TEXT("CHARACTER"),
            23,
            ERCharacterPreviewUI::White));

    // Survivor name

    CharacterNameText =
        CreateText(
            CharacterName,
            15,
            ERCharacterPreviewUI::Accent);

    Root->AddChildToVerticalBox(
        CharacterNameText)
        ->SetPadding(
            FMargin(0, 8, 0, 4));

    // Character level

    CharacterLevelText =
        CreateText(
            TEXT("LEVEL 1"),
            12,
            ERCharacterPreviewUI::Muted);

    Root->AddChildToVerticalBox(
        CharacterLevelText);

    // Only show controls for installed, skeleton-compatible cosmetic variants.
    auto* AppearanceRow=WidgetTree->ConstructWidget<UHorizontalBox>();
    Root->AddChildToVerticalBox(AppearanceRow)->SetPadding(FMargin(0,4,0,0));
    for (int32 AppearanceIndex=0;AppearanceIndex<3;++AppearanceIndex)
    {
        auto* Button=WidgetTree->ConstructWidget<UButton>();
        auto* Label=CreateText(TEXT(""),10,ERCharacterPreviewUI::White);
        Button->AddChild(Label);
        Button->SetVisibility(ESlateVisibility::Collapsed);
        AppearanceButtons.Add(Button);
        AppearanceLabels.Add(Label);
        auto* Layout=AppearanceRow->AddChildToHorizontalBox(Button);
        Layout->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Layout->SetPadding(FMargin(1,0));
        if (AppearanceIndex==0) Button->OnClicked.AddDynamic(this,&UERCharacterPreviewWidget::CycleHair);
        else if (AppearanceIndex==1) Button->OnClicked.AddDynamic(this,&UERCharacterPreviewWidget::CycleBeard);
        else Button->OnClicked.AddDynamic(this,&UERCharacterPreviewWidget::CycleBrows);
    }

    // Preview panel

    UBorder* PreviewPanel =
        CreatePanel(
            ERCharacterPreviewUI::PreviewBackground,
            12.0f);

    UVerticalBoxSlot* PreviewLayout =
        Root->AddChildToVerticalBox(
            PreviewPanel);

    PreviewLayout->SetSize(
        FSlateChildSize(
            ESlateSizeRule::Fill));

    PreviewLayout->SetPadding(
        FMargin(0, 12, 0, 0));

    UOverlay* PreviewOverlay =
        WidgetTree->ConstructWidget<UOverlay>();

    PreviewPanel->SetContent(
        PreviewOverlay);

    // Render target image

    PreviewImage =
        WidgetTree->ConstructWidget<UImage>();

    PreviewImage->SetVisibility(
        ESlateVisibility::Collapsed);

    // Maintain the square camera aspect ratio even in narrow inventory layouts.
    auto* ImageScale=WidgetTree->ConstructWidget<UScaleBox>();
    ImageScale->SetStretch(EStretch::ScaleToFit);
    ImageScale->SetContent(PreviewImage);
    UOverlaySlot* ImageLayout =
        PreviewOverlay->AddChildToOverlay(ImageScale);

    ImageLayout->SetHorizontalAlignment(
        HAlign_Fill);

    ImageLayout->SetVerticalAlignment(
        VAlign_Fill);

    // Placeholder

    PreviewPlaceholder =
        CreateText(
            TEXT("3D character model unavailable"),
            14,
            ERCharacterPreviewUI::Muted);

    PreviewPlaceholder->SetAutoWrapText(true);
    PreviewPlaceholder->SetJustification(
        ETextJustify::Center);

    UOverlaySlot* PlaceholderLayout =
        PreviewOverlay->AddChildToOverlay(
            PreviewPlaceholder);

    PlaceholderLayout->SetHorizontalAlignment(
        HAlign_Center);

    PlaceholderLayout->SetVerticalAlignment(
        VAlign_Center);

    PreviewVitalsText=CreateText(TEXT(""),12,ERCharacterPreviewUI::White);
    PreviewVitalsText->SetJustification(ETextJustify::Center);
    PreviewVitalsText->SetVisibility(ESlateVisibility::Collapsed);
    Root->AddChildToVerticalBox(PreviewVitalsText)->SetPadding(FMargin(0,6,0,0));

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::SetCharacterName(
    const FString& NewName)
{
    CharacterName =
        NewName.IsEmpty()
        ? TEXT("SURVIVOR")
        : NewName;

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::SetCharacterLevel(
    int32 NewLevel)
{
    CharacterLevel =
        FMath::Max(1, NewLevel);

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::SetPreviewRenderTarget(
    UTextureRenderTarget2D* NewRenderTarget)
{
    PreviewRenderTarget = NewRenderTarget;
    PreviewMaterial = nullptr;

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::SetPreviewMaterial(
    UMaterialInterface* NewMaterial)
{
    PreviewMaterial = NewMaterial;
    PreviewRenderTarget = nullptr;

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::ClearPreview()
{
    PreviewRenderTarget = nullptr;
    PreviewMaterial = nullptr;

    RefreshCharacterPreview();
}

void UERCharacterPreviewWidget::RefreshCharacterPreview()
{
    if (CharacterNameText)
    {
        CharacterNameText->SetText(
            FText::FromString(
                CharacterName));
    }

    if (CharacterLevelText)
    {
        CharacterLevelText->SetText(
            FText::FromString(
                FString::Printf(
                    TEXT("LEVEL %d"),
                    CharacterLevel)));
    }

    if (!PreviewImage ||
        !PreviewPlaceholder)
    {
        return;
    }

    bool bHasPreview = false;

    if (PreviewMaterial)
    {
        PreviewImage->SetBrushFromMaterial(
            PreviewMaterial.Get());

        bHasPreview = true;
    }
    else if (PreviewRenderTarget)
    {
        FSlateBrush PreviewBrush;

        PreviewBrush.SetResourceObject(
            PreviewRenderTarget.Get());

        PreviewBrush.DrawAs =
            ESlateBrushDrawType::Image;
        PreviewBrush.ImageSize=FVector2D(PreviewRenderTarget->SizeX,PreviewRenderTarget->SizeY);

        PreviewImage->SetBrush(
            PreviewBrush);

        bHasPreview = true;
    }
    else
    {
        PreviewImage->SetBrush(
            FSlateBrush());
    }

    PreviewImage->SetVisibility(
        bHasPreview
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed);

    PreviewPlaceholder->SetVisibility(
        bHasPreview
        ? ESlateVisibility::Collapsed
        : ESlateVisibility::HitTestInvisible);
    if (PreviewVitalsText)
        PreviewVitalsText->SetVisibility(bHasPreview?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
}

FReply UERCharacterPreviewWidget::NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (!PreviewImage || !PreviewRenderTarget || !PreviewImage->GetCachedGeometry().IsUnderLocation(Event.GetScreenSpacePosition()))
        return Super::NativeOnMouseWheel(Geometry,Event);
    const float Step=15.f*Event.GetWheelDelta();
    if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()); Player && Player->EquipmentView)
        if (auto* RT=Player->EquipmentView->Inspect(NAME_None,true,Step))
        {
            SetPreviewRenderTarget(RT);
            return FReply::Handled();
        }
    return Super::NativeOnMouseWheel(Geometry,Event);
}

void UERCharacterPreviewWidget::CycleHair() { CycleAppearance(0); }
void UERCharacterPreviewWidget::CycleBeard() { CycleAppearance(1); }
void UERCharacterPreviewWidget::CycleBrows() { CycleAppearance(2); }

void UERCharacterPreviewWidget::CycleAppearance(int32 AppearanceIndex)
{
    auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn());
    if (Player && Player->EquipmentView && Player->IsInventoryOpen() &&
        Player->EquipmentView->CycleAppearance(AppearanceIndex))
    {
        StatusDelay=0.f;
        UpdateAppearanceControls();
    }
}

void UERCharacterPreviewWidget::UpdateAppearanceControls()
{
    auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn());
    for (int32 AppearanceIndex=0;AppearanceIndex<AppearanceButtons.Num();++AppearanceIndex)
    {
        auto* Button=AppearanceButtons[AppearanceIndex].Get();
        auto* Label=AppearanceLabels[AppearanceIndex].Get();
        const FString Name=Player && Player->EquipmentView ?
            Player->EquipmentView->AppearanceLabel(AppearanceIndex) : FString();
        Button->SetVisibility(Name.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
        if (!Name.IsEmpty() && Label->GetText().ToString()!=Name)
            Label->SetText(FText::FromString(Name));
    }
}

void UERCharacterPreviewWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if (!PreviewPlaceholder) return;
    StatusDelay-=DeltaSeconds;
    if (StatusDelay>0.f) return;
    StatusDelay=.25f;
    UpdateAppearanceControls();
    auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn());
    const auto* Stats=Player?Player->SurvivalComponent.Get():nullptr;
    if (!Stats) return;
    // Dedicated scene capture can update the actual outfit without interrupting an item preview.
    if (!PreviewMaterial && Player->EquipmentView && Player->IsInventoryOpen())
    {
        auto* RT=Player->EquipmentView->Inspect(NAME_None,true,0.f);
        if (RT!=PreviewRenderTarget.Get()) SetPreviewRenderTarget(RT);
    }
    const FString Info=FString::Printf(TEXT("Health  %.0f%%     Stamina  %.0f%%\nFood  %.0f%%     Water  %.0f%%\n%.0f °C     Rain  %.0f%%"),
        Stats->Health,Stats->Stamina,Stats->Hunger,Stats->Thirst,Stats->AmbientCelsius,Stats->RainIntensity*100.f);
    if (PreviewVitalsText && PreviewVitalsText->GetText().ToString()!=Info)
        PreviewVitalsText->SetText(FText::FromString(Info));
    const FString Missing=TEXT("3D character model unavailable\n\n")+Info;
    if (PreviewPlaceholder->GetText().ToString()!=Missing)
        PreviewPlaceholder->SetText(FText::FromString(Missing));
}


#include "ERInventorySlotWidget.h"
#include "ERInventoryComponent.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "ERInventoryWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/DragDropOperation.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/ProgressBar.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScaleBox.h"

#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "InputCoreTypes.h"

void UERInventorySlotWidget::InitializeSlot(
    UERInventoryWidget* NewInventoryOwner,
    int32 NewIndex,
    const FString& NewItemName,
    int32 NewQuantity,
    UTexture2D* NewIcon,
    bool bNewHotbarSlot, int32 NewWear)
{
    InventoryOwner = NewInventoryOwner;
    SlotIndex = NewIndex;
    ItemName = NewItemName;
    ItemQuantity = NewQuantity;
    WearValue = NewWear;
    ItemIcon = NewIcon;
    bHotbarSlot = bNewHotbarSlot;

    SetIsFocusable(false);
    SetVisibility(ESlateVisibility::Visible);
}

TSharedRef<SWidget>
UERInventorySlotWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this, TEXT("WidgetTree")
        );
    }

    if (!WidgetTree->RootWidget)
    {
        BuildSlot();
    }

    return Super::RebuildWidget();
}

void UERInventorySlotWidget::BuildSlot()
{
    SlotBorder =
        WidgetTree->ConstructWidget<UBorder>();

    WidgetTree->RootWidget = SlotBorder;

    SlotBorder->SetPadding(FMargin(1.5f));

    SlotBackground =
        WidgetTree->ConstructWidget<UBorder>();

    SlotBackground->SetPadding(FMargin(5.0f));

    SlotBorder->SetContent(SlotBackground);

    USizeBox* ItemSize =
        WidgetTree->ConstructWidget<USizeBox>();

    ItemSize->SetWidthOverride(
        bHotbarSlot ? 110.0f : 83.0f
    );

    ItemSize->SetHeightOverride(
        bHotbarSlot ? 72.0f : 70.0f
    );

    SlotBackground->SetContent(ItemSize);

    UOverlay* ItemOverlay =
        WidgetTree->ConstructWidget<UOverlay>();

    ItemSize->SetContent(ItemOverlay);

    auto MakeText =
        [this](
            const FString& Value,
            int32 FontSize,
            const FLinearColor& Color)
        {
            UTextBlock* Result =
                WidgetTree->ConstructWidget<UTextBlock>();

            Result->SetText(FText::FromString(Value));

            Result->SetFont(
                FCoreStyle::GetDefaultFontStyle(
                    TEXT("Regular"), FontSize
                )
            );

            Result->SetColorAndOpacity(
                FSlateColor(Color)
            );

            Result->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );

            return Result;
        };

    // ITEM ICON

    if (ItemQuantity > 0 && ItemIcon)
    {
        UImage* ItemImage =
            WidgetTree->ConstructWidget<UImage>();

        ItemImage->SetBrushFromTexture(
            ItemIcon, true
        );

        USizeBox* IconSize =
            WidgetTree->ConstructWidget<USizeBox>();

        const float IconDimension =
            bHotbarSlot ? 56.0f : 58.0f;

        IconSize->SetWidthOverride(IconDimension);
        IconSize->SetHeightOverride(IconDimension);

        UScaleBox* IconScale =
            WidgetTree->ConstructWidget<UScaleBox>();

        IconScale->SetStretch(
            EStretch::ScaleToFit
        );

        IconScale->SetContent(ItemImage);
        IconSize->SetContent(IconScale);

        IconSize->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );

        UOverlaySlot* IconPosition =
            ItemOverlay->AddChildToOverlay(IconSize);

        IconPosition->SetHorizontalAlignment(
            HAlign_Center
        );

        IconPosition->SetVerticalAlignment(
            VAlign_Top
        );

        IconPosition->SetPadding(
            FMargin(0, 5, 0, 0)
        );
    }

    // SLOT NUMBER

    const FString Number =
        bHotbarSlot
        ? FString::FromInt((SlotIndex + 1) % 10)
        : FString::Printf(
            TEXT("%02d"), SlotIndex + 1
        );

    UTextBlock* NumberText =
        MakeText(
            Number,
            11,
            FLinearColor(0.55f, 0.62f, 0.68f)
        );

    UOverlaySlot* NumberPosition =
        ItemOverlay->AddChildToOverlay(NumberText);

    NumberPosition->SetHorizontalAlignment(
        HAlign_Left
    );

    NumberPosition->SetVerticalAlignment(
        VAlign_Top
    );

    // ITEM NAME AND QUANTITY

    if (ItemQuantity > 0)
    {
        UTextBlock* NameText =
            MakeText(
                ItemName,
                11,
                FLinearColor::White
            );

        UScaleBox* NameBox = WidgetTree->ConstructWidget<UScaleBox>();
        NameBox->SetStretch(EStretch::ScaleToFit);
        NameBox->SetStretchDirection(EStretchDirection::DownOnly);
        NameBox->SetContent(NameText);
        if(ItemIcon) NameBox->SetVisibility(ESlateVisibility::Collapsed);
        UOverlaySlot* NamePosition = ItemOverlay->AddChildToOverlay(NameBox);
        NamePosition->SetPadding(FMargin(0.f,0.f,ItemQuantity >= 100 ? 33.f : 23.f,0.f));

        NamePosition->SetHorizontalAlignment(
            HAlign_Fill
        );

        NamePosition->SetVerticalAlignment(
            VAlign_Bottom
        );

        UTextBlock* QuantityText =
            MakeText(
                FString::Printf(
                    TEXT("x%d"), ItemQuantity
                ),
                12,
                FLinearColor(1.f, 0.54f, 0.075f)
            );

        UOverlaySlot* QuantityPosition =
            ItemOverlay->AddChildToOverlay(
                QuantityText
            );

        QuantityPosition->SetHorizontalAlignment(
            HAlign_Right
        );

        QuantityPosition->SetVerticalAlignment(
            VAlign_Bottom
        );

        if (WearValue>=0)
        {
            QuantityText->SetVisibility(ESlateVisibility::Collapsed);
            NamePosition->SetPadding(FMargin(0,0,0,8));
            auto* Box=WidgetTree->ConstructWidget<USizeBox>();
            Box->SetHeightOverride(8.f);
            auto* Meter=WidgetTree->ConstructWidget<UProgressBar>();
            const float Fraction=FMath::Clamp(WearValue*.01f,0.f,1.f);
            Meter->SetPercent(Fraction);
            auto WearStyle=Meter->GetWidgetStyle();
            WearStyle.BackgroundImage=FSlateRoundedBoxBrush(FLinearColor(.015f,.014f,.012f),1.f,FLinearColor(.26f,.22f,.13f),1.f);
            WearStyle.FillImage=FSlateRoundedBoxBrush(FLinearColor::White,1.f);
            Meter->SetWidgetStyle(WearStyle);
            Meter->SetBorderPadding(FVector2D(1,1));
            Meter->SetFillColorAndOpacity(FERInventoryItem::WearTint64(Fraction));
            Box->SetContent(Meter);
            auto* MeterSlot=ItemOverlay->AddChildToOverlay(Box);
            MeterSlot->SetHorizontalAlignment(HAlign_Fill);
            MeterSlot->SetVerticalAlignment(VAlign_Bottom);
            MeterSlot->SetPadding(FMargin(3,0,3,1));
        }
        const FString HelpText =
            bHotbarSlot
            ? TEXT("Right click to remove shortcut")
            : TEXT("Drag to move or assign to hotbar");

        SetToolTipText(
            FText::FromString(
                FString::Printf(
                    TEXT("%s\nQuantity: %d\n%s"),
                    *ItemName,
                    ItemQuantity,
                    *HelpText
                )
            )
        );
    }

    UpdateAppearance();
}

void UERInventorySlotWidget::NativeOnMouseEnter(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseEnter(
        InGeometry, InMouseEvent
    );

    bHovered = true;

    UpdateAppearance();
}

void UERInventorySlotWidget::NativeOnMouseLeave(
    const FPointerEvent& InMouseEvent)
{
    Super::NativeOnMouseLeave(InMouseEvent);

    bHovered = false;

    UpdateAppearance();
}

void UERInventorySlotWidget::SetSelected(
    bool bNewSelected)
{
    bSelected = bNewSelected;

    UpdateAppearance();
}

void UERInventorySlotWidget::UpdateAppearance()
{
    if (!SlotBorder || !SlotBackground)
    {
        return;
    }

    if (bSelected)
    {
        SlotBorder->SetBrushColor(
            FLinearColor(1.f, 0.54f, 0.075f)
        );
    }
    else if (bHovered)
    {
        SlotBorder->SetBrushColor(
            FLinearColor(0.75f, 0.42f, 0.16f)
        );
    }
    else
    {
        SlotBorder->SetBrushColor(
            FLinearColor(0.17f, 0.145f, 0.105f)
        );
    }

    SlotBackground->SetBrushColor(
        bHovered || bSelected
        ? FLinearColor(0.12f, 0.15f, 0.18f)
        : FLinearColor(0.007f, 0.009f, 0.012f)
    );
}

FReply UERInventorySlotWidget::NativeOnMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent)
{
    if (InMouseEvent.GetEffectingButton()==EKeys::RightMouseButton && InventoryOwner && !bHotbarSlot)
    {
        InventoryOwner->SlotAction(SlotIndex,InMouseEvent.IsShiftDown(),InMouseEvent.IsControlDown(),InMouseEvent.IsAltDown());
        return FReply::Handled();
    }
    // REMOVE HOTBAR SHORTCUT

    if (InMouseEvent.GetEffectingButton()
        == EKeys::RightMouseButton)
    {
        if (bHotbarSlot && InventoryOwner)
        {
            InventoryOwner->RemoveHotbarShortcut(
                SlotIndex
            );

            return FReply::Handled();
        }
    }

    // SELECT OR DRAG

    if (InMouseEvent.GetEffectingButton()
        == EKeys::LeftMouseButton)
    {
        if (InventoryOwner)
        {
            if (bHotbarSlot)
            {
                InventoryOwner->SelectHotbarSlot(
                    SlotIndex
                );
            }
            else
            {
                InventoryOwner->SelectSlot(
                    SlotIndex
                );
            }
        }

        if (ItemQuantity > 0)
        {
            return UWidgetBlueprintLibrary
                ::DetectDragIfPressed(
                    InMouseEvent,
                    this,
                    EKeys::LeftMouseButton
                ).NativeReply;
        }

        return FReply::Handled();
    }

    return Super::NativeOnMouseButtonDown(
        InGeometry, InMouseEvent
    );
}

void UERInventorySlotWidget::NativeOnDragDetected(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent,
    UDragDropOperation*& OutOperation)
{
    Super::NativeOnDragDetected(
        InGeometry,
        InMouseEvent,
        OutOperation
    );

    if (ItemQuantity <= 0 || !InventoryOwner)
    {
        return;
    }

    UDragDropOperation* DragOperation =
        NewObject<UDragDropOperation>(this);

    DragOperation->Payload = this;
    DragOperation->Pivot = EDragPivot::MouseDown;

    UERInventorySlotWidget* DragVisual =
        CreateWidget<UERInventorySlotWidget>(
            GetOwningPlayer(),
            UERInventorySlotWidget::StaticClass()
        );

    if (DragVisual)
    {
        DragVisual->InitializeSlot(
            InventoryOwner,
            SlotIndex,
            ItemName,
            ItemQuantity,
            ItemIcon, bHotbarSlot, WearValue);

        DragVisual->SetRenderOpacity(0.85f);

        DragVisual->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );

        DragOperation->DefaultDragVisual =
            DragVisual;
    }

    OutOperation = DragOperation;
}

bool UERInventorySlotWidget::NativeOnDrop(
    const FGeometry& InGeometry,
    const FDragDropEvent& InDragDropEvent,
    UDragDropOperation* InOperation)
{
    if (!InOperation || !InventoryOwner)
    {
        return false;
    }

    UERInventorySlotWidget* SourceWidget =
        Cast<UERInventorySlotWidget>(
            InOperation->Payload
        );

    if (!SourceWidget ||
        SourceWidget->InventoryOwner != InventoryOwner)
    {
        return false;
    }

    const int32 SourceIndex =
        SourceWidget->GetSlotIndex();

    const bool bSourceHotbar =
        SourceWidget->IsHotbarSlot();

    if (SourceIndex == SlotIndex &&
        bSourceHotbar == bHotbarSlot)
    {
        return true;
    }

    // INVENTORY TO HOTBAR

    if (!bSourceHotbar && bHotbarSlot)
    {
        return InventoryOwner->AssignToHotbar(
            SourceIndex,
            SlotIndex
        );
    }

    // HOTBAR TO HOTBAR

    if (bSourceHotbar && bHotbarSlot)
    {
        return InventoryOwner->MoveHotbarShortcut(
            SourceIndex,
            SlotIndex
        );
    }

    // HOTBAR TO INVENTORY
    // REMOVE SHORTCUT ONLY

    if (bSourceHotbar && !bHotbarSlot)
    {
        return InventoryOwner->RemoveHotbarShortcut(
            SourceIndex
        );
    }

    // INVENTORY TO INVENTORY

    return InventoryOwner->MoveInventoryItem(
        SourceIndex,
        SlotIndex
    );
}


#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERInventorySlotWidget.generated.h"

class UERInventoryWidget;
class UBorder;
class UTexture2D;
class UDragDropOperation;

UCLASS()
class EXTINCTIONREBORN_API UERInventorySlotWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void InitializeSlot(
        UERInventoryWidget* NewInventoryOwner,
        int32 NewIndex,
        const FString& NewItemName,
        int32 NewQuantity,
        UTexture2D* NewIcon,
        bool bNewHotbarSlot = false, int32 NewWear = -1
    );

    void SetSelected(bool bNewSelected);

    int32 GetSlotIndex() const
    {
        return SlotIndex;
    }

    bool IsHotbarSlot() const
    {
        return bHotbarSlot;
    }

protected:

    virtual TSharedRef<SWidget> RebuildWidget() override;

    virtual void NativeOnMouseEnter(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    virtual void NativeOnMouseLeave(
        const FPointerEvent& InMouseEvent
    ) override;

    virtual FReply NativeOnMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    virtual void NativeOnDragDetected(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent,
        UDragDropOperation*& OutOperation
    ) override;

    virtual bool NativeOnDrop(
        const FGeometry& InGeometry,
        const FDragDropEvent& InDragDropEvent,
        UDragDropOperation* InOperation
    ) override;

private:

    UPROPERTY()
    TObjectPtr<UERInventoryWidget> InventoryOwner;

    UPROPERTY()
    TObjectPtr<UTexture2D> ItemIcon;

    UPROPERTY()
    TObjectPtr<UBorder> SlotBorder;

    UPROPERTY()
    TObjectPtr<UBorder> SlotBackground;

    int32 SlotIndex = INDEX_NONE;

    FString ItemName;

    int32 ItemQuantity = 0;
    int32 WearValue = -1;

    bool bHovered = false;
    bool bSelected = false;
    bool bHotbarSlot = false;

    void BuildSlot();

    void UpdateAppearance();
};

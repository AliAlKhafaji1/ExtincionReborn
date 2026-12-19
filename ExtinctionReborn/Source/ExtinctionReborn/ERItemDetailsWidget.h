
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERItemDetailsWidget.generated.h"

class UERInventoryComponent;
class UTextBlock;
class UImage;
class UBorder;
class UTexture2D;

UCLASS()
class EXTINCTIONREBORN_API UERItemDetailsWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void SetInventoryComponent(
        UERInventoryComponent* NewInventory);

    void SelectItem(int32 Index);

    void RefreshItemDetails();

    void ClearSelection();

protected:
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event) override;

    virtual void NativeConstruct() override;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UERInventoryComponent> InventoryComponent;

    UPROPERTY()
    TObjectPtr<UTextBlock> ItemNameText;

    UPROPERTY()
    TObjectPtr<UTextBlock> CategoryText;

    UPROPERTY()
    TObjectPtr<UTextBlock> QuantityText;

    UPROPERTY()
    TObjectPtr<UTextBlock> DescriptionText;

    UPROPERTY()
    TObjectPtr<UImage> ItemImage;
    UPROPERTY() TObjectPtr<class USizeBox> IconSize;
    UPROPERTY() TObjectPtr<UImage> Detail;
    UPROPERTY() TObjectPtr<UTextBlock> DetailHeading;
    bool bInteractive=false;

    UPROPERTY()
    TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

    int32 SelectedSlotIndex = INDEX_NONE;

    void BuildInterface();

    void LoadItemIcons();

    void ShowEmptyDetails(
        const FString& Message);

    FString GetItemCategory(
        FName ItemID) const;

    FString GetItemDescription(
        FName ItemID) const;

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);
};

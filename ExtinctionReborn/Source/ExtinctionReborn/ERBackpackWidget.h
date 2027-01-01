
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERBackpackWidget.generated.h"

class UERInventoryWidget;
class UERInventoryComponent;
class UERInventorySlotWidget;
class UUniformGridPanel;
class UTextBlock;
class UBorder;
class UTexture2D;

UCLASS()
class EXTINCTIONREBORN_API UERBackpackWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void InitializeBackpack(
        UERInventoryWidget* NewOwner,
        UERInventoryComponent* NewInventory);

    void SetInventoryComponent(
        UERInventoryComponent* NewInventory);

    void RefreshBackpack();

    void SelectSlot(int32 Index);

    int32 GetSelectedSlotIndex() const;

protected:

    virtual void NativeConstruct() override;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UERInventoryWidget> InventoryOwner;

    UPROPERTY()
    TObjectPtr<UERInventoryComponent> InventoryComponent;

    UPROPERTY()
    TObjectPtr<UUniformGridPanel> InventoryGrid;

    UPROPERTY()
    TObjectPtr<UTextBlock> SlotCounter;

    UPROPERTY()
    TArray<TObjectPtr<UERInventorySlotWidget>> SlotWidgets;

    UPROPERTY()
    TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

    int32 SelectedSlotIndex = INDEX_NONE;

    void BuildInterface();
    FString Search;
    int32 FilterIndex=0;
    int32 OrderIndex=0;
    UFUNCTION() void SearchChanged(const FText& Value);
    UFUNCTION() void CycleFilter();
    UPROPERTY() TArray<TObjectPtr<class UButton>> Filters64;
    UFUNCTION() void AllItems();
    UFUNCTION() void ToolsItems();
    UFUNCTION() void GearItems();
    UFUNCTION() void FoodItems();
    UFUNCTION() void StationItems();
    UFUNCTION() void MaterialItems();

    UFUNCTION() void CycleSort();
    UFUNCTION() void Unequip();
    UFUNCTION() void Withdraw();
    UFUNCTION() void NextStored();
    UPROPERTY() TObjectPtr<UTextBlock> StorageLabel;
    UPROPERTY() TObjectPtr<UTextBlock> FilterLabel;
    UPROPERTY() TObjectPtr<UTextBlock> SortLabel;

    void LoadItemIcons();

    void UpdateSlotCounter();

    UTexture2D* GetItemIcon(FName ItemID) const;

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);
};

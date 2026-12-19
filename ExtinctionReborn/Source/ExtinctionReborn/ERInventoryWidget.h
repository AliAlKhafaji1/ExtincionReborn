
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERInventoryWidget.generated.h"

class UERInventoryComponent;
class UERCraftingWidget;
class UERBackpackWidget;
class UERHotbarWidget;
class UEREquipmentWidget;
class UERItemDetailsWidget;
class UERCharacterPreviewWidget;

class UVerticalBox;
class UHorizontalBox;
class UTextBlock;
class UBorder;
class UWidgetSwitcher;

UCLASS()
class EXTINCTIONREBORN_API UERInventoryWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void SetInventoryComponent(
        UERInventoryComponent* NewInventory);

    void RefreshInventory();
    void SlotAction(int32 BagIndex,bool Split,bool Store,bool Drop);

    void SelectSlot(int32 Index);

    bool MoveInventoryItem(
        int32 FromIndex,
        int32 ToIndex);

    void RefreshHotbar();

    void SelectHotbarSlot(int32 Index);

    bool AssignToHotbar(
        int32 InventoryIndex,
        int32 HotbarIndex);

    bool MoveHotbarShortcut(
        int32 FromIndex,
        int32 ToIndex);

    bool RemoveHotbarShortcut(
        int32 HotbarIndex);

protected:

    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    UPROPERTY() TObjectPtr<UTextBlock> AirLabel;
    int32 LastAir=-1;
    bool LastTank=false;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UERInventoryComponent>
        InventoryComponent;

    UPROPERTY()
    TObjectPtr<UERCraftingWidget>
        CraftingWidget;

    UPROPERTY()
    TObjectPtr<UERBackpackWidget>
        BackpackWidget;

    UPROPERTY()
    TObjectPtr<UERHotbarWidget>
        HotbarWidget;

    UPROPERTY()
    TObjectPtr<UEREquipmentWidget>
        EquipmentWidget;

    UPROPERTY()
    TObjectPtr<UERItemDetailsWidget>
        ItemDetailsWidget;

    UPROPERTY()
    TObjectPtr<UERCharacterPreviewWidget>
        CharacterPreviewWidget;

    UPROPERTY()
    TObjectPtr<UWidgetSwitcher>
        PageSwitcher;

    UPROPERTY()
    TObjectPtr<UTextBlock>
        InventoryTabText;

    UPROPERTY()
    TObjectPtr<UTextBlock>
        CraftingTabText;

    int32 SelectedSlotIndex = INDEX_NONE;

    void BuildInterface();

    void UpdateSelectedItem();

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);

    UHorizontalBox* CreateInventoryPage();

    UVerticalBox* CreateCharacterPanel();

    UFUNCTION()
    void ShowInventory();

    UFUNCTION()
    void ShowCrafting();
};

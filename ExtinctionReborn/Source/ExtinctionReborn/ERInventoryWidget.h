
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

class UButton;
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
    UPROPERTY() TObjectPtr<UTextBlock> Clock64;
    UPROPERTY() TObjectPtr<UTextBlock> Weather64;
    UPROPERTY() TObjectPtr<UTextBlock> Level64;
    UPROPERTY() TArray<TObjectPtr<class UProgressBar>> Bars64;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> Values64;
    UPROPERTY() TObjectPtr<UVerticalBox> Status64;
    UPROPERTY() TObjectPtr<class UScrollBox> Details64;
    UFUNCTION() void Back64();
    void Refresh64();
    UPROPERTY() TArray<TObjectPtr<UButton>> Tabs63;
    UPROPERTY() TObjectPtr<UHorizontalBox> Content63;
    UPROPERTY() TObjectPtr<class UEditableTextBox> Name63;
    UPROPERTY() TObjectPtr<UTextBlock> Footer63;
    UPROPERTY() TObjectPtr<UTextBlock> Live63;
    UPROPERTY() TObjectPtr<class UCanvasPanelSlot> Marker63;
    UPROPERTY() TObjectPtr<class UImage> Heading65;
    UPROPERTY() TObjectPtr<class UTexture2D> Compass65;
    void UpdateHeading65();
    UPROPERTY() TObjectPtr<class UTexture2D> Atlas63;
    void Open63(int32 Index);
    void Train63(int32 Index);
    void Update63();
    int32 Page63=0;
    float Timer63=0;
    UFUNCTION() void ShowCharacter();
    UFUNCTION() void ShowSkills();
    UFUNCTION() void ShowMap();
    UFUNCTION() void ShowTribe();
    UFUNCTION() void RunTraining();
    UFUNCTION() void FoodTraining();
    UFUNCTION() void WaterTraining();
    UFUNCTION() void SaveTribe();
    UFUNCTION() void MarkCamp();
    UFUNCTION() void LeaveTribe();
    UFUNCTION() void ResetTraining();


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

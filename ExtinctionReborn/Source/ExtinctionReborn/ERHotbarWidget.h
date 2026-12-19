
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERHotbarWidget.generated.h"

class UERInventoryWidget;
class UERInventoryComponent;
class UERInventorySlotWidget;
class UHorizontalBox;
class UTextBlock;
class UTexture2D;

UCLASS()
class EXTINCTIONREBORN_API UERHotbarWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void InitializeHotbar(
        UERInventoryWidget* NewOwner,
        UERInventoryComponent* NewInventory);

    void SetInventoryComponent(
        UERInventoryComponent* NewInventory);

    void RefreshHotbar();

    void SelectHotbarSlot(int32 Index);

    void UpdateSelection();

    int32 GetSelectedHotbarIndex() const;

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
    TObjectPtr<UHorizontalBox> HotbarContainer;

    UPROPERTY()
    TArray<TObjectPtr<UERInventorySlotWidget>> HotbarWidgets;

    UPROPERTY()
    TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

    static constexpr int32 HotbarSlotCount = 10;

    void BuildInterface();

    void LoadItemIcons();

    UTexture2D* GetItemIcon(FName ItemID) const;

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);
};

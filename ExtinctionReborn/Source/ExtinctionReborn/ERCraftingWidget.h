
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "ERCraftingWidget.generated.h"

class UERInventoryComponent;
class UERCraftingComponent;
class UTexture2D;
class UVerticalBox;
class UHorizontalBox;
class UTextBlock;
class UBorder;
class UButton;
class USizeBox;

DECLARE_MULTICAST_DELEGATE(FEROnItemCrafted);

UCLASS()
class UERRecipeChoice : public UButton
{
    GENERATED_BODY()
public:
    FName Recipe;
    TWeakObjectPtr<class UERCraftingWidget> Menu;
    UFUNCTION() void Choose();
};

UCLASS()
class EXTINCTIONREBORN_API UERCraftingWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void SetInventoryComponent(
        UERInventoryComponent* NewInventory);

    void RefreshCrafting();

    FEROnItemCrafted OnItemCrafted;

protected:

    virtual void NativeConstruct() override;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UERInventoryComponent>
        InventoryComponent;

    UPROPERTY()
    TObjectPtr<UERCraftingComponent>
        CraftingComponent;

    UPROPERTY()
    TObjectPtr<UVerticalBox> RecipeDetails;

    UPROPERTY()
    TObjectPtr<UTextBlock> RecipeTitle;

    UPROPERTY()
    TObjectPtr<UTextBlock> CraftingStatus;

    UPROPERTY()
    TObjectPtr<UButton> CraftButton;

    UPROPERTY()
    TMap<FName, TObjectPtr<UTexture2D>> ItemIcons;

    FName SelectedRecipeID =
        TEXT("WoodenPlank");

    void BuildInterface();

    void InitializeCrafting();

    void LoadItemIcons();

    friend class UERRecipeChoice;
    void SelectRecipe(FName RecipeID);
    void JobDone();
    UFUNCTION() void CancelQueue();
    UPROPERTY() TObjectPtr<UTextBlock> QueueText;
    float NextUpdate=0;
    virtual void NativeTick(const FGeometry& G,float Delta) override;

    UTexture2D* GetItemIcon(FName ItemID) const;

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);

    USizeBox* CreateIcon(
        FName ItemID,
        float IconSize);

    UButton* CreateRecipeButton(
        FName ItemID,
        const FString& ItemName);

    UFUNCTION()
    void SelectStoneAxe();

    UFUNCTION()
    void SelectStonePickaxe();

    UFUNCTION()
    void SelectRope();

    UFUNCTION()
    void SelectWoodenPlank();

    UFUNCTION()
    void SelectCampfire();

    UFUNCTION()
    void SelectPack();

    UFUNCTION()
    void SelectBoots();

    UFUNCTION()
    void CraftSelectedItem();
};

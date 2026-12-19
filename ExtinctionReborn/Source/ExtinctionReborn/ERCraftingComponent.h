
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ERCraftingComponent.generated.h"

class UERInventoryComponent;

USTRUCT(BlueprintType)
struct FERCraftingIngredient
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    FName ItemID = NAME_None;

    UPROPERTY(EditAnywhere)
    int32 Quantity = 1;
};

USTRUCT(BlueprintType)
struct FERCraftingRecipe
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    FName RecipeID = NAME_None;
    UPROPERTY() FName Station;
    UPROPERTY() float Seconds=1.5f;

    UPROPERTY(EditAnywhere)
    FName OutputItemID = NAME_None;

    UPROPERTY(EditAnywhere)
    FString OutputItemName;

    UPROPERTY(EditAnywhere)
    int32 OutputQuantity = 1;

    UPROPERTY(EditAnywhere)
    int32 MaxStack = 100;

    UPROPERTY(EditAnywhere)
    TArray<FERCraftingIngredient> Ingredients;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class EXTINCTIONREBORN_API UERCraftingComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:

    UERCraftingComponent();

    UPROPERTY(VisibleAnywhere, Category = "ER|Crafting")
    TArray<FERCraftingRecipe> Recipes;

    void InitializeRecipes();
    DECLARE_MULTICAST_DELEGATE(FJobFinished);
    FJobFinished OnFinished;
    TArray<FName> Jobs;
    float RemainingSeconds=0.f;
    bool Enqueue(FName Id,int32 Count,UERInventoryComponent* Bag);
    void Advance(float Seconds,UERInventoryComponent* Bag);
    void CancelJobs();
    FString Describe(FName Id,UERInventoryComponent* Bag) const;
    virtual void TickComponent(float Seconds,ELevelTick Type,FActorComponentTickFunction* Tick) override;

    const TArray<FERCraftingRecipe>& GetRecipes() const;

    bool CanCraft(
        FName RecipeID,
        UERInventoryComponent* Inventory,
        FString* Reason = nullptr
    ) const;

    bool CraftItem(
        FName RecipeID,
        UERInventoryComponent* Inventory
    );

protected:

    virtual void BeginPlay() override;

private:

    const FERCraftingRecipe* FindRecipe(
        FName RecipeID
    ) const;

    void AddRecipe(
        FName RecipeID,
        FName OutputItemID,
        const FString& OutputItemName,
        int32 OutputQuantity,
        int32 MaxStack,
        const TArray<FERCraftingIngredient>& Ingredients
    );
};

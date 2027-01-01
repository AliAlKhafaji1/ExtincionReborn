
#include "ERCraftingComponent.h"
#include "ERInventoryComponent.h"

UERCraftingComponent::UERCraftingComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled=false;

    InitializeRecipes();
}

void UERCraftingComponent::BeginPlay()
{
    Super::BeginPlay();

    if (Recipes.IsEmpty())
    {
        InitializeRecipes();
    }
}

void UERCraftingComponent::InitializeRecipes()
{
    Recipes.Reset();

    auto Ingredient = [](FName ID, int32 Amount)
        {
            FERCraftingIngredient Result;
            Result.ItemID = ID;
            Result.Quantity = Amount;
            return Result;
        };

    AddRecipe(
        TEXT("StoneAxe"),
        TEXT("StoneAxe"),
        TEXT("Stone Axe"),
        1,
        1,
        {
            Ingredient(TEXT("Wood"), 10),
            Ingredient(TEXT("Stone"), 5),
            Ingredient(TEXT("Fiber"), 5)
        }
    );

    AddRecipe(
        TEXT("StonePickaxe"),
        TEXT("StonePickaxe"),
        TEXT("Stone Pickaxe"),
        1,
        1,
        {
            Ingredient(TEXT("Wood"), 15),
            Ingredient(TEXT("Stone"), 10),
            Ingredient(TEXT("Fiber"), 5)
        }
    );

    AddRecipe(
        TEXT("Rope"),
        TEXT("Rope"),
        TEXT("Rope"),
        1,
        100,
        {
            Ingredient(TEXT("Fiber"), 10)
        }
    );

    AddRecipe(
        TEXT("WoodenPlank"),
        TEXT("WoodenPlank"),
        TEXT("Wooden Plank"),
        1,
        100,
        {
            Ingredient(TEXT("Wood"), 5)
        }
    );

    AddRecipe(
        TEXT("Campfire"),
        TEXT("Campfire"),
        TEXT("Campfire"),
        1,
        10,
        {
            Ingredient(TEXT("Wood"), 20),
            Ingredient(TEXT("Stone"), 15)
        }
    );

    AddRecipe(TEXT("WovenPack"), TEXT("WovenPack"), TEXT("Woven Pack"), 1, 1,
        {Ingredient(TEXT("Rope"),1), Ingredient(TEXT("Fiber"),10)});
    AddRecipe(TEXT("TrailBoots"), TEXT("TrailBoots"), TEXT("Trail Boots"), 1, 1,
        {Ingredient(TEXT("Rope"),1), Ingredient(TEXT("Fiber"),5)});
    AddRecipe(TEXT("Workbench"),TEXT("Workbench"),TEXT("Workbench"),1,1,{Ingredient(TEXT("WoodenPlank"),3), Ingredient(TEXT("Stone"),4)});
    AddRecipe(TEXT("Furnace"),TEXT("Furnace"),TEXT("Furnace"),1,1,{Ingredient(TEXT("Stone"),12), Ingredient(TEXT("Clay"),5)});
    AddRecipe(TEXT("CookStation"),TEXT("CookStation"),TEXT("Cooking Station"),1,1,{Ingredient(TEXT("Stone"),6), Ingredient(TEXT("Wood"),4)});
    AddRecipe(TEXT("RepairStation"),TEXT("RepairStation"),TEXT("Repair Station"),1,1,{Ingredient(TEXT("WoodenPlank"),2), Ingredient(TEXT("Metal"),2)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("StorageChest"),TEXT("StorageChest"),TEXT("Storage Chest"),1,1,{Ingredient(TEXT("WoodenPlank"),3), Ingredient(TEXT("Rope"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("Metal"),TEXT("Metal"),TEXT("Smelted Metal"),1,50,{Ingredient(TEXT("Iron"),2), Ingredient(TEXT("Coal"),1)});
    Recipes.Last().Station=TEXT("Furnace");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("CopperBar"),TEXT("CopperBar"),TEXT("Copper Bar"),1,50,{Ingredient(TEXT("Copper"),2), Ingredient(TEXT("Coal"),1)});
    Recipes.Last().Station=TEXT("Furnace");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("Glass"),TEXT("Glass"),TEXT("Glass"),1,50,{Ingredient(TEXT("Sand"),3), Ingredient(TEXT("Coal"),1)});
    Recipes.Last().Station=TEXT("Furnace");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("GoldBar"),TEXT("GoldBar"),TEXT("Gold Bar"),1,50,{Ingredient(TEXT("Gold"),2), Ingredient(TEXT("Coal"),1)});
    Recipes.Last().Station=TEXT("Furnace");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("SilverBar"),TEXT("SilverBar"),TEXT("Silver Bar"),1,50,{Ingredient(TEXT("Silver"),2), Ingredient(TEXT("Coal"),1)});
    Recipes.Last().Station=TEXT("Furnace");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("MetalAxe"),TEXT("MetalAxe"),TEXT("Metal Axe"),1,1,{Ingredient(TEXT("Metal"),3), Ingredient(TEXT("Wood"),4), Ingredient(TEXT("Rope"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe("DiamondCutKit","MetalPickaxe",TEXT("Metal Pickaxe (diamond edge)"),1,1,{Ingredient("Diamond",1),Ingredient("Metal",1),Ingredient("Wood",3)});
    Recipes.Last().Station="Workbench";
    AddRecipe("RefineCrystal","Crystal",TEXT("Refine Crystal"),2,50,{Ingredient("RareMineral",1),Ingredient("Coal",1)});
    Recipes.Last().Station="Furnace";
    AddRecipe(TEXT("MetalPickaxe"),TEXT("MetalPickaxe"),TEXT("Metal Pickaxe"),1,1,{Ingredient(TEXT("Metal"),4), Ingredient(TEXT("Wood"),4), Ingredient(TEXT("Rope"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("Shovel"),TEXT("Shovel"),TEXT("Shovel"),1,1,{Ingredient(TEXT("Stone"),3), Ingredient(TEXT("Wood"),3), Ingredient(TEXT("Fiber"),2)});
    AddRecipe(TEXT("BuildingHammer"),TEXT("BuildingHammer"),TEXT("Building Hammer"),1,1,{Ingredient(TEXT("Wood"),5), Ingredient(TEXT("Stone"),2)});
    AddRecipe(TEXT("FishingNet"),TEXT("FishingNet"),TEXT("Fishing Net"),1,1,{Ingredient(TEXT("Fiber"),12),Ingredient(TEXT("Rope"),2)});
    AddRecipe(TEXT("FishingMagnet"),TEXT("FishingMagnet"),TEXT("Fishing Magnet"),1,1,{Ingredient(TEXT("Metal"),2),Ingredient(TEXT("Rope"),2)});
    AddRecipe(TEXT("FishingRod"),TEXT("FishingRod"),TEXT("Fishing Rod"),1,1,{Ingredient(TEXT("Wood"),4), Ingredient(TEXT("Rope"),1), Ingredient(TEXT("Bone"),1)});
    AddRecipe(TEXT("Flashlight"),TEXT("Flashlight"),TEXT("Flashlight"),1,1,{Ingredient(TEXT("CopperBar"),2), Ingredient(TEXT("Glass"),1), Ingredient(TEXT("Crystal"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("Binoculars"),TEXT("Binoculars"),TEXT("Binoculars"),1,1,{Ingredient(TEXT("Metal"),2), Ingredient(TEXT("Glass"),2), Ingredient(TEXT("Leather"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("CookedFish"),TEXT("CookedFish"),TEXT("Cooked Fish"),1,50,{Ingredient(TEXT("Fish"),1), Ingredient(TEXT("Wood"),1)});
    Recipes.Last().Station=TEXT("CookStation");
    Recipes.Last().Seconds=3.f;
    AddRecipe("CookedMeat","CookedMeat",TEXT("Cooked Meat"),1,50,{Ingredient("RawMeat",1),Ingredient("Wood",1)});
    Recipes.Last().Station="Campfire";
    Recipes.Last().Seconds=4.f;
    AddRecipe(TEXT("RoastedBerries"),TEXT("RoastedBerries"),TEXT("Roasted Berries"),1,50,{Ingredient(TEXT("Berries"),4), Ingredient(TEXT("Wood"),1)});
    Recipes.Last().Station=TEXT("Campfire");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("WoolHat"),TEXT("WoolHat"),TEXT("Wool Hat"),1,1,{Ingredient(TEXT("Wool"),3), Ingredient(TEXT("Fiber"),2)});
    AddRecipe(TEXT("Shirt"),TEXT("Shirt"),TEXT("Shirt"),1,1,{Ingredient(TEXT("Fiber"),8)});
    AddRecipe(TEXT("Trousers"),TEXT("Trousers"),TEXT("Trousers"),1,1,{Ingredient(TEXT("Fiber"),8), Ingredient(TEXT("Leather"),2)});
    AddRecipe(TEXT("Gloves"),TEXT("Gloves"),TEXT("Gloves"),1,1,{Ingredient(TEXT("Leather"),2), Ingredient(TEXT("Fiber"),2)});
    AddRecipe(TEXT("WinterCoat"),TEXT("WinterCoat"),TEXT("Winter Coat"),1,1,{Ingredient(TEXT("Wool"),8), Ingredient(TEXT("Leather"),3)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("Raincoat"),TEXT("Raincoat"),TEXT("Raincoat"),1,1,{Ingredient(TEXT("Leather"),6), Ingredient(TEXT("Rope"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("DiveTank"),TEXT("DiveTank"),TEXT("Diving Air Tank"),1,1,{Ingredient(TEXT("Metal"),5), Ingredient(TEXT("Leather"),2)});
    Recipes.Last().Station=TEXT("Workbench");
    AddRecipe(TEXT("DiveMask"),TEXT("DiveMask"),TEXT("Diving Mask"),1,1,{Ingredient(TEXT("Glass"),2), Ingredient(TEXT("Leather"),2)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
    AddRecipe(TEXT("ExpeditionPack"),TEXT("ExpeditionPack"),TEXT("Expedition Pack"),1,1,{Ingredient(TEXT("Leather"),5), Ingredient(TEXT("Rope"),2), Ingredient(TEXT("Metal"),1)});
    Recipes.Last().Station=TEXT("Workbench");
    Recipes.Last().Seconds=3.f;
}

void UERCraftingComponent::AddRecipe(
    FName RecipeID,
    FName OutputItemID,
    const FString& OutputItemName,
    int32 OutputQuantity,
    int32 MaxStack,
    const TArray<FERCraftingIngredient>& Ingredients)
{
    FERCraftingRecipe Recipe;

    Recipe.RecipeID = RecipeID;
    Recipe.OutputItemID = OutputItemID;
    Recipe.OutputItemName = OutputItemName;
    Recipe.OutputQuantity = OutputQuantity;
    Recipe.MaxStack = MaxStack;
    Recipe.Ingredients = Ingredients;

    Recipes.Add(Recipe);
}

const TArray<FERCraftingRecipe>&
UERCraftingComponent::GetRecipes() const
{
    return Recipes;
}

const FERCraftingRecipe*
UERCraftingComponent::FindRecipe(FName RecipeID) const
{
    for (const FERCraftingRecipe& Recipe : Recipes)
    {
        if (Recipe.RecipeID == RecipeID)
        {
            return &Recipe;
        }
    }

    return nullptr;
}

bool UERCraftingComponent::CanCraft(
    FName RecipeID,
    UERInventoryComponent* Inventory, FString* Reason) const
{
    if (Reason) Reason->Reset();
    auto Block=[Reason](const FString& Message)
    {
        if (Reason) *Reason=Message;
        return false;
    };
    if (!IsValid(Inventory))
    {
        return false;
    }

    const FERCraftingRecipe* Recipe =
        FindRecipe(RecipeID);

    if (!Recipe)
    {
        return false;
    }

    TArray<FERInventoryItem> SimulatedSlots =
        Inventory->InventorySlots;

    if ((!Recipe->Station.IsNone() && !Inventory->StationAvailable(Recipe->Station)) || (RecipeID=="CookedMeat" && !Inventory->StationLocked("Campfire")))
        return Block(FString::Printf(TEXT("REQUIRES %s"),*Recipe->Station.ToString().ToUpper()));
    // Simulate ingredient consumption.
    for (const FERCraftingIngredient& Ingredient :
        Recipe->Ingredients)
    {
        int32 Remaining = Ingredient.Quantity;

        for (FERInventoryItem& Item : SimulatedSlots)
        {
            if (Item.IsEmpty() ||
                Item.ItemID != Ingredient.ItemID)
            {
                continue;
            }

            const int32 Removed =
                FMath::Min(Item.Quantity, Remaining);

            Item.Quantity -= Removed;
            Remaining -= Removed;

            if (Item.Quantity <= 0)
            {
                Item = FERInventoryItem();
            }

            if (Remaining <= 0)
            {
                break;
            }
        }

        if (Remaining > 0)
        {
            return Block(TEXT("NOT ENOUGH MATERIALS"));
        }
    }

    int64 Weight=Inventory->WeightGrams();
    for (const auto& In : Recipe->Ingredients) Weight-=int64(In.Quantity)*FERInventoryItem::Grams(In.ItemID);
    if (Weight+int64(Recipe->OutputQuantity)*FERInventoryItem::Grams(Recipe->OutputItemID)>Inventory->CapacityGrams())
        return Block(TEXT("CARRY WEIGHT LIMIT"));
    // Check available output capacity.
    int32 Capacity = 0;

    for (const FERInventoryItem& Item : SimulatedSlots)
    {
        if (Item.IsEmpty())
        {
            Capacity += Recipe->MaxStack;
        }
        else if (Item.ItemID == Recipe->OutputItemID)
        {
            Capacity += FMath::Max(
                0,
                Item.MaxStack - Item.Quantity
            );
        }
    }

    if (Capacity < Recipe->OutputQuantity) return Block(TEXT("FREE AN INVENTORY SLOT"));
    return true;
}

bool UERCraftingComponent::CraftItem(
    FName RecipeID,
    UERInventoryComponent* Inventory)
{
    if (!CanCraft(RecipeID, Inventory))
    {
        return false;
    }

    const FERCraftingRecipe* Recipe =
        FindRecipe(RecipeID);

    if (!Recipe)
    {
        return false;
    }

    const auto BarIds = Inventory->BarInstances;
    const TArray<FERInventoryItem> InventoryBackup =
        Inventory->InventorySlots;

    const TArray<FName> HotbarBackup =
        Inventory->HotbarSlots;

    const int32 ActiveSlotBackup =
        Inventory->ActiveHotbarIndex;

    auto RestoreInventory = [&]()
        {
            Inventory->InventorySlots = InventoryBackup;
            Inventory->HotbarSlots = HotbarBackup;
            Inventory->BarInstances=BarIds;
            Inventory->ActiveHotbarIndex = ActiveSlotBackup;
        };

    for (const FERCraftingIngredient& Ingredient :
        Recipe->Ingredients)
    {
        if (!Inventory->RemoveItem(
            Ingredient.ItemID,
            Ingredient.Quantity))
        {
            RestoreInventory();
            return false;
        }
    }

    const int32 Added = Inventory->AddItem(
        Recipe->OutputItemID,
        Recipe->OutputItemName,
        Recipe->OutputQuantity,
        Recipe->MaxStack
    );

    if (Added != Recipe->OutputQuantity)
    {
        RestoreInventory();
        return false;
    }

    if (RecipeID==TEXT("Workbench") || RecipeID==TEXT("WoodenPlank") || RecipeID==TEXT("StorageChest"))
        Inventory->WearTool(TEXT("BuildingHammer"),2);
    Inventory->RefreshHotbar();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Crafting: Crafted %d x %s"),
        Added,
        *Recipe->OutputItemName
    );

    return true;
}

void UERCraftingComponent::CancelJobs()
{
    Jobs.Reset();
    RemainingSeconds=0.f;
    SetComponentTickEnabled(false);
}

bool UERCraftingComponent::Enqueue(FName Id,int32 Count,UERInventoryComponent* Bag)
{
    if (Count<1 || Count>32-Jobs.Num() || !CanCraft(Id,Bag)) return false;
    const auto* Recipe=FindRecipe(Id);
    for (const auto& In:Recipe->Ingredients)
        if (Bag->GetItemCount(In.ItemID)<In.Quantity*Count) return false;
    if (Jobs.IsEmpty()) RemainingSeconds=Recipe->Seconds;
    for (int32 I=0;I<Count;++I) Jobs.Add(Id);
    if (IsRegistered()) SetComponentTickEnabled(true);
    return true;
}

void UERCraftingComponent::Advance(float Seconds,UERInventoryComponent* Bag)
{
    if (!IsValid(Bag) || Jobs.IsEmpty() || !FMath::IsFinite(Seconds) || Seconds<=0.f) return;
    // Keep progress only while the current job can actually be processed.
    // Leaving a placed station, losing fuel/materials or filling the bag pauses work.
    while (Seconds>0.f && !Jobs.IsEmpty())
    {
        const FName Id=Jobs[0];
        const auto* Recipe=FindRecipe(Id);
        if (!Recipe) { CancelJobs(); return; }
        if (!CanCraft(Id,Bag)) return;

        const auto Tool=Bag->GetHotbarItem(Bag->ActiveHotbarIndex);
        const bool Woodwork=Id==TEXT("Workbench") || Id==TEXT("WoodenPlank") || Id==TEXT("StorageChest");
        const float Speed=Woodwork && Tool.ItemID==TEXT("BuildingHammer") && Tool.Durability>0 ? 1.5f : 1.f;
        const float Needed=FMath::Max(0.f,RemainingSeconds)/Speed;
        if (Seconds<Needed)
        {
            RemainingSeconds=FMath::Max(0.f,RemainingSeconds-Seconds*Speed);
            return;
        }

        // CraftItem rechecks all constraints and rolls inventory changes back on failure.
        if (!CraftItem(Id,Bag)) return;
        Seconds-=Needed;
        Jobs.RemoveAt(0);
        if (!Jobs.IsEmpty())
        {
            const auto* Next=FindRecipe(Jobs[0]);
            if (!Next) { CancelJobs(); OnFinished.Broadcast(); return; }
            RemainingSeconds=Next->Seconds;
        }
        else CancelJobs();
        OnFinished.Broadcast();
    }
}

void UERCraftingComponent::TickComponent(float Seconds,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Seconds,Type,Tick);
    if (GetOwner()) Advance(Seconds,GetOwner()->FindComponentByClass<UERInventoryComponent>());
}

FString UERCraftingComponent::Describe(FName Id,UERInventoryComponent* Bag) const
{
    const auto* R=FindRecipe(Id);
    if (!R || !Bag) return FString();
    if (!Jobs.IsEmpty())
    {
        FString Reason;
        const bool Ready=CanCraft(Jobs[0],Bag,&Reason);
        return FString::Printf(TEXT("%d queued | %s | %s"),Jobs.Num(),*Jobs[0].ToString(),
            Ready?*FString::Printf(TEXT("%.1f s"),RemainingSeconds):
            *FString::Printf(TEXT("PAUSED: %s"),Reason.IsEmpty()?TEXT("UNAVAILABLE"):*Reason));
    }
    if (!R->Station.IsNone() && !Bag->StationAvailable(R->Station))
        return FString::Printf(TEXT("REQUIRES %s"),*R->Station.ToString());
    return FString::Printf(TEXT("%.1f s | %s"),R->Seconds,R->Station.IsNone()?TEXT("Handcraft"):*R->Station.ToString());
}

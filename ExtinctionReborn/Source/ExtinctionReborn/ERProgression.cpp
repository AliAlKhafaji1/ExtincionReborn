#include "ERProgression.h"
#include "ERCreatureDatabase.h"
#include "ERInventoryComponent.h"

bool FERCreatureNeeds::Offer(UERInventoryComponent& Bag, FName Profile, FName Item)
{
    FERCreatureData Data;
    if (!UERCreatureDatabase::FindCreature(Profile, Data) ||
        Data.Diet == EERCreatureDiet::Infected) return false;

    const bool bDrink = Item == TEXT("Water");
    if (!bDrink && (Item != TEXT("Berries") || Data.Diet == EERCreatureDiet::Carnivore))
        return false;

    float& Meter = bDrink ? Hydration : Nutrition;
    if (Meter > 80.f || !Bag.RemoveItem(Item, 1)) return false;
    Meter = FMath::Min(100.f, Meter + 25.f);
    Trust = FMath::Min(100, Trust + 10);
    return true;
}

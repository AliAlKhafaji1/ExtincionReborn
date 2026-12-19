#pragma once
#include "CoreMinimal.h"

struct FERProgression
{
    int32 Experience = 0;
    int32 Level() const { return 1 + Experience / 100; }
    void Award(int32 Amount)
    {
        Experience += FMath::Clamp(Amount, 0, 9900 - Experience);
    }
};

struct FERCreatureNeeds
{
    float Nutrition = 75.f;
    float Hydration = 75.f;
    int32 Trust = 0;

    void Advance(float Seconds)
    {
        if (Seconds <= 0.f) return;
        Nutrition = FMath::Max(0.f, Nutrition - Seconds * 0.04f);
        Hydration = FMath::Max(0.f, Hydration - Seconds * 0.06f);
    }

    bool Offer(class UERInventoryComponent& Bag, FName Profile, FName Item);
};

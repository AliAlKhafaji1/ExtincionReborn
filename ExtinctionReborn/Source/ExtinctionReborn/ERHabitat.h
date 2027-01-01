#pragma once
#include "CoreMinimal.h"
#include "ERWorldGenerator.h"

namespace ERHabitat
{
    struct FHome { ERWorldBiome Biome; FName Habitat; };
    const TMap<FName, FHome>& Homes();
    // Location is in UE centimetres. Habitat is supplied by the surveyed area.
    // Eligibility alone never authorizes a model or creates an actor.
    bool Matches(FName Species, ERWorldBiome Biome, FName Habitat, FVector Location, FVector PlayerStart);
}

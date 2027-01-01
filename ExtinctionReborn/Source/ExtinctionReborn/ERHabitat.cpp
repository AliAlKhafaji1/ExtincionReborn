#include "ERHabitat.h"
#include "ERCreatureDatabase.h"
#include "EROcean.h"
#include "HAL/IConsoleManager.h"

const TMap<FName, ERHabitat::FHome>& ERHabitat::Homes()
{
    static const TMap<FName,FHome> Registry = {
        {FName(TEXT("Wolf")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Bear")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("BlackBear")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Deer")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Moose")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Fox")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("WildBoar")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Owl")), FHome{ERWorldBiome::PineValley, FName(TEXT("Forest"))}},
        {FName(TEXT("Parasaurolophus")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Iguanodon")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("GiantDeer")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Aurochs")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Rabbit")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Hare")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Bison")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("Chicken")), FHome{ERWorldBiome::PineValley, FName(TEXT("Meadow"))}},
        {FName(TEXT("MountainGoat")), FHome{ERWorldBiome::PineValley, FName(TEXT("Highlands"))}},
        {FName(TEXT("Eagle")), FHome{ERWorldBiome::PineValley, FName(TEXT("Highlands"))}},
        {FName(TEXT("Hawk")), FHome{ERWorldBiome::PineValley, FName(TEXT("Highlands"))}},
        {FName(TEXT("Duck")), FHome{ERWorldBiome::PineValley, FName(TEXT("River"))}},
        {FName(TEXT("Goose")), FHome{ERWorldBiome::PineValley, FName(TEXT("River"))}},
        {FName(TEXT("Salmon")), FHome{ERWorldBiome::PineValley, FName(TEXT("River"))}},
        {FName(TEXT("Pike")), FHome{ERWorldBiome::PineValley, FName(TEXT("River"))}},
        {FName(TEXT("Carp")), FHome{ERWorldBiome::PineValley, FName(TEXT("River"))}},
        {FName(TEXT("WoollyMammoth")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Tundra"))}},
        {FName(TEXT("SaberToothCat")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Tundra"))}},
        {FName(TEXT("WoollyRhino")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Tundra"))}},
        {FName(TEXT("SteppeBison")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Tundra"))}},
        {FName(TEXT("DireWolf")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Tundra"))}},
        {FName(TEXT("PolarBear")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Ice"))}},
        {FName(TEXT("ZombieFrozen")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Ice"))}},
        {FName(TEXT("CaveBear")), FHome{ERWorldBiome::Frostlands, FName(TEXT("Cave"))}},
        {FName(TEXT("Carnotaurus")), FHome{ERWorldBiome::VolcanicZone, FName(TEXT("Foothills"))}},
        {FName(TEXT("Dilophosaurus")), FHome{ERWorldBiome::VolcanicZone, FName(TEXT("Foothills"))}},
        {FName(TEXT("Dimorphodon")), FHome{ERWorldBiome::VolcanicZone, FName(TEXT("Foothills"))}},
        {FName(TEXT("Raven")), FHome{ERWorldBiome::VolcanicZone, FName(TEXT("Foothills"))}},
        {FName(TEXT("ZombieMutant")), FHome{ERWorldBiome::VolcanicZone, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieWalker")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieRunner")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieHeavy")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieCrawler")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieStalker")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieScreamer")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieSurvivor")), FHome{ERWorldBiome::LostCity, FName(TEXT("Ruins"))}},
        {FName(TEXT("ZombieScientist")), FHome{ERWorldBiome::LostCity, FName(TEXT("Laboratory"))}},
        {FName(TEXT("ZombieAlphaMutant")), FHome{ERWorldBiome::LostCity, FName(TEXT("Laboratory"))}},
        {FName(TEXT("Velociraptor")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Allosaurus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Pachycephalosaurus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Utahraptor")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Oviraptor")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Quetzalcoatlus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Canyon"))}},
        {FName(TEXT("Triceratops")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Stegosaurus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Ankylosaurus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Diplodocus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Gallimimus")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Glyptodon")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Lion")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Hyena")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Elephant")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Rhino")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Zebra")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Giraffe")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("Ostrich")), FHome{ERWorldBiome::Badlands, FName(TEXT("Savanna"))}},
        {FName(TEXT("TRex")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Brachiosaurus")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Giganotosaurus")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Therizinosaurus")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Compsognathus")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Tapejara")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("GiantSloth")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Tiger")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Leopard")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Snake")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Monkey")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Parrot")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Forest"))}},
        {FName(TEXT("Spinosaurus")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Swamp"))}},
        {FName(TEXT("Crocodile")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Swamp"))}},
        {FName(TEXT("Alligator")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Swamp"))}},
        {FName(TEXT("Turtle")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Swamp"))}},
        {FName(TEXT("ZombieSwamp")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("Swamp"))}},
        {FName(TEXT("Piranha")), FHome{ERWorldBiome::PrimalJungle, FName(TEXT("River"))}},
        {FName(TEXT("Pteranodon")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Cliffs"))}},
        {FName(TEXT("Rhamphorhynchus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Cliffs"))}},
        {FName(TEXT("Gull")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Cliffs"))}},
        {FName(TEXT("Seal")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Shore"))}},
        {FName(TEXT("Crab")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Shore"))}},
        {FName(TEXT("Mosasaurus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Plesiosaurus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Ichthyosaurus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Megalodon")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Dunkleosteus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("GreatWhiteShark")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Dolphin")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Orca")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Whale")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Octopus")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Squid")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Lobster")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Tuna")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
        {FName(TEXT("Ray")), FHome{ERWorldBiome::SouthCoast, FName(TEXT("Saltwater"))}},
    };
    return Registry;
}

bool ERHabitat::Matches(FName Species, ERWorldBiome Biome, FName Habitat, FVector Location, FVector PlayerStart)
{
    const FHome* Home = Homes().Find(Species);
    if (!Home || Location.ContainsNaN() || PlayerStart.ContainsNaN() ||
        FVector::DistSquared2D(Location, PlayerStart) < FMath::Square(30000.0) ||
        FMath::Max(FMath::Abs(Location.X), FMath::Abs(Location.Y)) >= 790000.0) return false;
    if (Biome == ERWorldBiome::SouthCoast && (Habitat == TEXT("Saltwater") || Habitat == TEXT("Freshwater")))
    {
        const double X = Location.X * .01, Y = Location.Y * .01;
        if (X >= -4550 || FMath::Abs(Y - EROcean::FrontY(X)) < 30.) return false;
        if (Habitat == TEXT("Freshwater"))
            return EROcean::IsFreshwater(Location) && (Species == TEXT("Carp") || Species == TEXT("Pike") || Species == TEXT("Salmon"));
        return !EROcean::IsFreshwater(Location) && Home->Habitat == Habitat && Home->Biome == Biome;
    }
    return Home->Biome == Biome && Home->Habitat == Habitat;
}

#if !UE_BUILD_SHIPPING
static FAutoConsoleCommand GListHabitats(TEXT("er.Habitats"), TEXT("List planned species by biome, optionally filtered by species ID."),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        for (const auto& Pair : ERHabitat::Homes())
        {
            if (Args.Num() && Pair.Key != FName(*Args[0])) continue;
            UE_LOG(LogTemp, Display, TEXT("H4 %s | %s | %s"), *Pair.Key.ToString(),
                *StaticEnum<ERWorldBiome>()->GetNameStringByValue(static_cast<int64>(Pair.Value.Biome)), *Pair.Value.Habitat.ToString());
        }
    }));
#endif

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERHabitatTest,"ExtinctionReborn.H4.Habitats",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERHabitatTest::RunTest(const FString&)
{
    using namespace ERHabitat;
    TestEqual(TEXT("Species"), Homes().Num(), 102);
    TSet<FName> Found;
    TSet<ERWorldBiome> Biomes;
    for (const auto& Profile : UERCreatureDatabase::GetAllCreatures())
    {
        const FName Id = Profile.CreatureID;
        if (Id == TEXT("Bird")) continue;
        TestFalse(TEXT("Duplicate ID"),Found.Contains(Id));
        Found.Add(Id);
        const FHome* Home = Homes().Find(Id);
        if (!TestNotNull(*Id.ToString(),Home)) continue;
        Biomes.Add(Home->Biome);
        const FVector Site = Home->Habitat == TEXT("Saltwater") ? FVector(-610000,-300000,0) : FVector(120000,100000,0);
        TestTrue(*Id.ToString(),Matches(Id,Home->Biome,Home->Habitat,Site,FVector::ZeroVector));
        TestFalse(TEXT("PlayerStart"),Matches(Id,Home->Biome,Home->Habitat,Site,Site));
        TestFalse(TEXT("Sky islands reserved"),Matches(Id,Home->Biome,TEXT("SkyIsland"),Site,FVector::ZeroVector));
    }
    TestEqual(TEXT("Database IDs"),Found.Num(),102);
    TestEqual(TEXT("Biomes"),Biomes.Num(),7);
    TestFalse(TEXT("Generic bird"), Homes().Contains(TEXT("Bird")));
    const FVector Fresh(-610000,300000,0);
    TestTrue(TEXT("Carp fresh"),Matches(TEXT("Carp"),ERWorldBiome::SouthCoast,TEXT("Freshwater"),Fresh,FVector::ZeroVector));
    TestFalse(TEXT("Shark fresh"),Matches(TEXT("GreatWhiteShark"),ERWorldBiome::SouthCoast,TEXT("Saltwater"),Fresh,FVector::ZeroVector));
    return true;
}
#endif

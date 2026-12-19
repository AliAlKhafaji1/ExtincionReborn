
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ERCreature.h"
#include "ERCreatureDatabase.generated.h"

UENUM(BlueprintType)
enum class EERCreatureDiet : uint8
{
    Herbivore,
    Carnivore,
    Omnivore,
    Infected
};

UENUM()
enum class EERSpeciesGroup : uint8
{
    Legacy, Dinosaur, PrehistoricFlyer, PrehistoricAquatic, ExtinctMammal, Wildlife, Bird, Aquatic, Infected
};

USTRUCT(BlueprintType)
struct FERCreatureData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere)
    EERSpeciesGroup SpeciesGroup = EERSpeciesGroup::Legacy;

    UPROPERTY(EditAnywhere)
    FName CreatureID = NAME_None;

    UPROPERTY(EditAnywhere)
    FString CreatureName;

    UPROPERTY(EditAnywhere)
    EERCreatureType CreatureType =
        EERCreatureType::Animal;

    UPROPERTY(EditAnywhere)
    EERCreatureDiet Diet =
        EERCreatureDiet::Herbivore;

    UPROPERTY(EditAnywhere)
    float MaxHealth = 100.0f;

    UPROPERTY(EditAnywhere)
    float MaxStamina = 100.0f;

    UPROPERTY(EditAnywhere)
    float WalkSpeed = 180.0f;

    UPROPERTY(EditAnywhere)
    float RunSpeed = 450.0f;

    UPROPERTY(EditAnywhere)
    float Acceleration = 350.0f;

    UPROPERTY(EditAnywhere)
    float Deceleration = 400.0f;

    UPROPERTY(EditAnywhere)
    float TurnSpeed = 120.0f;

    UPROPERTY(EditAnywhere)
    bool bSocial = false;

    UPROPERTY(EditAnywhere)
    bool bNocturnal = false;
};

UCLASS()
class EXTINCTIONREBORN_API UERCreatureDatabase
    : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    static TArray<FERCreatureData> GetAllCreatures();

    static TArray<FERCreatureData> GetDinosaurs();

    static TArray<FERCreatureData> GetAnimals();

    static TArray<FERCreatureData> GetZombies();

    static bool FindCreature(
        FName CreatureID,
        FERCreatureData& OutData
    );

    static bool ApplyCreatureData(
        AERCreature* Creature,
        FName CreatureID
    );

private:

    static FERCreatureData CreateCreatureData(
        FName ID,
        const FString& Name,
        EERCreatureType Type,
        EERCreatureDiet Diet,
        float Health,
        float Stamina,
        float WalkSpeed,
        float RunSpeed,
        float Acceleration,
        float Deceleration,
        float TurnSpeed,
        bool bSocial,
        bool bNocturnal
    );
};

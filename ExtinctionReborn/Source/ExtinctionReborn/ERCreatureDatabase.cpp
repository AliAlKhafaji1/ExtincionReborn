
#include "ERCreatureDatabase.h"
#include "GameFramework/CharacterMovementComponent.h"

FERCreatureData UERCreatureDatabase::CreateCreatureData(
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
    bool bNocturnal)
{
    FERCreatureData Data;

    Data.CreatureID = ID;
    Data.CreatureName = Name;
    Data.CreatureType = Type;
    Data.Diet = Diet;

    Data.MaxHealth = Health;
    Data.MaxStamina = Stamina;

    Data.WalkSpeed = WalkSpeed;
    Data.RunSpeed = RunSpeed;

    Data.Acceleration = Acceleration;
    Data.Deceleration = Deceleration;
    Data.TurnSpeed = TurnSpeed;

    Data.bSocial = bSocial;
    Data.bNocturnal = bNocturnal;

    return Data;
}

TArray<FERCreatureData>
UERCreatureDatabase::GetDinosaurs()
{
    TArray<FERCreatureData> Creatures;

    // Tyrannosaurus Rex

    Creatures.Add(CreateCreatureData(
        TEXT("TRex"),
        TEXT("Tyrannosaurus Rex"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Carnivore,
        2500, 300,
        140, 695,
        180, 220, 45,
        false, false
    ));

    // Velociraptor

    Creatures.Add(CreateCreatureData(
        TEXT("Velociraptor"),
        TEXT("Velociraptor"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Carnivore,
        350, 180,
        165, 1110,
        650, 700, 180,
        true, false
    ));

    // Triceratops

    Creatures.Add(CreateCreatureData(
        TEXT("Triceratops"),
        TEXT("Triceratops"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Herbivore,
        1800, 250,
        110, 555,
        200, 250, 55,
        true, false
    ));

    // Stegosaurus

    Creatures.Add(CreateCreatureData(
        TEXT("Stegosaurus"),
        TEXT("Stegosaurus"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Herbivore,
        1600, 220,
        100, 350,
        150, 200, 40,
        true, false
    ));

    // Parasaurolophus

    Creatures.Add(CreateCreatureData(
        TEXT("Parasaurolophus"),
        TEXT("Parasaurolophus"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Herbivore,
        800, 200,
        150, 750,
        350, 400, 90,
        true, false
    ));

    // Brachiosaurus

    Creatures.Add(CreateCreatureData(
        TEXT("Brachiosaurus"),
        TEXT("Brachiosaurus"),
        EERCreatureType::Dinosaur,
        EERCreatureDiet::Herbivore,
        5000, 500,
        85, 250,
        80, 120, 25,
        true, false
    ));

    for (auto& Profile : Creatures)
        if (Profile.CreatureID != TEXT("Bird")) Profile.SpeciesGroup = EERSpeciesGroup::Dinosaur;

    // Dinosaur provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("Spinosaurus"), TEXT("Spinosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Allosaurus"), TEXT("Allosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Carnotaurus"), TEXT("Carnotaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Ankylosaurus"), TEXT("Ankylosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Diplodocus"), TEXT("Diplodocus"), EERCreatureType::Dinosaur, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Giganotosaurus"), TEXT("Giganotosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Therizinosaurus"), TEXT("Therizinosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Iguanodon"), TEXT("Iguanodon"), EERCreatureType::Dinosaur, EERCreatureDiet::Herbivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Pachycephalosaurus"), TEXT("Pachycephalosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Dilophosaurus"), TEXT("Dilophosaurus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Compsognathus"), TEXT("Compsognathus"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Gallimimus"), TEXT("Gallimimus"), EERCreatureType::Dinosaur, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Oviraptor"), TEXT("Oviraptor"), EERCreatureType::Dinosaur, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    Creatures.Add(CreateCreatureData(TEXT("Utahraptor"), TEXT("Utahraptor"), EERCreatureType::Dinosaur, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Dinosaur;
    return Creatures;
}

TArray<FERCreatureData>
UERCreatureDatabase::GetAnimals()
{
    TArray<FERCreatureData> Creatures;

    // Wolf

    Creatures.Add(CreateCreatureData(
        TEXT("Wolf"),
        TEXT("Wolf"),
        EERCreatureType::Animal,
        EERCreatureDiet::Carnivore,
        200, 150,
        140, 1250,
        650, 700, 180,
        true, false
    ));

    // Bear

    Creatures.Add(CreateCreatureData(
        TEXT("Bear"),
        TEXT("Bear"),
        EERCreatureType::Animal,
        EERCreatureDiet::Omnivore,
        650, 200,
        110, 1110,
        350, 400, 100,
        false, false
    ));

    // Deer

    Creatures.Add(CreateCreatureData(
        TEXT("Deer"),
        TEXT("Deer"),
        EERCreatureType::Animal,
        EERCreatureDiet::Herbivore,
        150, 180,
        140, 1530,
        700, 750, 180,
        true, false
    ));

    // Rabbit

    Creatures.Add(CreateCreatureData(
        TEXT("Rabbit"),
        TEXT("Rabbit"),
        EERCreatureType::Animal,
        EERCreatureDiet::Herbivore,
        30, 80,
        100, 800,
        850, 900, 240,
        true, false
    ));

    // Wild Boar

    Creatures.Add(CreateCreatureData(
        TEXT("WildBoar"),
        TEXT("Wild Boar"),
        EERCreatureType::Animal,
        EERCreatureDiet::Omnivore,
        250, 120,
        130, 850,
        450, 500, 140,
        true, false
    ));

    // Bird

    Creatures.Add(CreateCreatureData(
        TEXT("Bird"),
        TEXT("Bird"),
        EERCreatureType::Animal,
        EERCreatureDiet::Omnivore,
        20, 100,
        80, 250,
        300, 350, 220,
        true, false
    ));

    for (auto& Profile : Creatures)
        if (Profile.CreatureID != TEXT("Bird")) Profile.SpeciesGroup = EERSpeciesGroup::Wildlife;

    // PrehistoricFlyer provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("Pteranodon"), TEXT("Pteranodon"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricFlyer;
    Creatures.Add(CreateCreatureData(TEXT("Quetzalcoatlus"), TEXT("Quetzalcoatlus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricFlyer;
    Creatures.Add(CreateCreatureData(TEXT("Dimorphodon"), TEXT("Dimorphodon"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricFlyer;
    Creatures.Add(CreateCreatureData(TEXT("Tapejara"), TEXT("Tapejara"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricFlyer;
    Creatures.Add(CreateCreatureData(TEXT("Rhamphorhynchus"), TEXT("Rhamphorhynchus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricFlyer;

    // PrehistoricAquatic provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("Mosasaurus"), TEXT("Mosasaurus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricAquatic;
    Creatures.Add(CreateCreatureData(TEXT("Plesiosaurus"), TEXT("Plesiosaurus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricAquatic;
    Creatures.Add(CreateCreatureData(TEXT("Ichthyosaurus"), TEXT("Ichthyosaurus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricAquatic;
    Creatures.Add(CreateCreatureData(TEXT("Megalodon"), TEXT("Megalodon"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricAquatic;
    Creatures.Add(CreateCreatureData(TEXT("Dunkleosteus"), TEXT("Dunkleosteus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::PrehistoricAquatic;

    // ExtinctMammal provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("WoollyMammoth"), TEXT("Woolly Mammoth"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("SaberToothCat"), TEXT("Saber Tooth Cat"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("WoollyRhino"), TEXT("Woolly Rhino"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("GiantDeer"), TEXT("Giant Deer"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("GiantSloth"), TEXT("Giant Sloth"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("Aurochs"), TEXT("Aurochs"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("CaveBear"), TEXT("Cave Bear"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("SteppeBison"), TEXT("Steppe Bison"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("DireWolf"), TEXT("Dire Wolf"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;
    Creatures.Add(CreateCreatureData(TEXT("Glyptodon"), TEXT("Glyptodon"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::ExtinctMammal;

    // Wildlife provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("PolarBear"), TEXT("Polar Bear"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("BlackBear"), TEXT("Black Bear"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Moose"), TEXT("Moose"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Hare"), TEXT("Hare"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Fox"), TEXT("Fox"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Bison"), TEXT("Bison"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("MountainGoat"), TEXT("Mountain Goat"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Lion"), TEXT("Lion"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Tiger"), TEXT("Tiger"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Leopard"), TEXT("Leopard"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Hyena"), TEXT("Hyena"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Elephant"), TEXT("Elephant"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Rhino"), TEXT("Rhino"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Zebra"), TEXT("Zebra"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Giraffe"), TEXT("Giraffe"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Crocodile"), TEXT("Crocodile"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Alligator"), TEXT("Alligator"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Turtle"), TEXT("Turtle"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Snake"), TEXT("Snake"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;
    Creatures.Add(CreateCreatureData(TEXT("Monkey"), TEXT("Monkey"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Wildlife;

    // Bird provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("Eagle"), TEXT("Eagle"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Raven"), TEXT("Raven"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Owl"), TEXT("Owl"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, false, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Hawk"), TEXT("Hawk"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Gull"), TEXT("Gull"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Duck"), TEXT("Duck"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Goose"), TEXT("Goose"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        40, 90, 100, 520, 600, 650, 200, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Parrot"), TEXT("Parrot"), EERCreatureType::Animal, EERCreatureDiet::Herbivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Ostrich"), TEXT("Ostrich"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;
    Creatures.Add(CreateCreatureData(TEXT("Chicken"), TEXT("Chicken"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Bird;

    // Aquatic provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("GreatWhiteShark"), TEXT("Great White Shark"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Dolphin"), TEXT("Dolphin"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Orca"), TEXT("Orca"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Whale"), TEXT("Whale"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Seal"), TEXT("Seal"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Octopus"), TEXT("Octopus"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Squid"), TEXT("Squid"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Crab"), TEXT("Crab"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Lobster"), TEXT("Lobster"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Salmon"), TEXT("Salmon"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Tuna"), TEXT("Tuna"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Pike"), TEXT("Pike"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Carp"), TEXT("Carp"), EERCreatureType::Animal, EERCreatureDiet::Omnivore,
        40, 90, 100, 520, 600, 650, 200, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Piranha"), TEXT("Piranha"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        40, 90, 100, 520, 600, 650, 200, true, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    Creatures.Add(CreateCreatureData(TEXT("Ray"), TEXT("Ray"), EERCreatureType::Animal, EERCreatureDiet::Carnivore,
        180, 130, 155, 580, 400, 450, 130, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Aquatic;
    return Creatures;
}

TArray<FERCreatureData>
UERCreatureDatabase::GetZombies()
{
    TArray<FERCreatureData> Creatures;

    // Walker

    Creatures.Add(CreateCreatureData(
        TEXT("ZombieWalker"),
        TEXT("Walker"),
        EERCreatureType::Zombie,
        EERCreatureDiet::Infected,
        100, 100,
        85, 165,
        120, 150, 65,
        true, false
    ));

    // Runner

    Creatures.Add(CreateCreatureData(
        TEXT("ZombieRunner"),
        TEXT("Runner"),
        EERCreatureType::Zombie,
        EERCreatureDiet::Infected,
        120, 150,
        140, 555,
        400, 450, 140,
        true, false
    ));

    // Heavy

    Creatures.Add(CreateCreatureData(
        TEXT("ZombieHeavy"),
        TEXT("Heavy"),
        EERCreatureType::Zombie,
        EERCreatureDiet::Infected,
        400, 150,
        65, 200,
        100, 140, 45,
        false, false
    ));

    // Mutant

    Creatures.Add(CreateCreatureData(
        TEXT("ZombieMutant"),
        TEXT("Mutant"),
        EERCreatureType::Zombie,
        EERCreatureDiet::Infected,
        800, 250,
        150, 650,
        350, 400, 110,
        false, true
    ));

    for (auto& Profile : Creatures)
        if (Profile.CreatureID != TEXT("Bird")) Profile.SpeciesGroup = EERSpeciesGroup::Infected;

    // Infected provisional gameplay presets.
    Creatures.Add(CreateCreatureData(TEXT("ZombieCrawler"), TEXT("Crawler"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieStalker"), TEXT("Stalker"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, true));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieScreamer"), TEXT("Screamer"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieFrozen"), TEXT("Frozen Zombie"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieSwamp"), TEXT("Swamp Zombie"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieScientist"), TEXT("Infected Scientist"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieSurvivor"), TEXT("Infected Survivor"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        150, 100, 85, 320, 220, 270, 95, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    Creatures.Add(CreateCreatureData(TEXT("ZombieAlphaMutant"), TEXT("Alpha Mutant"), EERCreatureType::Zombie, EERCreatureDiet::Infected,
        850, 200, 125, 480, 210, 250, 65, false, false));
    Creatures.Last().SpeciesGroup = EERSpeciesGroup::Infected;
    return Creatures;
}

TArray<FERCreatureData>
UERCreatureDatabase::GetAllCreatures()
{
    TArray<FERCreatureData> Creatures;

    Creatures.Append(GetDinosaurs());
    Creatures.Append(GetAnimals());
    Creatures.Append(GetZombies());

    return Creatures;
}

bool UERCreatureDatabase::FindCreature(
    FName CreatureID,
    FERCreatureData& OutData)
{
    static const TArray<FERCreatureData> Creatures =
        GetAllCreatures();

    for (const FERCreatureData& Data : Creatures)
    {
        if (Data.CreatureID == CreatureID)
        {
            OutData = Data;
            return true;
        }
    }

    return false;
}

bool UERCreatureDatabase::ApplyCreatureData(
    AERCreature* Creature,
    FName CreatureID)
{
    if (!IsValid(Creature))
    {
        return false;
    }

    FERCreatureData Data;

    if (!FindCreature(CreatureID, Data))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("ER Creature not found: %s"),
            *CreatureID.ToString()
        );

        return false;
    }

    Creature->CreatureName = Data.CreatureName;
    Creature->CreatureType = Data.CreatureType;

    Creature->MaxHealth = Data.MaxHealth;
    Creature->Health = Data.MaxHealth;

    Creature->MaxStamina = Data.MaxStamina;
    Creature->Stamina = Data.MaxStamina;

    Creature->WalkSpeed = Data.WalkSpeed;
    Creature->RunSpeed = Data.RunSpeed;

    Creature->MovementAcceleration =
        Data.Acceleration;

    Creature->MovementDeceleration =
        Data.Deceleration;

    Creature->TurnSpeed = Data.TurnSpeed;

    UCharacterMovementComponent* Movement =
        Creature->GetCharacterMovement();

    if (Movement)
    {
        Movement->MaxWalkSpeed = Data.WalkSpeed;

        Movement->MaxAcceleration =
            Data.Acceleration;

        Movement->BrakingDecelerationWalking =
            Data.Deceleration;

        Movement->RotationRate =
            FRotator(0.0f, Data.TurnSpeed, 0.0f);
    }

    Creature->WakeUp();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Creature data applied: %s"),
        *Data.CreatureName
    );

    return true;
}

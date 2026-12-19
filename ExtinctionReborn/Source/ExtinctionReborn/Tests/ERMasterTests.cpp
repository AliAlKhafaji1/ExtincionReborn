#include "../ERCreatureDatabase.h"
#include "../ERInventoryComponent.h"
#include "Misc/AutomationTest.h"
#include "../ERPlayerSave.h"
#include "Kismet/GameplayStatics.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERMasterTest, "ExtinctionReborn.World.ProfilesAndCare",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERMasterTest::RunTest(const FString& Parameters)
{
    TSet<FName> Unique;
    int32 Counts[9] = {};
    for (const auto& Data : UERCreatureDatabase::GetAllCreatures())
    {
        Unique.Add(Data.CreatureID);
        ++Counts[int32(Data.SpeciesGroup)];
        TestTrue(*Data.CreatureName, Data.MaxHealth > 0 && Data.RunSpeed >= Data.WalkSpeed);
    }
    TestEqual(TEXT("Unique profiles"), Unique.Num(), 103);
    const int32 Expected[] = {1,20,5,5,10,25,10,15,12};
    for (int32 Index = 0; Index < 9; ++Index) TestEqual(TEXT("Group size"), Counts[Index], Expected[Index]);
    for (FName Id : TArray<FName>{TEXT("TRex"),
        TEXT("Velociraptor"),
        TEXT("Triceratops"),
        TEXT("Stegosaurus"),
        TEXT("Parasaurolophus"),
        TEXT("Brachiosaurus"),
        TEXT("Spinosaurus"),
        TEXT("Allosaurus"),
        TEXT("Carnotaurus"),
        TEXT("Ankylosaurus"),
        TEXT("Diplodocus"),
        TEXT("Giganotosaurus"),
        TEXT("Therizinosaurus"),
        TEXT("Iguanodon"),
        TEXT("Pachycephalosaurus"),
        TEXT("Dilophosaurus"),
        TEXT("Compsognathus"),
        TEXT("Gallimimus"),
        TEXT("Oviraptor"),
        TEXT("Utahraptor"),
        TEXT("Pteranodon"),
        TEXT("Quetzalcoatlus"),
        TEXT("Dimorphodon"),
        TEXT("Tapejara"),
        TEXT("Rhamphorhynchus"),
        TEXT("Mosasaurus"),
        TEXT("Plesiosaurus"),
        TEXT("Ichthyosaurus"),
        TEXT("Megalodon"),
        TEXT("Dunkleosteus"),
        TEXT("WoollyMammoth"),
        TEXT("SaberToothCat"),
        TEXT("WoollyRhino"),
        TEXT("GiantDeer"),
        TEXT("GiantSloth"),
        TEXT("Aurochs"),
        TEXT("CaveBear"),
        TEXT("SteppeBison"),
        TEXT("DireWolf"),
        TEXT("Glyptodon"),
        TEXT("Wolf"),
        TEXT("Bear"),
        TEXT("PolarBear"),
        TEXT("BlackBear"),
        TEXT("Deer"),
        TEXT("Moose"),
        TEXT("Rabbit"),
        TEXT("Hare"),
        TEXT("WildBoar"),
        TEXT("Fox"),
        TEXT("Bison"),
        TEXT("MountainGoat"),
        TEXT("Lion"),
        TEXT("Tiger"),
        TEXT("Leopard"),
        TEXT("Hyena"),
        TEXT("Elephant"),
        TEXT("Rhino"),
        TEXT("Zebra"),
        TEXT("Giraffe"),
        TEXT("Crocodile"),
        TEXT("Alligator"),
        TEXT("Turtle"),
        TEXT("Snake"),
        TEXT("Monkey"),
        TEXT("Eagle"),
        TEXT("Raven"),
        TEXT("Owl"),
        TEXT("Hawk"),
        TEXT("Gull"),
        TEXT("Duck"),
        TEXT("Goose"),
        TEXT("Parrot"),
        TEXT("Ostrich"),
        TEXT("Chicken"),
        TEXT("GreatWhiteShark"),
        TEXT("Dolphin"),
        TEXT("Orca"),
        TEXT("Whale"),
        TEXT("Seal"),
        TEXT("Octopus"),
        TEXT("Squid"),
        TEXT("Crab"),
        TEXT("Lobster"),
        TEXT("Salmon"),
        TEXT("Tuna"),
        TEXT("Pike"),
        TEXT("Carp"),
        TEXT("Piranha"),
        TEXT("Ray"),
        TEXT("ZombieWalker"),
        TEXT("ZombieRunner"),
        TEXT("ZombieHeavy"),
        TEXT("ZombieMutant"),
        TEXT("ZombieCrawler"),
        TEXT("ZombieStalker"),
        TEXT("ZombieScreamer"),
        TEXT("ZombieFrozen"),
        TEXT("ZombieSwamp"),
        TEXT("ZombieScientist"),
        TEXT("ZombieSurvivor"),
        TEXT("ZombieAlphaMutant"),
        TEXT("Bird")})
        TestTrue(*Id.ToString(), Unique.Contains(Id));

    auto* Bag = NewObject<UERInventoryComponent>();
    Bag->InventorySlots.SetNum(4);
    Bag->AddItem(TEXT("Water"), TEXT("Water"), 1, 10);
    Bag->AddItem(TEXT("Berries"), TEXT("Berries"), 2, 50);
    FERCreatureNeeds Needs;
    TestFalse(TEXT("Infected"), Needs.Offer(*Bag, TEXT("ZombieStalker"), TEXT("Water")));
    TestFalse(TEXT("Carnivore"), Needs.Offer(*Bag, TEXT("Wolf"), TEXT("Berries")));
    TestTrue(TEXT("Drink"), Needs.Offer(*Bag, TEXT("Wolf"), TEXT("Water")));
    TestTrue(TEXT("Feed"), Needs.Offer(*Bag, TEXT("Triceratops"), TEXT("Berries")));
    TestFalse(TEXT("Full"), Needs.Offer(*Bag, TEXT("Deer"), TEXT("Berries")));
    TestEqual(TEXT("No waste"), Bag->GetItemCount(TEXT("Berries")), 1);
    Needs.Advance(3000.f);
    TestEqual(TEXT("Lower bound"), Needs.Hydration, 0.f);
    TestFalse(TEXT("Empty"), Needs.Offer(*Bag, TEXT("Deer"), TEXT("Water")));
    TestEqual(TEXT("Trust"), Needs.Trust, 20);
    FERProgression Player;
    Player.Award(99);
    Player.Award(-1);
    TestEqual(TEXT("Initial"), Player.Level(), 1);
    Player.Award(1);
    TestEqual(TEXT("Level"), Player.Level(), 2);
    Player.Award(MAX_int32);
    TestEqual(TEXT("Cap"), Player.Level(), 100);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERSaveTest, "ExtinctionReborn.Player.Save",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERSaveTest::RunTest(const FString& Parameters)
{
    auto* Save = NewObject<UERPlayerSave>();
    Save->Map = TEXT("ER_MainWorld");
    Save->Slots.SetNum(30);
    Save->Bar.Init(NAME_None, 10);
    Save->Slots[0].ItemID = TEXT("StoneAxe");
    Save->Slots[0].Quantity = Save->Slots[0].MaxStack = 1;
    Save->Slots[0].Durability = 45;
    Save->Bar[2] = TEXT("StoneAxe");
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(Save, Bytes)) return false;
    auto* Copy = Cast<UERPlayerSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Copy || !Copy->ValidFor(Save->Map, 30)) return false;
    TestEqual(TEXT("Tool wear"), Copy->Slots[0].Durability, 45);
    TestEqual(TEXT("Shortcut"), Copy->Bar[2], Save->Bar[2]);
    TestFalse(TEXT("Wrong map"), Copy->ValidFor(TEXT("Other"), 30));
    Copy->Version = 2;
    TestFalse(TEXT("Unknown version"), Copy->ValidFor(Save->Map, 30));
    Copy->Version = 1;
    Copy->Slots[0].Quantity = 2;
    TestFalse(TEXT("Invalid stack"), Copy->ValidFor(Save->Map, 30));
    return true;
}
#endif

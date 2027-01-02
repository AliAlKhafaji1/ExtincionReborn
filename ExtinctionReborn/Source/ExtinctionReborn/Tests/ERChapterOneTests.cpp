#include "../ERInventoryComponent.h"
#include "../ERSurvivalComponent.h"
#include "../ERCraftingComponent.h"
#include "../ERPlayerSave.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERChapterOneTest,"ExtinctionReborn.Inventory.ChapterOne",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERChapterOneTest::RunTest(const FString& Parameters)
{
    auto* Air=NewObject<UERSurvivalComponent>();
    Air->ApplyWeather(-8.f,1.5f);
    TestEqual(TEXT("rain clamp"),Air->RainIntensity,1.f);
    Air->UpdateAir(40.f,true,true);
    TestEqual(TEXT("tank"),Air->AirSeconds,35.f);
    TestTrue(TEXT("tank active"),Air->bUsingTank && Air->bUnderwater);
    Air->UpdateAir(36.f,true,false);
    TestEqual(TEXT("exhaustion"),Air->Health,95.f);
    Air->UpdateAir(5.f,false,false);
    TestEqual(TEXT("surface"),Air->AirSeconds,45.f);
    TestFalse(TEXT("tank off on land"),Air->bUsingTank || Air->bUnderwater);
    auto* B=NewObject<UERInventoryComponent>();
    B->InventorySlots.SetNum(30); B->HotbarSlots.Init(NAME_None,10);
    B->AddItem(TEXT("MetalAxe"),TEXT("Metal Axe"),2);
    TestTrue(TEXT("first copy"),B->AssignInventorySlotToHotbar(0,0));
    TestTrue(TEXT("second copy"),B->AssignInventorySlotToHotbar(1,1));
    B->SelectHotbarSlot(1);
    TestEqual(TEXT("metal yield"),B->Harvest(TEXT("Wood"),TEXT("Wood"),3,10,100),9);
    TestTrue(TEXT("split"),B->SplitStack(2,4));
    TestFalse(TEXT("invalid split"),B->SplitStack(2,5));
    B->SortItems(2);
    TestEqual(TEXT("untouched"),B->GetHotbarItem(0).Durability,100);
    TestEqual(TEXT("selected"),B->GetHotbarItem(1).Durability,98);
    TestEqual(TEXT("search"),B->FindItems(TEXT("axe"),TEXT("Tools")).Num(),2);
    B->AddItem(TEXT("ExpeditionPack"),TEXT("Pack"),1);
    TestTrue(TEXT("wear"),B->ToggleGear(TEXT("ExpeditionPack")));
    TestEqual(TEXT("big pack"),B->InventorySlots.Num(),50);
    B->AddItem(TEXT("WinterCoat"),TEXT("Coat"),1);
    B->ToggleGear(TEXT("WinterCoat"));
    TestTrue(TEXT("cold protection"),B->ColdProtection()>0);
    B->AddItem(TEXT("Stone"),TEXT("Stone"),1000);
    TestTrue(TEXT("weight"),B->WeightGrams()<=90000 && B->WeightGrams()>89000);
    TestFalse(TEXT("pack stays"),B->ToggleGear(TEXT("ExpeditionPack")));
    auto* S=NewObject<UERPlayerSave>();
    S->Map=TEXT("H1"); S->Slots=B->InventorySlots; S->Bar=B->HotbarSlots;
    S->ToolLinks=B->BarInstances; S->bPack=true; S->bLargePack=true; S->Clothing=B->Clothing;
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(S,Bytes)) return false;
    auto* Copy=Cast<UERPlayerSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    if (!Copy || !Copy->ValidFor(TEXT("H1"),30)) return false;
    TestTrue(TEXT("links"),Copy->ToolLinks==B->BarInstances);
    TestEqual(TEXT("outfit"),Copy->Clothing.FindRef(TEXT("Outer")),FName(TEXT("WinterCoat")));
    Copy->ToolLinks[1]=FGuid::NewGuid();
    TestFalse(TEXT("bad link"),Copy->ValidFor(TEXT("H1"),30));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERQueueTest,"ExtinctionReborn.Inventory.Processing",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERQueueTest::RunTest(const FString& Parameters)
{
    UWorld* TestWorld=UWorld::CreateWorld(EWorldType::Game,false);
    if(!TestWorld)return false;
    ON_SCOPE_EXIT {TestWorld->DestroyWorld(false);};
    auto* Owner=TestWorld->SpawnActor<AActor>();
    auto* Campfire=TestWorld->SpawnActor<AActor>();
    if(!Owner||!Campfire)return false;
    auto* B=NewObject<UERInventoryComponent>(Owner);
    B->InventorySlots.SetNum(30); B->HotbarSlots.Init(NAME_None,10);
    auto* C=NewObject<UERCraftingComponent>();
    auto Give=[&](FName Id,int32 N){B->AddItem(Id,Id.ToString(),N);};
    {
        auto* Bag=NewObject<UERInventoryComponent>();
        Bag->InventorySlots.SetNum(3);
        Bag->HotbarSlots.Init(NAME_None,10);
        Bag->AddItem(TEXT("WoodenPlank"),TEXT("Plank"),4,50);
        Bag->AddItem(TEXT("Rope"),TEXT("Rope"),2,50);
        FString Reason;
        const FName Chest(TEXT("StorageChest"));
        TestFalse(TEXT("missing bench"),C->CanCraft(Chest,Bag,&Reason));
        TestEqual(TEXT("bench message"),Reason,FString(TEXT("REQUIRES WORKBENCH")));
        Bag->AddItem(TEXT("Workbench"),TEXT("Workbench"),1,1);
        TestFalse(TEXT("full after ingredients"),C->CanCraft(Chest,Bag,&Reason));
        TestEqual(TEXT("space message"),Reason,FString(TEXT("FREE AN INVENTORY SLOT")));
        Bag->RemoveItem(TEXT("Rope"),1);
        TestTrue(TEXT("last rope frees slot"),C->CraftItem(Chest,Bag));
        TestEqual(TEXT("one chest"),Bag->GetItemCount(Chest),1);
    }
    Give(TEXT("Iron"),6);Give(TEXT("Coal"),3);
    TestFalse(TEXT("locked"),C->Enqueue(TEXT("Metal"),2,B));
    Give(TEXT("Furnace"),1);
    TestTrue(TEXT("batch"),C->Enqueue(TEXT("Metal"),2,B));
    C->Advance(2,B);
    TestEqual(TEXT("time"),B->GetItemCount(TEXT("Iron")),6);
    C->Advance(1,B);
    TestEqual(TEXT("one"),B->GetItemCount(TEXT("Metal")),1);
    B->RemoveItem(TEXT("Coal"),2);
    C->Advance(4,B);
    TestEqual(TEXT("no partial loss"),B->GetItemCount(TEXT("Iron")),4);
    TestEqual(TEXT("fuel pause keeps whole duration"),C->RemainingSeconds,3.f);
    TestTrue(TEXT("fuel pause reason"),C->Describe(TEXT("Metal"),B).Contains(TEXT("PAUSED: NOT ENOUGH MATERIALS")));
    Give(TEXT("Coal"),2);
    C->Advance(1,B);
    TestEqual(TEXT("not instant after fuel restored"),B->GetItemCount(TEXT("Metal")),1);
    TestEqual(TEXT("remaining after one second"),C->RemainingSeconds,2.f);
    B->RemoveItem(TEXT("Furnace"),1);
    C->Advance(10,B);
    TestEqual(TEXT("station pause"),C->RemainingSeconds,2.f);
    TestTrue(TEXT("station pause reason"),C->Describe(TEXT("Metal"),B).Contains(TEXT("PAUSED: REQUIRES FURNACE")));
    Give(TEXT("Furnace"),1);
    C->Advance(2,B);
    TestEqual(TEXT("two"),B->GetItemCount(TEXT("Metal")),2);
    TestEqual(TEXT("exact remaining fuel"),B->GetItemCount(TEXT("Coal")),1);
    TestTrue(TEXT("queue empty"),C->Jobs.IsEmpty());
    C->Enqueue(TEXT("Metal"),1,B); C->CancelJobs(); C->Advance(8,B);
    TestEqual(TEXT("cancel"),B->GetItemCount(TEXT("Iron")),2);
    Give(TEXT("StorageChest"),1);
    TestTrue(TEXT("store"),B->StoreStack(0));
    TestTrue(TEXT("withdraw"),B->WithdrawLast());
    TestEqual(TEXT("returned"),B->GetItemCount(TEXT("Iron")),2);
    for (const auto& R:C->Recipes)
    {
        B->ClearInventory();
        if (!R.Station.IsNone()) Give(R.Station,1);
        for (const auto& In:R.Ingredients) Give(In.ItemID,In.Quantity);
        if(R.RecipeID=="CookedMeat")
        {
            TestFalse(TEXT("Packed campfire cannot cook meat"),C->CanCraft(R.RecipeID,B));
            B->Deployed.Add("Campfire",Campfire);
        }
        TestTrue(*R.OutputItemName,C->CraftItem(R.RecipeID,B));
        B->Deployed.Remove("Campfire");
        TestEqual(TEXT("recipe output"),B->GetItemCount(R.OutputItemID),R.OutputQuantity);
    }
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERFieldTest,"ExtinctionReborn.Inventory.Field",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERFieldTest::RunTest(const FString& Parameters)
{
    auto* B=NewObject<UERInventoryComponent>();
    B->InventorySlots.SetNum(30); B->HotbarSlots.Init(NAME_None,10);
    auto* C=NewObject<UERCraftingComponent>();
    auto Tool=[&](FName Id)
    {
        B->AddItem(Id,Id.ToString(),1);
        B->AssignHotbarItem(0,Id);
        B->SelectHotbarSlot(0);
    };
    Tool(TEXT("MetalPickaxe"));
    for (FName Id:TArray<FName>{TEXT("Iron"),TEXT("Copper"),TEXT("Gold"),TEXT("Silver"),TEXT("RareMineral"),TEXT("Coal"),TEXT("Crystal")})
        TestEqual(*Id.ToString(),B->Harvest(Id,Id.ToString(),2,10,100),6);
    Tool(TEXT("Shovel"));
    for (FName Id:TArray<FName>{TEXT("Sand"),TEXT("Clay")}) TestEqual(*Id.ToString(),B->Harvest(Id,Id.ToString(),2,8,100),4);
    TestEqual(TEXT("rod required"),B->Harvest(TEXT("Fish"),TEXT("Fish"),1,2,10),0);
    Tool(TEXT("FishingRod"));
    TestEqual(TEXT("catch"),B->Harvest(TEXT("Fish"),TEXT("Fish"),1,2,10),2);
    Tool(TEXT("BuildingHammer"));
    B->AddItem(TEXT("Wood"),TEXT("Wood"),5);
    C->Enqueue(TEXT("WoodenPlank"),1,B); C->Advance(1,B);
    TestEqual(TEXT("fast plank"),B->GetItemCount(TEXT("WoodenPlank")),1);
    TestEqual(TEXT("wear"),B->GetHotbarItem(0).Durability,98);
    B->AddItem(TEXT("Metal"),TEXT("Metal"),1);
    B->AddItem(TEXT("Fiber"),TEXT("Fiber"),1);
    B->AddItem(TEXT("RepairStation"),TEXT("Station"),1);
    B->RepairSelectedTool();
    TestEqual(TEXT("repair"),B->GetHotbarItem(0).Durability,100);
    TestTrue(TEXT("cold"),UERSurvivalComponent::Exposure(-5,1,45,80)<UERSurvivalComponent::Exposure(-5,1,0,0));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERChestWorldTest,"ExtinctionReborn.Inventory.ChestWorld",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERChestWorldTest::RunTest(const FString& Parameters)
{
    auto* Save=NewObject<UERPlayerSave>();
    Save->Map=TEXT("ChestTest");
    Save->Slots.SetNum(30);
    Save->Bar.Init(NAME_None,10);
    auto Valid=[&](){return Save->ValidFor(Save->Map,30);};
    FERInventoryItem Stack;
    Stack.ItemID=TEXT("Wood"); Stack.ItemName=TEXT("Wood"); Stack.Quantity=3; Stack.MaxStack=100;
    Save->Stored.Add(Stack);
    TestTrue(TEXT("old portable storage"),Valid());
    auto* Bag=NewObject<UERInventoryComponent>();
    Bag->InventorySlots.SetNum(2);
    Bag->HotbarSlots.Init(NAME_None,10);
    Bag->AddItem(TEXT("StorageChest"),TEXT("Chest"),1,1);
    Bag->AddItem(TEXT("Wood"),TEXT("Wood"),98,100);
    Bag->Stored.Add(Stack);
    FString Message;
    TestFalse(TEXT("partial stack rejected"),Bag->WithdrawLast(&Message));
    TestTrue(TEXT("no partial loss"),Bag->GetItemCount(TEXT("Wood"))==98 &&
        Bag->Stored.Num()==1 && Bag->Stored[0].Quantity==3 && !Message.IsEmpty());
    Bag->RemoveItem(TEXT("Wood"),1);
    TestTrue(TEXT("merge into full bag"),Bag->WithdrawLast(&Message));
    TestTrue(TEXT("exact count"),Bag->GetItemCount(TEXT("Wood"))==100 && Bag->Stored.IsEmpty() && Message.IsEmpty());
    Save->Chests.SetNum(2);
    auto& A=Save->Chests[0];
    auto& B=Save->Chests[1];
    A.Id=FGuid::NewGuid(); B.Id=FGuid::NewGuid();
    A.Location=FVector(100,300,50); B.Location=FVector(-500,0,50); B.Yaw=120.f;
    A.Items.Init(Stack,24);
    Stack.ItemID=TEXT("Stone"); B.Items.Add(Stack);
    TestTrue(TEXT("full and partial"),Valid());
    TArray<uint8> Data;
    if (!UGameplayStatics::SaveGameToMemory(Save,Data)) return false;
    auto* Copy=Cast<UERPlayerSave>(UGameplayStatics::LoadGameFromMemory(Data));
    if (!Copy || Copy->Chests.Num()!=2 || !Copy->ValidFor(Save->Map,30)) return false;
    TestTrue(TEXT("saved contents"),Copy->Chests[0].Items.Num()==24 && Copy->Chests[1].Items.Num()==1 &&
        Copy->Chests[1].Items[0].ItemID==TEXT("Stone") && Copy->Chests[1].Yaw==120.f && Copy->Chests[0].Location==A.Location);
    A.Items.Add(Stack); TestFalse(TEXT("reject overflow"),Valid()); A.Items.Pop();
    B.Id=A.Id; TestFalse(TEXT("reject duplicated chest"),Valid()); B.Id=FGuid::NewGuid();
    B.Items[0].ItemID=TEXT("StorageChest"); TestFalse(TEXT("reject nested kit"),Valid());
    return true;
}

#endif
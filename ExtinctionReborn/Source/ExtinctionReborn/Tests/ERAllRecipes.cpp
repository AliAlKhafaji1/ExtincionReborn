#include "../ERInventoryComponent.h"
#include "../ERCraftingComponent.h"
#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERFishing40,"ExtinctionReborn.Inventory.Fishing",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERFishing40::RunTest(const FString&)
{
    auto* B=NewObject<UERInventoryComponent>();
    B->InventorySlots.SetNum(8); B->HotbarSlots.Init(NAME_None,10);
    B->AddItem("FishingMagnet",TEXT("Fishing Magnet"),1,1);
    B->AddItem("FishingNet",TEXT("Fishing Net"),1,1);
    B->AssignInventorySlotToHotbar(0,0); B->AssignInventorySlotToHotbar(1,1); B->SelectHotbarSlot(0);
    TestEqual(TEXT("No fish on magnet"),B->Harvest("Fish",TEXT("Fish"),1,2,10),0);
    TestEqual(TEXT("Retrieve iron"),B->Harvest("Salvage",TEXT("Iron"),1,1,50),1);
    TestEqual(TEXT("Iron delivered"),B->GetItemCount("Iron"),1);
    TestEqual(TEXT("Magnet wear"),int32(B->GetHotbarItem(0).Durability),94);
    B->SelectHotbarSlot(1);
    TestEqual(TEXT("No iron in net"),B->Harvest("Salvage",TEXT("Iron"),1,1,50),0);
    TestEqual(TEXT("Net catch"),B->Harvest("Fish",TEXT("Fish"),1,2,10),2);
    return true;
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERAllRecipes,"ExtinctionReborn.Inventory.AllRecipes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERAllRecipes::RunTest(const FString&)
{
 auto* C=NewObject<UERCraftingComponent>();
 TSet<FName> Seen;
 for(const auto& R:C->GetRecipes())
 {
  const FString Label=R.RecipeID.ToString();
  TestTrue(Label+TEXT(" unique"),!Seen.Contains(R.RecipeID) && !R.RecipeID.IsNone() && R.Seconds>0 && R.Ingredients.Num()>0);
  Seen.Add(R.RecipeID);
  auto* B=NewObject<UERInventoryComponent>();
  B->InventorySlots.SetNum(30); B->HotbarSlots.Init(NAME_None,10);
  TestFalse(Label+TEXT(" empty"),C->CanCraft(R.RecipeID,B));
  for(const auto& I:R.Ingredients) B->AddItem(I.ItemID,I.ItemID.ToString(),I.Quantity);
  if(!R.Station.IsNone()){
   TestFalse(Label+TEXT(" requires station"),C->CanCraft(R.RecipeID,B));
   B->AddItem(R.Station,R.Station.ToString(),1,1);
   if(R.RecipeID=="CookedMeat")
   {
    TestFalse(TEXT("Packed fire cannot cook meat"),C->CanCraft(R.RecipeID,B));
    // The deployed fire and timed recipe require a world. Covered by ERCamp58.
    continue;
   }
  }
  TestTrue(Label+TEXT(" enqueue"),C->Enqueue(R.RecipeID,1,B));
  C->Advance(R.Seconds*.25f,B);
  TestEqual(Label+TEXT(" timing"),B->GetItemCount(R.OutputItemID),0);
  C->Advance(R.Seconds,B);
  TestEqual(Label+TEXT(" output"),B->GetItemCount(R.OutputItemID),R.OutputQuantity);
  for(const auto& I:R.Ingredients) TestEqual(Label+TEXT(" used ")+I.ItemID.ToString(),B->GetItemCount(I.ItemID),0);
  C->CancelJobs();
 }
 AddInfo(FString::Printf(TEXT("ER recipes checked %d"),Seen.Num()));
 return Seen.Num()>0;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEREquipmentLife,"ExtinctionReborn.Inventory.EquipmentLife",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEREquipmentLife::RunTest(const FString&)
{
 for (FName Id:TArray<FName>{"StoneAxe","StonePickaxe","MetalAxe","MetalPickaxe","Shovel","BuildingHammer","FishingRod","FishingNet","FishingMagnet","Flashlight","Binoculars"})
 {
  const FString Label=Id.ToString();
  auto* B=NewObject<UERInventoryComponent>();
  B->InventorySlots.SetNum(30); B->HotbarSlots.Init(NAME_None,10);
  B->AddItem(Id,Label,2,1);
  B->AssignInventorySlotToHotbar(0,0); B->SelectHotbarSlot(0);
  const FGuid Which=B->GetHotbarItem(0).Instance;
  TestTrue(Label+TEXT(" wear"),B->WearTool(Id,99));
  TestEqual(Label+TEXT(" repairable"),B->GetHotbarItem(0).Durability,1);

  TestEqual(Label+TEXT(" spare unchanged"),B->InventorySlots[1].Durability,100);
  const FName Material=B->RepairMaterial(Id);
  B->AddItem(Material,Material.ToString(),1);
  B->AddItem("Fiber",TEXT("Fiber"),1);
  B->RepairSelectedTool();
  TestEqual(Label+TEXT(" insufficient materials"),B->GetHotbarItem(0).Durability,1);
  TestEqual(Label+TEXT(" retains fiber"),B->GetItemCount("Fiber"),1);
  B->AddItem("RepairStation",TEXT("Repair Station"),1,1);
  B->RepairSelectedTool();
  TestTrue(Label+TEXT(" repaired same item"),B->GetHotbarItem(0).Instance==Which && B->GetHotbarItem(0).Durability==100);
  TestTrue(Label+TEXT(" break"),B->WearTool(Id,120));
  TestTrue(Label+TEXT(" removed"),B->GetHotbarItemID(0).IsNone() && B->InventorySlots[0].IsEmpty());
  TestFalse(Label+TEXT(" no extra wear"),B->WearTool(Id,1));
  TestEqual(Label+TEXT(" spare remains"),B->GetItemCount(Id),1);
  TestEqual(Label+TEXT(" consumes stock"),B->GetItemCount(Material)+B->GetItemCount("Fiber"),0);
 }
 return true;
}
#endif
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERStarterAxe14,"ExtinctionReborn.Inventory.FirstTree",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERStarterAxe14::RunTest(const FString&)
{
    auto* Bag=NewObject<UERInventoryComponent>();
    Bag->InventorySlots.SetNum(30);
    Bag->HotbarSlots.Init(NAME_None,10);
    auto* Craft=NewObject<UERCraftingComponent>();
    Bag->AddItem("Wood",TEXT("Wood"),5);
    Bag->AddItem("Wood",TEXT("Wood"),5);
    Bag->Harvest("Stone",TEXT("Stone"),5,100,100);
    Bag->Harvest("Fiber",TEXT("Fiber"),5,50,100);
    TestTrue(TEXT("First axe"),Craft->Enqueue("StoneAxe",1,Bag));
    Craft->Advance(60.f,Bag);
    TestEqual(TEXT("One axe"),Bag->GetItemCount("StoneAxe"),1);
    Bag->AssignHotbarItem(0,"StoneAxe");
    Bag->SelectHotbarSlot(0);
    for (int32 Hit=0;Hit<25;++Hit)
        TestEqual(TEXT("Full yield"),Bag->Harvest("Wood",TEXT("Wood"),5,250-Hit*10,100),10);
    TestEqual(TEXT("Whole tree fits"),Bag->GetItemCount("Wood"),250);
    TestEqual(TEXT("One tree weight"),Bag->WeightGrams(),25000);
    TestTrue(TEXT("Broken and unbound"),Bag->GetItemCount("StoneAxe")==0 && Bag->GetHotbarItemID(0).IsNone());
    return true;
}
#endif

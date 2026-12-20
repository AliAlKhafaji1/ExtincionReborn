#include "../ERH2TestSave.h"
#include "../ERBuildingAim.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERH2TestSaveRules,"ExtinctionReborn.H2.TestSaveRecord",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERH2TestSaveRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    UERH2TestSave* Save=NewObject<UERH2TestSave>();
    if(!TestNotNull(TEXT("save record"),Save)) return false;
    TestTrue(TEXT("encode"),Save->Encode(MakeDemoHouse(true)));
    FOccupancySnapshot Snapshot;
    TestTrue(TEXT("decode"),Save->Decode(Snapshot));
    TestEqual(TEXT("four foundations"),static_cast<int32>(Snapshot.Foundations.size()),4);
    TestEqual(TEXT("four roofs"),static_cast<int32>(Snapshot.Roofs.size()),4);
    FClosedDoors Closed,Loaded;
    Closed.insert({{0,-1},ERBuildingLayout::EAxis::AlongX});
    TestTrue(TEXT("encode closed door"),Save->EncodeDoors(Snapshot,Closed));
    TestTrue(TEXT("decode closed door"),Save->DecodeDoors(Snapshot,Loaded));
    TestEqual(TEXT("one closed door"),static_cast<int32>(Loaded.size()),1);
    Save->ClosedDoorRecords.Add(Save->ClosedDoorRecords[0]);
    TestFalse(TEXT("duplicate closed door rejected"),Save->DecodeDoors(Snapshot,Loaded));
    TestEqual(TEXT("closed door unchanged"),static_cast<int32>(Loaded.size()),1);
    FUpgradeState Tiers,LoadedTiers;
    Tiers.emplace(FPieceKey{EBuildPart::Foundation,{0,0}},EBuildTier::Metal);
    TestTrue(TEXT("encode tier"),Save->EncodeUpgrades(Snapshot,Tiers));
    TestTrue(TEXT("decode tier"),Save->DecodeUpgrades(Snapshot,LoadedTiers));
    TestEqual(TEXT("one upgraded piece"),static_cast<int32>(LoadedTiers.size()),1);
    Save->UpgradeRecords.Add(Save->UpgradeRecords[0]);
    TestFalse(TEXT("duplicate tier rejected"),Save->DecodeUpgrades(Snapshot,LoadedTiers));
    TestEqual(TEXT("upgraded piece unchanged"),static_cast<int32>(LoadedTiers.size()),1);
    Save->UpgradeRecords.Pop();
    Save->UpgradeRecords[0].Tier=255;
    TestFalse(TEXT("invalid tier rejected"),Save->DecodeUpgrades(Snapshot,LoadedTiers));
    Save->Roofs.Add(Save->Roofs[0]);
    TestFalse(TEXT("duplicate roof rejected"),Save->Decode(Snapshot));
    TestEqual(TEXT("prior snapshot unchanged"),static_cast<int32>(Snapshot.Roofs.size()),4);
    FOccupancy Perimeter;
    Perimeter.AddFoundation({0,0});
    Perimeter.AddEdge({0,0},ESide::South,EEdgePart::GateFrame);
    auto GateLayout=Perimeter.Capture();
    TestTrue(TEXT("encode gate layout"),Save->Encode(GateLayout));
    FClosedDoors GateClosed{{{0,-1},ERBuildingLayout::EAxis::AlongX}};
    TestTrue(TEXT("encode closed gate"),Save->EncodeDoors(GateLayout,GateClosed));
    TestTrue(TEXT("decode closed gate"),Save->DecodeDoors(GateLayout,Loaded));
    Save->ClosedDoorRecords[0].Part=static_cast<uint8>(EEdgePart::DoorFrame);
    TestFalse(TEXT("gate record cannot masquerade as door"),Save->DecodeDoors(GateLayout,Loaded));
    FFurnishings Furniture,LoadedFurniture;
    Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Chest,{}});
    TestTrue(TEXT("encode furniture"),Save->EncodeFurniture(GateLayout,Furniture));
    TestTrue(TEXT("decode furniture"),Save->DecodeFurniture(GateLayout,LoadedFurniture));
    TestEqual(TEXT("one furniture record"),static_cast<int32>(LoadedFurniture.size()),1);
    Furniture.begin()->second.Stock[0]=5;
    TestFalse(TEXT("nonempty chest cannot be saved"),Save->EncodeFurniture(GateLayout,Furniture));
    Save->FurnitureRecords.Add(Save->FurnitureRecords[0]);
    TestFalse(TEXT("duplicate furniture rejected"),Save->DecodeFurniture(GateLayout,LoadedFurniture));
    TestEqual(TEXT("loaded furniture unchanged"),static_cast<int32>(LoadedFurniture.size()),1);
    auto FullHouse=MakeDemoHouse(true);
    TestTrue(TEXT("encode v6 house"),Save->Encode(FullHouse));
    FFurnishings WaterState,LoadedWater;
    WaterState.emplace(FCell{0,0},FFurnitureRecord{EFurniture::WaterTank,{},55,0});
    WaterState.emplace(FCell{0,1},FFurnitureRecord{EFurniture::Planter,{},0,2});
    TestTrue(TEXT("encode water"),Save->EncodeFurniture(FullHouse,WaterState));
    TestTrue(TEXT("decode water"),Save->DecodeFurniture(FullHouse,LoadedWater));
    if(LoadedWater.size()==2) TestEqual(TEXT("tank state"),LoadedWater.at({0,0}).Water,55);
    FUpperStorey Upper,LoadedUpper;
    Upper.Edges.push_back({{{0,0},ERBuildingLayout::EAxis::AlongX},EEdgePart::Wall});
    TestTrue(TEXT("encode upper"),Save->EncodeUpper(FullHouse,WaterState,Upper));
    TestTrue(TEXT("decode upper"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("one upper wall"),static_cast<int32>(LoadedUpper.Count()),1);
    Save->UpperEdges.Add(Save->UpperEdges[0]);
    TestFalse(TEXT("duplicate upper rejected"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestTrue(TEXT("encode v8 layout"),Save->Encode(FullHouse));
    Upper.Edges[0].Part=EEdgePart::DoorFrame;
    Upper.ClosedDoors.insert(Upper.Edges[0].Key);
    TestTrue(TEXT("encode upper closed door"),Save->EncodeUpper(FullHouse,WaterState,Upper));
    TestTrue(TEXT("decode upper closed door"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("one upper closed door"),static_cast<int32>(LoadedUpper.ClosedDoors.size()),1);
    Save->UpperClosedDoorRecords.Add(Save->UpperClosedDoorRecords[0]);
    TestFalse(TEXT("duplicate upper door rejected"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("prior upper door preserved"),static_cast<int32>(LoadedUpper.ClosedDoors.size()),1);
    Save->UpperClosedDoorRecords.Pop();
    Save->Version=7;
    TestFalse(TEXT("legacy schema cannot contain upper door record"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    Save->UpperClosedDoorRecords.Reset();
    TestTrue(TEXT("v7 upper doors migrate open"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("legacy open door"),static_cast<int32>(LoadedUpper.ClosedDoors.size()),0);
    TestTrue(TEXT("encode v9 layout"),Save->Encode(FullHouse));
    const auto UpperKey=Upper.Edges[0].Key;
    Upper.Upgrades.emplace(FPieceKey{EBuildPart::DoorFrame,UpperKey.Cell,UpperKey.Axis},EBuildTier::Metal);
    TestTrue(TEXT("encode upper tier"),Save->EncodeUpper(FullHouse,WaterState,Upper));
    TestTrue(TEXT("decode upper tier"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("one upgraded upper piece"),static_cast<int32>(LoadedUpper.Upgrades.size()),1);
    Save->UpperUpgradeRecords.Add(Save->UpperUpgradeRecords[0]);
    TestFalse(TEXT("duplicate upper tier rejected"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    Save->UpperUpgradeRecords.Pop();
    Save->UpperUpgradeRecords[0].Tier=255;
    TestFalse(TEXT("invalid upper tier rejected"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    Save->UpperUpgradeRecords[0].Tier=static_cast<uint8>(EBuildTier::Metal);
    Save->UpperUpgradeRecords[0].Part=static_cast<uint8>(EBuildPart::Foundation);
    TestFalse(TEXT("virtual floor tier rejected"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    Save->Version=8;
    TestFalse(TEXT("v8 cannot contain upper tiers"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    Save->UpperUpgradeRecords.Reset();
    TestTrue(TEXT("v8 upper migrates to wood"),Save->DecodeUpper(FullHouse,WaterState,LoadedUpper));
    TestEqual(TEXT("no upper tier after migration"),static_cast<int32>(LoadedUpper.Upgrades.size()),0);
    TestEqual(TEXT("closed upper door preserved"),static_cast<int32>(LoadedUpper.ClosedDoors.size()),1);
    TestTrue(TEXT("encode economy layout"),Save->Encode(GateLayout));
    FTestWallet Wallet{{100,50,25}},DecodedWallet;
    TestTrue(TEXT("encode test wallet"),Save->EncodeWallet(Wallet));
    Save->SaveGeneration=1;
    FFurnishings Stocked,LoadedStocked;
    Stocked.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Chest,{15,10,5}});
    TestTrue(TEXT("wallet mode saves stocked chest"),Save->EncodeFurniture(GateLayout,Stocked));
    TestTrue(TEXT("decode test wallet"),Save->DecodeWallet(DecodedWallet));
    TestEqual(TEXT("wallet wood"),DecodedWallet.Count(EStoredResource::Wood),100);
    TestTrue(TEXT("decode stocked chest"),Save->DecodeFurniture(GateLayout,LoadedStocked));
    if(LoadedStocked.size()==1) TestEqual(TEXT("chest stock"),LoadedStocked.begin()->second.Stock[0],15);
    Save->FurnitureRecords[0].StockWood=101;
    TestFalse(TEXT("invalid chest capacity rejected"),Save->DecodeFurniture(GateLayout,LoadedStocked));
    Save->Version=7;
    TestTrue(TEXT("v7 wallet still decodes"),Save->DecodeWallet(DecodedWallet));
    Save->WalletAmounts.X=-1;
    TestFalse(TEXT("negative wallet rejected"),Save->DecodeWallet(DecodedWallet));
    TestEqual(TEXT("wallet output preserved"),DecodedWallet.Count(EStoredResource::Wood),100);
    FPoint3 Target;
    TestTrue(TEXT("foundation aim"),TryAimAtBuildPlane(EBuildPart::Foundation,{0,0,160},{1,0,-1},Target));
    TestTrue(TEXT("plane height"),Target.Z==0);
    return true;
}
#endif

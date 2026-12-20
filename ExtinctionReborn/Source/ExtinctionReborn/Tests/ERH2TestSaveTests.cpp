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
    FPoint3 Target;
    TestTrue(TEXT("foundation aim"),TryAimAtBuildPlane(EBuildPart::Foundation,{0,0,160},{1,0,-1},Target));
    TestTrue(TEXT("plane height"),Target.Z==0);
    return true;
}
#endif

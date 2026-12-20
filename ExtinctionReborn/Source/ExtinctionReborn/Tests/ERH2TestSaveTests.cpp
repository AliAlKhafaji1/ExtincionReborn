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
    Save->Roofs.Add(Save->Roofs[0]);
    TestFalse(TEXT("duplicate roof rejected"),Save->Decode(Snapshot));
    TestEqual(TEXT("prior snapshot unchanged"),static_cast<int32>(Snapshot.Roofs.size()),4);
    FPoint3 Target;
    TestTrue(TEXT("foundation aim"),TryAimAtBuildPlane(EBuildPart::Foundation,{0,0,160},{1,0,-1},Target));
    TestTrue(TEXT("plane height"),Target.Z==0);
    return true;
}
#endif

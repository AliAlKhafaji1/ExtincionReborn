#include "../ERBuildingFurnishingDetails.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERH2FurnishingDetails,"ExtinctionReborn.H2.FurnishingDetails",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERH2FurnishingDetails::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    const auto Base=MakeDemoHouse(true);
    FFurnishings Ground{{{0,0},{EFurniture::Chest,{}}}};
    FUpperStorey Upper;Upper.Furniture=Ground;
    std::vector<FTierBox> Details;
    if(!TestTrue(TEXT("ground accents"),TryAppendFurnishingDetails(Base,Ground,{},{},Details))) return false;
    const auto Count=Details.size();
    if(!TestTrue(TEXT("nonempty accents"),Count>0)) return false;
    std::vector<FTierBox> Elevated;
    if(!TestTrue(TEXT("upper accents"),TryAppendFurnishingDetails(Base,{},Upper,{},Elevated))) return false;
    if(!TestEqual(TEXT("same upper count"),static_cast<int32>(Elevated.size()),static_cast<int32>(Count))) return false;
    for(std::size_t I=0;I<Count;++I)
        TestTrue(TEXT("upper relative height"),std::abs(Elevated[I].Box.Z-Details[I].Box.Z-UpperStoreyZ)<1e-8);
    FUtilityNetwork Network;Network.Explicit=true;FWallKey Key;
    if(!TryWallKey({0,0},ESide::East,Key)) return false;
    Network.Links.insert(Key);
    if(!TestTrue(TEXT("append shared connection markers"),TryAppendFurnishingDetails(Base,{}, {},Network,Details))) return false;
    TestEqual(TEXT("one link, two visible markers"),static_cast<int32>(Details.size()),static_cast<int32>(Count+2));
    Network.Explicit=false;
    TestFalse(TEXT("invalid network rejected"),TryAppendFurnishingDetails(Base,{}, {},Network,Details));
    TestEqual(TEXT("rejection preserves output"),static_cast<int32>(Details.size()),static_cast<int32>(Count+2));
    return true;
}
#endif

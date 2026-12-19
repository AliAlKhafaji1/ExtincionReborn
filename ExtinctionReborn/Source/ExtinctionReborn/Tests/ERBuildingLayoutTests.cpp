#include "../ERBuildingLayout.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBuildingLayoutRules, "ExtinctionReborn.H2.BuildingLayout",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERBuildingLayoutRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    FCell Cell;
    TestTrue(TEXT("negative grid"), TrySnap({1000,-2500},{1300,-2800},Cell) && Cell == FCell{1,-1});
    TestTrue(TEXT("snap at tolerance"), TrySnap({0,0},{380,0},Cell));
    TestFalse(TEXT("outside tolerance"), TrySnap({0,0},{380.1,0},Cell));
    TestFalse(TEXT("diagonal tolerance"), TrySnap({0,0},{360,60},Cell));
    FWallKey A,B;
    const bool Both=TryWallKey({0,0},ESide::East,A) && TryWallKey({1,0},ESide::West,B);
    TestTrue(TEXT("shared wall has single canonical key"), Both && A==B);
    auto Has=[](FCell C) { return C==FCell{0,0}; };
    TestTrue(TEXT("neighbor supports wall"), IsWallSupported({1,0},ESide::West,Has));
    TestFalse(TEXT("unsupported wall"), IsWallSupported({2,0},ESide::West,Has));
    return true;
}
#endif

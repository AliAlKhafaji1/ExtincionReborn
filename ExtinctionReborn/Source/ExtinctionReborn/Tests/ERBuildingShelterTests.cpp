#include "../ERBuildingShelter.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERH2ShelterRules,"ExtinctionReborn.H2.ShelterZones",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FERH2ShelterRules::RunTest(const FString& Parameters)
{
    using namespace ERBuildingLayout;
    auto Base=MakeDemoHouse(true);
    FClosedDoors Doors;
    FFurnishings Furniture;
    FUpperStorey Upper;
    std::vector<FShelterZone> Zones;
    TestTrue(TEXT("open house analysis"),TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones));
    if(Zones.size()!=1) {AddError(TEXT("Expected one roofed zone"));return false;}
    TestEqual(TEXT("window and door openings"),static_cast<int32>(Zones[0].ExposedEdges),2);
    FWallKey South;
    if(!TryWallKey({0,0},ESide::South,South)) return false;
    Doors.insert(South);
    for(auto& E:Base.Edges) if(E.Part==EEdgePart::WindowFrame) E.Part=EEdgePart::Wall;
    TestTrue(TEXT("closed house analysis"),TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones));
    if(Zones.size()!=1) return false;
    TestTrue(TEXT("enclosed ground zone"),Zones[0].IsEnclosed());
    Upper.Edges=Base.Edges;Upper.Roofs=Base.Roofs;Upper.ClosedDoors=Doors;
    Upper.Furniture.emplace(FCell{0,0},FFurnitureRecord{EFurniture::Bed,{}});
    TestTrue(TEXT("second floor analysis"),TryAnalyzeShelter(Base,Doors,Furniture,Upper,Zones));
    if(Zones.size()!=2) return false;
    TestTrue(TEXT("independent enclosed upper zone"),Zones[1].Level==1 && Zones[1].IsEnclosed());
    TestEqual(TEXT("upper bed"),static_cast<int32>(Zones[1].Beds),1);
    return true;
}
#endif

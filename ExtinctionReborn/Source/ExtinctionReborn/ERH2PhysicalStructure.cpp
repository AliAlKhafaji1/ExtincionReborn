#include "ERH2PhysicalStructure.h"
#include "ERBuildingFurnishingDetails.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AERH2PhysicalStructure::AERH2PhysicalStructure()
{
    PrimaryActorTick.bCanEverTick=false;
    SetReplicates(false);
    Meshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StructureMeshes"));
    StoneMeshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StoneMeshes"));
    MetalMeshes=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MetalMeshes"));
    GreenhouseCovers=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GreenhouseCovers"));
    SetRootComponent(Meshes);
    GreenhouseCovers->SetupAttachment(Meshes);
    StoneMeshes->SetupAttachment(Meshes);
    MetalMeshes->SetupAttachment(Meshes);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get(),GreenhouseCovers.Get()})
    {
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionObjectType(ECC_WorldDynamic);
        Component->SetCollisionResponseToAllChannels(ECR_Block);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Cube.Succeeded()) Component->SetStaticMesh(Cube.Object);
    }
    WoodDetails=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WoodSurfaceDetails"));
    StoneDetails=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("StoneSurfaceDetails"));
    MetalDetails=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MetalSurfaceDetails"));
    for(auto* Component:{WoodDetails.Get(),StoneDetails.Get(),MetalDetails.Get()})
    {
        Component->SetupAttachment(Meshes);
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionResponseToAllChannels(ECR_Ignore);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        if(Cube.Succeeded()) Component->SetStaticMesh(Cube.Object);
    }
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
}

void AERH2PhysicalStructure::ConfigureMaterials(UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal,UMaterialInterface* GreenhouseCover)
{
    if(GreenhouseCover) GreenhouseCovers->SetMaterial(0,GreenhouseCover);
    if(Wood) Meshes->SetMaterial(0,Wood);
    if(Stone) StoneMeshes->SetMaterial(0,Stone);
    if(Metal) MetalMeshes->SetMaterial(0,Metal);
}

void AERH2PhysicalStructure::ConfigureVisualDetails(bool bEnabled,UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal)
{
    bVisualDetails=bEnabled;
    WoodDetails->SetMaterial(0,Wood?Wood:Meshes->GetMaterial(0));
    StoneDetails->SetMaterial(0,Stone?Stone:StoneMeshes->GetMaterial(0));
    MetalDetails->SetMaterial(0,Metal?Metal:MetalMeshes->GetMaterial(0));
}
bool AERH2PhysicalStructure::StageSnapshot(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    const ERBuildingLayout::FClosedDoors& ClosedDoors,const ERBuildingLayout::FUpgradeState& Upgrades,
    const ERBuildingLayout::FFurnishings& Furniture,bool bSunlight,const ERBuildingLayout::FUpperStorey& Upper,const ERBuildingLayout::FUtilityNetwork& Network)
{
    using namespace ERBuildingLayout;
    Deactivate();
    bReady=false;
    for(auto& Light:UtilityLights) if(IsValid(Light)) Light->DestroyComponent();
    UtilityLights.Reset();
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get(),GreenhouseCovers.Get()})
    {
        if(!Component || !Component->GetStaticMesh()) return false;
        Component->ClearInstances();
    }
    for(auto* C:{WoodDetails.Get(),StoneDetails.Get(),MetalDetails.Get()}) C->ClearInstances();
    std::vector<FTierBox> Boxes;
    if(!TryBuildTierGeometry(Snapshot,ClosedDoors,Upgrades,Boxes) || !ValidateFurnishings(Snapshot,Furniture)) return false;
    const auto GroundCores=Boxes;
    for(const auto& P:Furniture)
    {
        std::vector<ERBuildingLayout::FBox> Parts;
        if(P.second.Kind==EFurniture::Greenhouse)
        {
            std::vector<ERBuildingLayout::FBox> Covers;
            if(!TryGreenhouseGeometry(P.first,Parts,Covers)) return false;
            for(const auto& B:Covers)
                if(GreenhouseCovers->AddInstance(FTransform(FQuat::Identity,FVector(B.X,B.Y,B.Z),
                    FVector(B.SizeX/100,B.SizeY/100,B.SizeZ/100)),false)==INDEX_NONE) return false;
        }
        else if(!TryFurnitureGeometry(P.first,P.second.Kind,Parts)) return false;
        for(const auto& Part:Parts) Boxes.push_back({Part,EBuildTier::Wood});
    }
    std::vector<FTierBox> UpperBoxes;
    if(!TryUpperTierGeometry(Snapshot,Furniture,Upper,UpperBoxes)) return false;
    Boxes.insert(Boxes.end(),UpperBoxes.begin(),UpperBoxes.end());
    if(bVisualDetails)
    {
        // Keep details independent of collider staging and omit the entire
        // overlay if the visual budget is exceeded or a detail instance fails.
        std::vector<FTierBox> DetailCores=GroundCores;
        FOccupancy Virtual;
        std::vector<FTierBox> UpperCores;
        if(TryMakeUpperLayout(Snapshot,Furniture,Upper,Virtual) &&
            TryBuildTierGeometry(Virtual.Capture(),Upper.ClosedDoors,Upper.Upgrades,UpperCores))
        {
            UpperCores.erase(UpperCores.begin(),UpperCores.begin()+Virtual.FoundationCount());
            for(auto& E:UpperCores) E.Box.Z+=UpperStoreyZ;
            DetailCores.insert(DetailCores.end(),UpperCores.begin(),UpperCores.end());
            std::vector<FTierBox> Details;
            if(TryMakeStructuralDetails(DetailCores,Details) &&
                TryAppendFurnishingDetails(Snapshot,Furniture,Upper,Network,Details))
            {
                bool bDetailOk=true;
                for(const auto& E:Details)
                {
                    const auto& B=E.Box;
                    auto* Component=E.Tier==EBuildTier::Metal?MetalDetails.Get():
                        E.Tier==EBuildTier::Stone?StoneDetails.Get():WoodDetails.Get();
                    if(!Component->GetStaticMesh() ||
                        Component->AddInstance(FTransform(FQuat::Identity,FVector(B.X,B.Y,B.Z),FVector(B.SizeX/100,B.SizeY/100,B.SizeZ/100)),false)==INDEX_NONE)
                    {bDetailOk=false;break;}
                }
                if(!bDetailOk) for(auto* C:{WoodDetails.Get(),StoneDetails.Get(),MetalDetails.Get()}) C->ClearInstances();
            }
        }
    }

    for(const auto& Entry:Boxes)
    {
        const auto& Box=Entry.Box;
        auto* Component=Entry.Tier==EBuildTier::Metal?MetalMeshes.Get():
            Entry.Tier==EBuildTier::Stone?StoneMeshes.Get():Meshes.Get();
        const FTransform Local(FQuat::Identity,FVector(Box.X,Box.Y,Box.Z),
            FVector(Box.SizeX/100,Box.SizeY/100,Box.SizeZ/100));
        if(Component->AddInstance(Local,false)==INDEX_NONE)
        {
            for(auto* C:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get(),GreenhouseCovers.Get()}) C->ClearInstances();
            return false;
        }
    }
    std::vector<FUtilityGroup> Utilities;
    if(!TryAnalyzeUtilities(Snapshot,Furniture,bSunlight,Utilities,Network)) return false;
    for(const auto& Group:Utilities)
        for(const auto& Cell:Group.PoweredLamps)
        {
            auto* Light=NewObject<UPointLightComponent>(this);
            if(!IsValid(Light)) return false;
            AddInstanceComponent(Light);
            Light->SetupAttachment(GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(FVector(Cell.X*CellSizeCm,Cell.Y*CellSizeCm,100));
            Light->SetIntensity(1200);
            Light->SetAttenuationRadius(400);
            Light->SetCastShadows(false);
            Light->SetVisibility(false);
            Light->RegisterComponent();
            UtilityLights.Add(Light);
            if(!Light->IsRegistered()) return false;
        }
    bReady=true;
    return true;
}

void AERH2PhysicalStructure::PublishStaged()
{
    if(!bReady) return;
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get(),GreenhouseCovers.Get()})
        Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    SetActorEnableCollision(true);
    SetActorHiddenInGame(false);
    for(auto& Light:UtilityLights) if(IsValid(Light)) Light->SetVisibility(true);
}

void AERH2PhysicalStructure::Deactivate()
{
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    for(auto& Light:UtilityLights) if(IsValid(Light)) Light->SetVisibility(false);
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get(),GreenhouseCovers.Get()})
        if(Component) Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

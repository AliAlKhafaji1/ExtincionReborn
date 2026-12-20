#include "ERH2PhysicalStructure.h"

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
    SetRootComponent(Meshes);
    StoneMeshes->SetupAttachment(Meshes);
    MetalMeshes->SetupAttachment(Meshes);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
    {
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionObjectType(ECC_WorldDynamic);
        Component->SetCollisionResponseToAllChannels(ECR_Block);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if(Cube.Succeeded()) Component->SetStaticMesh(Cube.Object);
    }
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
}

void AERH2PhysicalStructure::ConfigureMaterials(UMaterialInterface* Wood,UMaterialInterface* Stone,UMaterialInterface* Metal)
{
    if(Wood) Meshes->SetMaterial(0,Wood);
    if(Stone) StoneMeshes->SetMaterial(0,Stone);
    if(Metal) MetalMeshes->SetMaterial(0,Metal);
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
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
    {
        if(!Component || !Component->GetStaticMesh()) return false;
        Component->ClearInstances();
    }
    std::vector<FTierBox> Boxes;
    if(!TryBuildTierGeometry(Snapshot,ClosedDoors,Upgrades,Boxes) || !ValidateFurnishings(Snapshot,Furniture)) return false;
    for(const auto& P:Furniture)
    {
        std::vector<ERBuildingLayout::FBox> Parts;
        if(!TryFurnitureGeometry(P.first,P.second.Kind,Parts)) return false;
        for(const auto& Part:Parts) Boxes.push_back({Part,EBuildTier::Wood});
    }
    std::vector<FTierBox> UpperBoxes;
    if(!TryUpperTierGeometry(Snapshot,Furniture,Upper,UpperBoxes)) return false;
    Boxes.insert(Boxes.end(),UpperBoxes.begin(),UpperBoxes.end());
    for(const auto& Entry:Boxes)
    {
        const auto& Box=Entry.Box;
        auto* Component=Entry.Tier==EBuildTier::Metal?MetalMeshes.Get():
            Entry.Tier==EBuildTier::Stone?StoneMeshes.Get():Meshes.Get();
        const FTransform Local(FQuat::Identity,FVector(Box.X,Box.Y,Box.Z),
            FVector(Box.SizeX/100,Box.SizeY/100,Box.SizeZ/100));
        if(Component->AddInstance(Local,false)==INDEX_NONE)
        {
            for(auto* C:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()}) C->ClearInstances();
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
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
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
    for(auto* Component:{Meshes.Get(),StoneMeshes.Get(),MetalMeshes.Get()})
        if(Component) Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

#include "ERH2BuildRuntime.h"
#include "ERH2TestSave.h"
#include "ERBuildingCheckpoint.h"
#include "Kismet/GameplayStatics.h"
#include "ERH2PhysicalStructure.h"
#include "ERH2InventoryBridge.h"
#include "ERH2WorldQueryBridge.h"
#include "ERInventoryComponent.h"
#include "Templates/UnrealTemplate.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "UObject/StrongObjectPtr.h"
#include "Materials/MaterialInterface.h"

AERH2BuildRuntime::AERH2BuildRuntime()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GridRoot")));
    SetReplicates(false);
    SetActorEnableCollision(false);
}

void AERH2BuildRuntime::BeginPlay()
{
    Super::BeginPlay();
    FixedGrid=GetActorTransform();
    UtilityNetwork.Explicit=bUseExplicitUtilities && GetNetMode()==NM_Standalone &&
        UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"));
    UtilityNetwork.Separate=UtilityNetwork.Explicit && bUseSeparateUtilities;
    Claims.Enabled=bUseTestClaims && GetNetMode()==NM_Standalone &&
        UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"));
    bEconomyActive=bUseIsolatedEconomy && GetNetMode()==NM_Standalone &&
        UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"));
    if(bEnableTestDockWater && GetNetMode()==NM_Standalone &&
        UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")) &&
        TestDockWaterTiles.Num()<=static_cast<int32>(ERBuildingLayout::MaxDockWaterCells))
    {
        using namespace ERBuildingLayout;
        FDockWaterCells Candidate;
        for(const auto& P:TestDockWaterTiles)
            Candidate.emplace(FCell{P.X,P.Y});
        if(Candidate.size()==static_cast<std::size_t>(TestDockWaterTiles.Num()) && ValidateDockWater({},Candidate))
            DockWater.swap(Candidate);
    }
    if(bEconomyActive)
    {
        using namespace ERBuildingLayout;
        Wallet.Amounts={FMath::Clamp(StartingTestResources.X,0,TestWalletCap),
            FMath::Clamp(StartingTestResources.Y,0,TestWalletCap),FMath::Clamp(StartingTestResources.Z,0,TestWalletCap)};
    }
}

void AERH2BuildRuntime::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if(IsValid(CurrentStructure))
    {
        CurrentStructure->Deactivate();
        CurrentStructure->Destroy();
    }
    CurrentStructure=nullptr;
    Super::EndPlay(EndPlayReason);
}

ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::TryApply(
    const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    UWorld* World=GetWorld();
    if(!IsInGameThread() || !IsValid(World) || !World->IsGameWorld() ||
        !HasActorBegunPlay() || GetNetMode()!=NM_Standalone ||
        !IsValid(Inventory) || Inventory->GetWorld()!=World || bApplying ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    if(!CanEditClaimBuild(Claims,LocalRequest,TestOwner)) return {};
    // Detect an unexpectedly destroyed structure instead of silently reconstructing it.
    if(!IsValid(CurrentStructure) &&
        (Layout.FoundationCount()!=0 || Layout.EdgeCount()!=0 || Layout.RoofCount()!=0))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    TGuardValue<bool> Applying(bApplying,true);

    // The logical grid controls duplicate/connected positions. Ignore exactly
    // our existing physical representation, not the player or other structures.
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(
        World,FixedGrid,LocalRequest,CurrentStructure.Get());
    AERH2PhysicalStructure* Staged=nullptr;
    FClosedDoors CandidateDoors;
    FUpgradeState CandidateUpgrades;
    return CommitStagedBuild(Layout,LocalRequest,GetBuildResource(EStoredResource::Wood,Inventory),Evidence,
        [&](const FOccupancySnapshot& Snapshot)
        {
            if(Snapshot.Foundations.size()+Snapshot.Edges.size()+Snapshot.Roofs.size()+Furniture.size()+Upper.Count()>MaxIsolatedSavePieces ||
                !ValidateFurnishings(Snapshot,Furniture) || !ValidateUtilityNetwork(Snapshot,UtilityNetwork)) return false;
            FOccupancy UpperCheck;
            if(!TryMakeUpperLayout(Snapshot,Furniture,Upper,UpperCheck)) return false;
            CandidateDoors=RetainExistingDoors(Snapshot,ClosedDoors);
            CandidateUpgrades=RetainUpgrades(Snapshot,Upgrades);
            Staged=StageCandidate(Snapshot,CandidateDoors,CandidateUpgrades,Furniture,bTestSunlight,Upper);
            return IsValid(Staged);
        },
        [&]()
        {
            if(IsValid(Staged))
            {
                Staged->Deactivate();
                Staged->Destroy();
            }
            Staged=nullptr;
        },
        [&](int Amount){return DebitBuildResource(EStoredResource::Wood,Amount,Inventory);},
        [&]()
        {
            ClosedDoors.swap(CandidateDoors);
            Upgrades.swap(CandidateUpgrades);
            Claims=RetainClaims(Layout.Capture(),Claims);
            PublishCandidate(Staged);
        });
}

ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::PreviewApply(
    const ERBuildingLayout::FBuildRequest& LocalRequest,UERInventoryComponent* Inventory) const
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone ||
        !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() || bApplying ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    if(!IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        (!IsValid(CurrentStructure) && (Layout.FoundationCount()+Layout.EdgeCount()+Layout.RoofCount()!=0)))
        return {ETransactionStatus::WorldStageRejected,EBuildStatus::Invalid,0};
    if(!CanEditClaimBuild(Claims,LocalRequest,TestOwner)) return {};
    FOccupancy Candidate;
    const auto Evidence=ERH2WorldQueryBridge::GatherPlacementEvidence(
        GetWorld(),FixedGrid,LocalRequest,CurrentStructure.Get());
    auto Result=PreparePaidBuild(Layout,LocalRequest,GetBuildResource(EStoredResource::Wood,Inventory),Evidence,Candidate);
    if(Result.Status==ETransactionStatus::Success && (Candidate.FoundationCount()+Candidate.EdgeCount()+Candidate.RoofCount()+Furniture.size()+Upper.Count()>MaxIsolatedSavePieces ||
        !ValidateFurnishings(Candidate.Capture(),Furniture) || !ValidateUtilityNetwork(Candidate.Capture(),UtilityNetwork)))
        Result.Status=ETransactionStatus::WorldStageRejected;
    FOccupancy UpperCheck;
    if(Result.Status==ETransactionStatus::Success && !TryMakeUpperLayout(Candidate.Capture(),Furniture,Upper,UpperCheck))
        Result.Status=ETransactionStatus::WorldStageRejected;
    return Result;
}

bool AERH2BuildRuntime::GetSettlementGroups(std::vector<ERBuildingLayout::FSettlementGroup>& Out) const
{
    return IsInGameThread() && ERBuildingLayout::TryAnalyzeSettlement(Layout.Capture(),Out,Furniture);
}

bool AERH2BuildRuntime::CycleTestOwner()
{
    if(!IsInGameThread() || !Claims.Enabled || !HasActorBegunPlay() || bApplying || GetNetMode()!=NM_Standalone ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return false;
    TestOwner=TestOwner==1?2:1;
    return true;
}
bool AERH2BuildRuntime::TrySettlementClaim(const ERBuildingLayout::FBuildRequest& Request,bool bRelease)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !Claims.Enabled || !HasActorBegunPlay() || bApplying || GetNetMode()!=NM_Standalone ||
        !IsValid(CurrentStructure) || !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")) ||
        Request.Part!=EBuildPart::Foundation) return false;
    FResolvedPlacement P;
    if(ResolvePlacement(Request,P)!=EBuildStatus::Success) return false;
    TGuardValue<bool> Applying(bApplying,true);
    FClaims Candidate;
    if(!PrepareSettlementClaim(Layout.Capture(),Furniture,Claims,P.Cell,TestOwner,bRelease,Candidate)) return false;
    Claims=std::move(Candidate);return true;
}
bool AERH2BuildRuntime::GetShelterZones(std::vector<ERBuildingLayout::FShelterZone>& Out) const
{
    return IsInGameThread() && ERBuildingLayout::TryAnalyzeShelter(Layout.Capture(),ClosedDoors,Furniture,Upper,Out);
}
bool AERH2BuildRuntime::GetAnimalPens(std::vector<ERBuildingLayout::FAnimalPen>& Out) const
{
    return IsInGameThread() && ERBuildingLayout::TryAnalyzeAnimalPens(Layout.Capture(),ClosedDoors,Furniture,Out);
}


namespace
{
    bool DoorPanelClear(UWorld* World,const FTransform& Grid,const AActor* Own,const ERBuildingLayout::FBox& Box)
    {
        if(!IsValid(World)) return false;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(ERH2DoorPanel),false);
        if(IsValid(Own)) Params.AddIgnoredActor(Own);
        FCollisionObjectQueryParams Objects;
        for(const auto Channel:{ECC_WorldStatic,ECC_WorldDynamic,ECC_Pawn,ECC_PhysicsBody,ECC_Vehicle,ECC_Destructible})
            Objects.AddObjectTypesToQuery(Channel);
        return !World->OverlapAnyTestByObjectType(Grid.TransformPosition(FVector(Box.X,Box.Y,Box.Z)),
            Grid.GetRotation(),Objects,FCollisionShape::MakeBox(FVector(Box.SizeX/2,Box.SizeY/2,Box.SizeZ/2)),Params);
    }
}

bool AERH2BuildRuntime::TryToggleDoor(const ERBuildingLayout::FBuildRequest& Request,bool bUpper)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return false;
    UWorld* World=GetWorld();
    if(!IsValid(World) || !World->IsGameWorld()) return false;
    if(!CanEditClaimBuild(Claims,Request,TestOwner)) return false;
    TGuardValue<bool> Applying(bApplying,true);
    const auto Snapshot=Layout.Capture();
    if(bUpper)
    {
        FUpperStorey CandidateUpper;
        if(!PrepareUpperDoorToggle(Snapshot,Furniture,Upper,Request,[&](const ERBuildingLayout::FBox& Box)
            {return DoorPanelClear(World,GetUpperGrid(),CurrentStructure.Get(),Box);},CandidateUpper)) return false;
        auto* Staged=StageCandidate(Snapshot,ClosedDoors,Upgrades,Furniture,bTestSunlight,CandidateUpper);
        if(!IsValid(Staged)) return false;
        Upper=std::move(CandidateUpper);
        PublishCandidate(Staged);
        return true;
    }
    FClosedDoors Candidate;
    if(!PrepareDoorToggle(Snapshot,ClosedDoors,Request,[&](const ERBuildingLayout::FBox& Box)
        {return DoorPanelClear(World,FixedGrid,CurrentStructure.Get(),Box);},Candidate)) return false;
    auto* Staged=StageCandidate(Snapshot,Candidate,Upgrades,Furniture,bTestSunlight,Upper);
    if(!IsValid(Staged)) return false;
    ClosedDoors.swap(Candidate);
    PublishCandidate(Staged);
    return true;
}

FString AERH2BuildRuntime::GetIsolatedSlotName() const
{
    if(!bAllowIsolatedTestSaves || TestSlotId.IsEmpty() || TestSlotId.Len()>32) return {};
    for(const TCHAR C:TestSlotId)
        if(!((C>=TEXT('a') && C<=TEXT('z')) || (C>=TEXT('A') && C<=TEXT('Z')) ||
             (C>=TEXT('0') && C<=TEXT('9')) || C==TEXT('_'))) return {};
    return FString(Claims.Enabled?TEXT("ER_H2_Claim_"):TEXT(""))+FString(UtilityNetwork.Separate?TEXT("ER_H2_Split_"):TEXT(""))+FString(UtilityNetwork.Explicit?(bEconomyActive?TEXT("ER_H2_LinkEconomy_"):TEXT("ER_H2_LinkLayout_")):
        (bEconomyActive?TEXT("ER_H2_Economy_"):TEXT("ER_H2_Isolated_")))+TestSlotId;
}

namespace
{
    using namespace ERBuildingLayout;
    bool SameTestLocation(const UERH2TestSave* Save,const FString& Map,const FTransform& Grid)
    {
        return IsValid(Save) && Save->MapName==Map && Save->Grid.Equals(Grid,0.01);
    }
    int32 ValidEconomyGeneration(const UERH2TestSave* Save,const FString& Map,const FTransform& Grid,bool bExplicit,bool bSeparate,bool bClaims)
    {
        if(!SameTestLocation(Save,Map,Grid) || Save->SaveGeneration<=0) return 0;
        FTestWallet Wallet;
        FOccupancySnapshot Base;
        FClosedDoors Doors;
        FUpgradeState Tiers;
        FFurnishings Furniture;
        FUpperStorey Upper;
        FUtilityNetwork Network;
        FClaims Claims;
        if(!Save->DecodeWallet(Wallet) || !Save->Decode(Base) || !Save->DecodeDoors(Base,Doors) ||
            !Save->DecodeUpgrades(Base,Tiers) || !Save->DecodeFurniture(Base,Furniture) ||
            !Save->DecodeUpper(Base,Furniture,Upper) || !Save->DecodeUtilityNetwork(Base,Network) || Network.Explicit!=bExplicit || Network.Separate!=bSeparate || !Save->DecodeClaims(Base,Claims) || Claims.Enabled!=bClaims) return 0;
        return Save->SaveGeneration;
    }
    FString CheckpointSlot(const FString& Base,ECheckpoint Which)
    {
        return Base+(Which==ECheckpoint::A?TEXT("_A"):TEXT("_B"));
    }
    UERH2TestSave* ReadCheckpoint(const FString& Base,ECheckpoint Which)
    {
        const FString Name=CheckpointSlot(Base,Which);
        if(!UGameplayStatics::DoesSaveGameExist(Name,0)) return nullptr;
        return Cast<UERH2TestSave>(UGameplayStatics::LoadGameFromSlot(Name,0));
    }
}
bool AERH2BuildRuntime::SaveIsolatedTest()
{
    if(!IsInGameThread() || (!bEconomyActive && (ERBuildingLayout::HasFurnitureStock(Furniture) || ERBuildingLayout::HasFurnitureStock(Upper.Furniture) || ERBuildingLayout::HasGeneratorCharge(Furniture)))) return false;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying)
        return false;
    if(!IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        (!IsValid(CurrentStructure) && (Layout.FoundationCount()+Layout.EdgeCount()+Layout.RoofCount()!=0))) return false;
    const FString Slot=GetIsolatedSlotName();
    if(Slot.IsEmpty()) return false;
    const FString Map=UGameplayStatics::GetCurrentLevelName(this,true);
    // Never use the main world for test persistence.
    if(!Map.StartsWith(TEXT("ER_H2Test_")) || !ERBuildingLayout::ValidateDockWater(Furniture,DockWater)) return false;
    TStrongObjectPtr<UERH2TestSave> SaveRef(Cast<UERH2TestSave>(UGameplayStatics::CreateSaveGameObject(UERH2TestSave::StaticClass())));
    auto* Save=SaveRef.Get();
    if(!IsValid(Save) || !Save->Encode(Layout.Capture()) || (bEconomyActive && !Save->EncodeWallet(Wallet)) || !Save->EncodeDoors(Layout.Capture(),ClosedDoors) ||
        !Save->EncodeUpgrades(Layout.Capture(),Upgrades) || !Save->EncodeFurniture(Layout.Capture(),Furniture) || !Save->EncodeUpper(Layout.Capture(),Furniture,Upper) || !Save->EncodeUtilityNetwork(Layout.Capture(),UtilityNetwork) || !Save->EncodeClaims(Layout.Capture(),Claims)) return false;
    Save->MapName=Map;
    Save->Grid=FixedGrid;
    if(!bEconomyActive) return UGameplayStatics::SaveGameToSlot(Save,Slot,0);
    using namespace ERBuildingLayout;
    // Keep a strong reference to the first read while loading the second.
    TStrongObjectPtr<UERH2TestSave> A(ReadCheckpoint(Slot,ECheckpoint::A));
    TStrongObjectPtr<UERH2TestSave> B(ReadCheckpoint(Slot,ECheckpoint::B));
    if((A.IsValid() && !SameTestLocation(A.Get(),Map,FixedGrid)) ||
        (B.IsValid() && !SameTestLocation(B.Get(),Map,FixedGrid))) return false;
    const auto Plan=PlanCheckpoint(ValidEconomyGeneration(A.Get(),Map,FixedGrid,UtilityNetwork.Explicit,UtilityNetwork.Separate,Claims.Enabled),
        ValidEconomyGeneration(B.Get(),Map,FixedGrid,UtilityNetwork.Explicit,UtilityNetwork.Separate,Claims.Enabled));
    if(Plan.NextGeneration<=0) return false;
    Save->SaveGeneration=Plan.NextGeneration;
    if(!UGameplayStatics::SaveGameToSlot(Save,CheckpointSlot(Slot,Plan.Write),0)) return false;
    const auto* Verified=ReadCheckpoint(Slot,Plan.Write);
    return ValidEconomyGeneration(Verified,Map,FixedGrid,UtilityNetwork.Explicit,UtilityNetwork.Separate,Claims.Enabled)==Plan.NextGeneration;
}

bool AERH2BuildRuntime::LoadIsolatedTest()
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || (!bEconomyActive && (HasFurnitureStock(Furniture) || HasFurnitureStock(Upper.Furniture) || HasGeneratorCharge(Furniture)))) return false;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying) return false;
    UWorld* World=GetWorld();
    if(!IsValid(World) || !World->IsGameWorld()) return false;
    const FString Slot=GetIsolatedSlotName();
    const FString Map=UGameplayStatics::GetCurrentLevelName(this,true);
    if(Slot.IsEmpty() || !Map.StartsWith(TEXT("ER_H2Test_"))) return false;
    TGuardValue<bool> Applying(bApplying,true);
    TStrongObjectPtr<UERH2TestSave> Selected;
    if(bEconomyActive)
    {
        TStrongObjectPtr<UERH2TestSave> A(ReadCheckpoint(Slot,ECheckpoint::A));
        TStrongObjectPtr<UERH2TestSave> B(ReadCheckpoint(Slot,ECheckpoint::B));
        const auto Plan=PlanCheckpoint(ValidEconomyGeneration(A.Get(),Map,FixedGrid,UtilityNetwork.Explicit,UtilityNetwork.Separate,Claims.Enabled),
            ValidEconomyGeneration(B.Get(),Map,FixedGrid,UtilityNetwork.Explicit,UtilityNetwork.Separate,Claims.Enabled));
        if(Plan.Read==ECheckpoint::None) return false;
        Selected.Reset(Plan.Read==ECheckpoint::A?A.Get():B.Get());
    }
    else Selected.Reset(Cast<UERH2TestSave>(UGameplayStatics::LoadGameFromSlot(Slot,0)));
    auto* Save=Selected.Get();
    if(!IsValid(Save) || Save->MapName!=Map || !Save->Grid.Equals(FixedGrid,0.01)) return false;
    FTestWallet CandidateWallet;
    if(Save->bHasTestWallet!=bEconomyActive || (bEconomyActive && !Save->DecodeWallet(CandidateWallet))) return false;
    FOccupancySnapshot Snapshot;
    FClosedDoors CandidateDoors;
    FUpgradeState CandidateUpgrades;
    FFurnishings CandidateFurniture;
    FUpperStorey CandidateUpper;
    FUtilityNetwork CandidateNetwork;
    FClaims CandidateClaims;
    if(!Save->Decode(Snapshot) || !Save->DecodeDoors(Snapshot,CandidateDoors) ||
        !Save->DecodeUpgrades(Snapshot,CandidateUpgrades) || !Save->DecodeFurniture(Snapshot,CandidateFurniture) || !Save->DecodeUpper(Snapshot,CandidateFurniture,CandidateUpper) ||
        !Save->DecodeUtilityNetwork(Snapshot,CandidateNetwork) || CandidateNetwork.Explicit!=UtilityNetwork.Explicit || CandidateNetwork.Separate!=UtilityNetwork.Separate || !Save->DecodeClaims(Snapshot,CandidateClaims) || CandidateClaims.Enabled!=Claims.Enabled) return false;
    if(!ValidateDockWater(CandidateFurniture,DockWater)) return false;
    for(const auto& P:CandidateFurniture)
    {
        std::vector<ERBuildingLayout::FBox> Boxes;
        if(!TryFurnitureGeometry(P.first,P.second.Kind,Boxes)) return false;
        for(const auto& Box:Boxes) if(!DoorPanelClear(World,FixedGrid,CurrentStructure.Get(),Box)) return false;
    }
    std::vector<ERBuildingLayout::FBox> Panels;
    if(!TryDoorGeometry(Snapshot,CandidateDoors,Panels)) return false;
    for(const auto& Box:Panels) if(!DoorPanelClear(World,FixedGrid,CurrentStructure.Get(),Box)) return false;
    FOccupancy Candidate;
    if(!PrepareIsolatedRestore(Snapshot,[&](const FBuildRequest& R)
        {return ERH2WorldQueryBridge::GatherPlacementEvidence(World,FixedGrid,R,CurrentStructure.Get());},
        Candidate)) return false;
    FOccupancy UpperVirtual;
    if(!TryMakeUpperLayout(Candidate.Capture(),CandidateFurniture,CandidateUpper,UpperVirtual)) return false;
    std::vector<ERBuildingLayout::FBox> UpperPanels;
    if(!TryDoorGeometry(UpperVirtual.Capture(),CandidateUpper.ClosedDoors,UpperPanels)) return false;
    for(const auto& Box:UpperPanels) if(!DoorPanelClear(World,GetUpperGrid(),CurrentStructure.Get(),Box)) return false;
    std::vector<FBuildRequest> UpperRequests;
    if(!TryMakeRestoreRequests(UpperVirtual.Capture(),UpperRequests)) return false;
    FUpperStorey VerifiedUpper;
    for(const auto& R:UpperRequests)
    {
        if(R.Part==EBuildPart::Foundation) continue;
        FUpperStorey Next;
        const auto E=ERH2WorldQueryBridge::GatherPlacementEvidence(World,GetUpperGrid(),R,CurrentStructure.Get());
        if(PrepareUpperBuild(Candidate.Capture(),CandidateFurniture,VerifiedUpper,R,MAX_int32,E,Next).Status!=ETransactionStatus::Success) return false;
        VerifiedUpper=std::move(Next);
    }
    for(const auto& P:CandidateUpper.Furniture)
    {
        std::vector<ERBuildingLayout::FBox> Parts;
        if(!TryFurnitureGeometry(P.first,P.second.Kind,Parts)) return false;
        for(const auto& B:Parts) if(!DoorPanelClear(World,GetUpperGrid(),CurrentStructure.Get(),B)) return false;
    }
    auto* Staged=StageCandidate(Candidate.Capture(),CandidateDoors,CandidateUpgrades,CandidateFurniture,bTestSunlight,CandidateUpper,&CandidateNetwork);
    if(!IsValid(Staged)) return false;
    Layout=std::move(Candidate);
    ClosedDoors.swap(CandidateDoors);
    Upgrades.swap(CandidateUpgrades);
    Furniture.swap(CandidateFurniture);
    Upper=std::move(CandidateUpper);
    UtilityNetwork=std::move(CandidateNetwork);
    Claims=std::move(CandidateClaims);
    if(bEconomyActive) Wallet=CandidateWallet;
    PublishCandidate(Staged);
    return true;
}

AERH2PhysicalStructure* AERH2BuildRuntime::StageCandidate(const ERBuildingLayout::FOccupancySnapshot& Snapshot,
    const ERBuildingLayout::FClosedDoors& Doors,const ERBuildingLayout::FUpgradeState& Tiers,
    const ERBuildingLayout::FFurnishings& FurnitureState,bool bSunlight,const ERBuildingLayout::FUpperStorey& UpperState,const ERBuildingLayout::FUtilityNetwork* NetworkOverride)
{
    UWorld* World=GetWorld();
    if(!IsValid(World) || !ERBuildingLayout::ValidateDockWater(FurnitureState,DockWater)) return nullptr;
    FActorSpawnParameters Params;
    Params.Owner=this;
    Params.ObjectFlags|=RF_Transient;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Staged=World->SpawnActor<AERH2PhysicalStructure>(AERH2PhysicalStructure::StaticClass(),FixedGrid,Params);
    if(!IsValid(Staged)) return nullptr;
    Staged->ConfigureMaterials(WoodMaterial.Get(),StoneMaterial.Get(),MetalMaterial.Get(),GreenhouseCoverMaterial.Get());
    Staged->ConfigureVisualDetails(bShowArchitecturalDetails,WoodDetailMaterial.Get(),StoneDetailMaterial.Get(),MetalDetailMaterial.Get());
    if(!Staged->StageSnapshot(Snapshot,Doors,Tiers,FurnitureState,bSunlight,UpperState,NetworkOverride?*NetworkOverride:UtilityNetwork))
    {
        Staged->Deactivate();Staged->Destroy();return nullptr;
    }
    return Staged;
}

void AERH2BuildRuntime::PublishCandidate(AERH2PhysicalStructure* Staged)
{
    auto* Old=CurrentStructure.Get();
    if(IsValid(Old)) Old->Deactivate();
    CurrentStructure=Staged;
    Staged->PublishStaged();
    if(IsValid(Old)) Old->Destroy();
}

ERBuildingLayout::FUpgradeOutcome AERH2BuildRuntime::TryUpgrade(
    const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory,bool bUpper)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")))
        return {};
    if(!CanEditClaimBuild(Claims,Request,TestOwner)) return {};
    TGuardValue<bool> Applying(bApplying,true);
    const auto Snapshot=Layout.Capture();
    AERH2PhysicalStructure* Staged=nullptr;
    if(bUpper)
        return CommitUpperUpgrade(Snapshot,Furniture,Upper,Request,
            GetBuildResource(EStoredResource::Stone,Inventory),GetBuildResource(EStoredResource::Metal,Inventory),
            [&](const FUpperStorey& Candidate)
            {Staged=StageCandidate(Snapshot,ClosedDoors,Upgrades,Furniture,bTestSunlight,Candidate);return IsValid(Staged);},
            [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
            [&](EBuildTier Tier,int Cost){return DebitBuildResource(Tier==EBuildTier::Stone?EStoredResource::Stone:EStoredResource::Metal,Cost,Inventory);},
            [&](){PublishCandidate(Staged);});
    return CommitStagedUpgrade(Snapshot,Upgrades,Request,
        GetBuildResource(EStoredResource::Stone,Inventory),GetBuildResource(EStoredResource::Metal,Inventory),
        [&](const FUpgradeState& Candidate)
        {
            Staged=StageCandidate(Snapshot,ClosedDoors,Candidate,Furniture,bTestSunlight,Upper);
            return IsValid(Staged);
        },
        [&]()
        {
            if(IsValid(Staged)) {Staged->Deactivate();Staged->Destroy();}
        },
        [&](EBuildTier Tier,int Cost){return DebitBuildResource(Tier==EBuildTier::Stone?EStoredResource::Stone:EStoredResource::Metal,Cost,Inventory);},
        [&](){PublishCandidate(Staged);});
}

ERBuildingLayout::FFurnishOutcome AERH2BuildRuntime::TryFurnish(const ERBuildingLayout::FFurnishRequest& Request,
    UERInventoryComponent* Inventory,bool bUpper)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return {};
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return {};
    TGuardValue<bool> Applying(bApplying,true);
    const auto S=Layout.Capture();
    AERH2PhysicalStructure* Staged=nullptr;
    if(bUpper)
        return CommitUpperFurnish(S,Furniture,Upper,Request,GetBuildResource(EStoredResource::Wood,Inventory),
            [&](const ERBuildingLayout::FBox& B){return DoorPanelClear(GetWorld(),GetUpperGrid(),CurrentStructure.Get(),B);},
            [&](const FUpperStorey& C){Staged=StageCandidate(S,ClosedDoors,Upgrades,Furniture,bTestSunlight,C);return IsValid(Staged);},
            [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
            [&](int N){return DebitBuildResource(EStoredResource::Wood,N,Inventory);},
            [&](){PublishCandidate(Staged);});
    return CommitFurnish(S,Furniture,Request,GetBuildResource(EStoredResource::Wood,Inventory),
        [&](const ERBuildingLayout::FBox& Box){return DoorPanelClear(GetWorld(),FixedGrid,CurrentStructure.Get(),Box);},
        [&](const FFurnishings& Candidate)
        {
            if(S.Foundations.size()+S.Edges.size()+S.Roofs.size()+Candidate.size()+Upper.Count()>MaxIsolatedSavePieces) return false;
            Staged=StageCandidate(S,ClosedDoors,Upgrades,Candidate,bTestSunlight,Upper);
            return IsValid(Staged);
        },
        [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
        [&](int Amount){return DebitBuildResource(EStoredResource::Wood,Amount,Inventory);},
        [&](){PublishCandidate(Staged);},DockWater);
}

ERBuildingLayout::EStorageStatus AERH2BuildRuntime::TryStorage(const ERBuildingLayout::FFurnishRequest& Request,
    ERBuildingLayout::EStoredResource Resource,int Amount,bool Deposit,UERInventoryComponent* Inventory,bool bUpper)
{
    using namespace ERBuildingLayout;
    FCell Cell;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")) ||
        Request.Kind!=EFurniture::Chest || !TryResolveFurniture(Request,Cell)) return EStorageStatus::Invalid;
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return EStorageStatus::Invalid;
    TGuardValue<bool> Applying(bApplying,true);
    auto& Storage=bUpper?Upper.Furniture:Furniture;
    if(bEconomyActive) return TransferTestWallet(Storage,Wallet,Cell,Resource,Amount,Deposit);
    return TransferStorage(Storage,Cell,Resource,Amount,Deposit,[&](EStoredResource Item,int N,bool In)
        {return ERH2InventoryBridge::TryTransferStorage(Inventory,Item,N,In);});
}

int32 AERH2BuildRuntime::GetChestStock(const ERBuildingLayout::FFurnishRequest& Request,
    ERBuildingLayout::EStoredResource Resource,bool bUpper) const
{
    using namespace ERBuildingLayout;
    FCell Cell;
    const auto I=static_cast<std::size_t>(Resource);
    if(!IsInGameThread() || I>=3 || Request.Kind!=EFurniture::Chest || !TryResolveFurniture(Request,Cell)) return 0;
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return 0;
    const auto& Storage=bUpper?Upper.Furniture:Furniture;
    const auto It=Storage.find(Cell);
    return It==Storage.end() || It->second.Kind!=EFurniture::Chest?0:It->second.Stock[I];
}

bool AERH2BuildRuntime::OwnsStructure(const AActor* Actor) const
{
    return IsValid(CurrentStructure) && Actor==CurrentStructure.Get();
}

ERBuildingLayout::FFurnishOutcome AERH2BuildRuntime::PreviewFurnish(const ERBuildingLayout::FFurnishRequest& Request,
    UERInventoryComponent* Inventory,bool bUpper) const
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return {};
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return {};
    if(bUpper)
    {
        FUpperStorey Candidate;
        return PrepareUpperFurnish(Layout.Capture(),Furniture,Upper,Request,GetBuildResource(EStoredResource::Wood,Inventory),
            [&](const ERBuildingLayout::FBox& B){return DoorPanelClear(GetWorld(),GetUpperGrid(),CurrentStructure.Get(),B);},Candidate);
    }
    FFurnishings Candidate;
    auto Result=PrepareFurnish(Layout.Capture(),Furniture,Request,GetBuildResource(EStoredResource::Wood,Inventory),
        [&](const ERBuildingLayout::FBox& Box){return DoorPanelClear(GetWorld(),FixedGrid,CurrentStructure.Get(),Box);},Candidate,DockWater);
    if(Result.Status==EFurnishStatus::Success && Layout.FoundationCount()+Layout.EdgeCount()+Layout.RoofCount()+Candidate.size()+Upper.Count()>MaxIsolatedSavePieces)
        Result.Status=EFurnishStatus::StageRejected;
    FOccupancy UpperCheck;
    if(Result.Status==EFurnishStatus::Success && !TryMakeUpperLayout(Layout.Capture(),Candidate,Upper,UpperCheck))
        Result.Status=EFurnishStatus::StageRejected;
    return Result;
}

int32 AERH2BuildRuntime::GetDockCount() const
{
    int32 Count=0;
    for(const auto& P:Furniture) if(ERBuildingLayout::IsDock(P.second.Kind)) ++Count;
    return Count;
}

bool AERH2BuildRuntime::GetUtilityGroups(std::vector<ERBuildingLayout::FUtilityGroup>& Out) const
{
    return IsInGameThread() && ERBuildingLayout::TryAnalyzeUtilities(Layout.Capture(),Furniture,bTestSunlight,Out,UtilityNetwork);
}
ERBuildingLayout::EUtilityLinkStatus AERH2BuildRuntime::TryUtilityLink(
    const ERBuildingLayout::FBuildRequest& Request,UERInventoryComponent* Inventory,ERBuildingLayout::EUtilityChannel Channel)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return EUtilityLinkStatus::Invalid;
    if(!CanEditClaimBuild(Claims,Request,TestOwner)) return EUtilityLinkStatus::Invalid;
    TGuardValue<bool> Applying(bApplying,true);
    const auto S=Layout.Capture();
    AERH2PhysicalStructure* Staged=nullptr;
    return CommitUtilityLink(S,UtilityNetwork,Request,GetBuildResource(EStoredResource::Wood,Inventory),
        [&](const FUtilityNetwork& C){Staged=StageCandidate(S,ClosedDoors,Upgrades,Furniture,bTestSunlight,Upper,&C);return IsValid(Staged);},
        [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
        [&](int N){return DebitBuildResource(EStoredResource::Wood,N,Inventory);},
        [&](){PublishCandidate(Staged);},Channel);
}

bool AERH2BuildRuntime::ToggleTestSunlight()
{
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return false;
    TGuardValue<bool> Applying(bApplying,true);
    auto* Staged=StageCandidate(Layout.Capture(),ClosedDoors,Upgrades,Furniture,!bTestSunlight,Upper);
    if(!IsValid(Staged)) return false;
    bTestSunlight=!bTestSunlight;
    PublishCandidate(Staged);
    return true;
}

ERBuildingLayout::EGeneratorStatus AERH2BuildRuntime::ChargeTestGenerator(
    const ERBuildingLayout::FFurnishRequest& Request,UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    FCell Cell;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")) ||
        Request.Kind!=EFurniture::Generator || !TryResolveFurniture(Request,Cell)) return EGeneratorStatus::Invalid;
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return EGeneratorStatus::Invalid;
    TGuardValue<bool> Applying(bApplying,true);
    const auto S=Layout.Capture();
    AERH2PhysicalStructure* Staged=nullptr;
    return CommitGeneratorCharge(S,Furniture,Cell,GetBuildResource(EStoredResource::Wood,Inventory),
        [&](const FFurnishings& Candidate){Staged=StageCandidate(S,ClosedDoors,Upgrades,Candidate,bTestSunlight,Upper);return IsValid(Staged);},
        [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
        [&](int N){return DebitBuildResource(EStoredResource::Wood,N,Inventory);},
        [&](){PublishCandidate(Staged);});
}

bool AERH2BuildRuntime::AdvanceTestPower(ERBuildingLayout::FPowerStep& Out)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return false;
    TGuardValue<bool> Applying(bApplying,true);
    const auto S=Layout.Capture();
    FFurnishings Candidate;
    FPowerStep Step;
    if(!PreparePowerStep(S,Furniture,bTestSunlight,Candidate,Step,UtilityNetwork)) return false;
    if(Step.ChargeUsed>0)
    {
        auto* Staged=StageCandidate(S,ClosedDoors,Upgrades,Candidate,bTestSunlight,Upper);
        if(!IsValid(Staged)) return false;
        Furniture.swap(Candidate);
        PublishCandidate(Staged);
    }
    Out=Step;return true;
}

bool AERH2BuildRuntime::AdvanceTestWater(bool bRain,ERBuildingLayout::FWaterStep& Out)
{
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return false;
    TGuardValue<bool> Applying(bApplying,true);
    return ERBuildingLayout::TryAdvanceWater(Layout.Capture(),Furniture,bRain,Out,UtilityNetwork,bTestSunlight);
}
bool AERH2BuildRuntime::HarvestTestPlanter(const ERBuildingLayout::FFurnishRequest& Request)
{
    using namespace ERBuildingLayout;
    FCell Cell;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_")) ||
        !IsGrowingFurniture(Request.Kind) || !TryResolveFurniture(Request,Cell)) return false;
    const auto Crop=Furniture.find(Cell);
    if(Crop==Furniture.end() || Crop->second.Kind!=Request.Kind) return false;
    if(!CanEditClaimFurniture(Claims,Request,TestOwner)) return false;
    TGuardValue<bool> Applying(bApplying,true);
    // Virtual test harvest only: layout-only saves must not grant real inventory.
    return TryHarvestPlanter(Furniture,Cell,[](int){return true;});
}

FTransform AERH2BuildRuntime::GetUpperGrid() const
{
    FTransform Grid=FixedGrid;
    Grid.SetLocation(FixedGrid.TransformPosition(FVector(0,0,ERBuildingLayout::UpperStoreyZ)));
    return Grid;
}
ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::TryUpperApply(const ERBuildingLayout::FBuildRequest& R,UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return {};
    if(!CanEditClaimBuild(Claims,R,TestOwner)) return {};
    TGuardValue<bool> Applying(bApplying,true);
    const auto Base=Layout.Capture();
    const auto E=ERH2WorldQueryBridge::GatherPlacementEvidence(GetWorld(),GetUpperGrid(),R,CurrentStructure.Get());
    AERH2PhysicalStructure* Staged=nullptr;
    return CommitUpperBuild(Base,Furniture,Upper,R,GetBuildResource(EStoredResource::Wood,Inventory),E,
        [&](const FUpperStorey& Candidate){Staged=StageCandidate(Base,ClosedDoors,Upgrades,Furniture,bTestSunlight,Candidate);return IsValid(Staged);},
        [&](){if(IsValid(Staged)){Staged->Deactivate();Staged->Destroy();}},
        [&](int N){return DebitBuildResource(EStoredResource::Wood,N,Inventory);},
        [&](){PublishCandidate(Staged);});
}
ERBuildingLayout::FBuildOutcome AERH2BuildRuntime::PreviewUpperApply(const ERBuildingLayout::FBuildRequest& R,UERInventoryComponent* Inventory) const
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread() || !HasActorBegunPlay() || GetNetMode()!=NM_Standalone || bApplying ||
        !IsValid(CurrentStructure) || !IsValid(Inventory) || Inventory->GetWorld()!=GetWorld() ||
        Inventory->IsInventoryOpen() || !IsValid(GetWorld()) || !GetWorld()->IsGameWorld() ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return {};
    if(!CanEditClaimBuild(Claims,R,TestOwner)) return {};
    FUpperStorey Candidate;
    const auto E=ERH2WorldQueryBridge::GatherPlacementEvidence(GetWorld(),GetUpperGrid(),R,CurrentStructure.Get());
    return PrepareUpperBuild(Layout.Capture(),Furniture,Upper,R,GetBuildResource(EStoredResource::Wood,Inventory),E,Candidate);
}

int32 AERH2BuildRuntime::GetBuildResource(ERBuildingLayout::EStoredResource Resource,UERInventoryComponent* Inventory) const
{
    using namespace ERBuildingLayout;
    if(!IsInGameThread()) return 0;
    if(bEconomyActive) return Wallet.Count(Resource);
    if(!IsValid(Inventory)) return 0;
    switch(Resource)
    {
    case EStoredResource::Wood: return Inventory->GetItemCount(FName(TEXT("Wood")));
    case EStoredResource::Stone: return Inventory->GetItemCount(FName(TEXT("Stone")));
    case EStoredResource::Metal: return Inventory->GetItemCount(FName(TEXT("Metal")));
    }
    return 0;
}
bool AERH2BuildRuntime::DebitBuildResource(ERBuildingLayout::EStoredResource Resource,int Amount,UERInventoryComponent* Inventory)
{
    using namespace ERBuildingLayout;
    if(bEconomyActive) return Wallet.Change(Resource,Amount,true);
    switch(Resource)
    {
    case EStoredResource::Wood:return ERH2InventoryBridge::TryDebitWood(Inventory,Amount);
    case EStoredResource::Stone:return ERH2InventoryBridge::TryDebitUpgrade(Inventory,EBuildTier::Stone,Amount);
    case EStoredResource::Metal:return ERH2InventoryBridge::TryDebitUpgrade(Inventory,EBuildTier::Metal,Amount);
    }
    return false;
}

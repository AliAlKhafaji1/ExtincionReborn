#include "Components/PointLightComponent.h"
#include "TimerManager.h"
#include "ERInventoryComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Engine/Engine.h"
#include "Components/StaticMeshComponent.h"
#include "ERCharacter.h"
#include "Misc/PackageName.h"

bool UERInventoryComponent::StationAvailable(FName Id) const
{
    if (!HasItem(Id)) return false;
    const auto* Placed=Deployed.Find(Id);
    return !Placed || !Placed->IsValid() || (GetOwner() &&
        FVector::DistSquared(GetOwner()->GetActorLocation(),Placed->Get()->GetActorLocation())<=350.f*350.f);
}

#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"

void UERInventoryComponent::ClearChests()
{
    for (auto& C:Chests) if (C.Actor.IsValid()) C.Actor->Destroy();
    Chests.Reset();
    OpenChest=StorageIndex=INDEX_NONE;
}

static AStaticMeshActor* SpawnStation(AActor* Owner,UStaticMesh* Model,const FVector& Location,const FRotator& Rotation)
{
    FActorSpawnParameters Args;
    Args.Owner=Owner;
    Args.ObjectFlags|=RF_Transient;
    Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* A=Owner->GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),Location,Rotation,Args);
    if (!A) return nullptr;
    auto* Part=A->GetStaticMeshComponent();
    Part->SetMobility(EComponentMobility::Movable);
    if (!Part->SetStaticMesh(Model)) { A->Destroy(); return nullptr; }
    Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    if (Model->GetFName()==TEXT("SM_Campfire"))
    {
        auto* Light=NewObject<UPointLightComponent>(A);
        Light->SetupAttachment(Part);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(1.f,.31f,.065f));
        Light->SetAttenuationRadius(480.f);
        Light->SetWorldLocation(Part->Bounds.Origin+FVector(0,0,45));
        Light->SetIntensity(950.f);
        Light->RegisterComponent();
        FTimerHandle Flicker;
        A->GetWorldTimerManager().SetTimer(Flicker,FTimerDelegate::CreateWeakLambda(Light,[Light](){
            const float T=Light->GetWorld()->GetTimeSeconds();
            Light->SetIntensity(950.f+190.f*FMath::PerlinNoise1D(T*6.f)+85.f*FMath::Sin(T*11.f));
        }),.05f,true);
    }
    return A;
}

static UStaticMesh* StationModel(FName Id)
{
    const FString Name=TEXT("SM_")+Id.ToString();
    const FString Path=TEXT("/Game/ExtinctionReborn/Equipment/")+Name;
    auto* Mesh=FPackageName::DoesPackageExist(Path)?LoadObject<UStaticMesh>(nullptr,*(Path+TEXT(".")+Name)):nullptr;
    return Mesh && Mesh->GetBodySetup() && Mesh->GetBodySetup()->AggGeom.GetElementCount()>0 ? Mesh : nullptr;
}

bool UERInventoryComponent::StageStations(const TMap<FName,FTransform>& Poses,TMap<FName,TWeakObjectPtr<AActor>>& Pending)
{
    if (!Pending.IsEmpty() || !GetOwner() || !GetWorld()) return false;
    for (const auto& Pair:Poses)
    {
        auto* Model=StationModel(Pair.Key);
        auto* Actor=Model?SpawnStation(GetOwner(),Model,Pair.Value.GetLocation(),FRotator(0,Pair.Value.Rotator().Yaw,0)):nullptr;
        if (!Actor)
        {
            for (auto& Temp:Pending) if (Temp.Value.IsValid()) Temp.Value->Destroy();
            Pending.Reset();
            return false;
        }
        Pending.Add(Pair.Key,Actor);
    }
    return true;
}

bool UERInventoryComponent::StageChests(TArray<FERPlacedChest>& Records)
{
    if (Records.IsEmpty()) return true;
    auto* Model=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ExtinctionReborn/Equipment/SM_StorageChest.SM_StorageChest"));
    if (!Model || !GetOwner() || !GetWorld()) return false;
    for (auto& C:Records) C.Actor.Reset();
    for (auto& C:Records)
    {
        C.Actor=SpawnStation(GetOwner(),Model,C.Location,FRotator(0,C.Yaw,0));
        if (!C.Actor.IsValid())
        {
            for (auto& Temp:Records) if (Temp.Actor.IsValid()) Temp.Actor->Destroy();
            return false;
        }
    }
    return true;
}

int32 UERInventoryComponent::AimChest() const
{
    const APawn* P=Cast<APawn>(GetOwner());
    if (!P || !GetWorld() || Chests.IsEmpty()) return INDEX_NONE;
    const FVector Eye=P->GetPawnViewLocation();
    const FVector End=Eye+P->GetControlRotation().Vector()*400;
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(ERChest),false,P))) return INDEX_NONE;
    return Chests.IndexOfByPredicate([&](const FERPlacedChest& C){
        return C.Actor.IsValid() && C.Actor.Get()==Hit.GetActor() && FVector::DistSquared(P->GetActorLocation(),C.Location)<=350.f*350.f;
    });
}

TArray<FERInventoryItem>* UERInventoryComponent::Storage()
{
    if (OpenChest==INDEX_NONE) return StationAvailable(TEXT("StorageChest")) ? &Stored : nullptr;
    if (!Chests.IsValidIndex(OpenChest) || !GetOwner()) return nullptr;
    auto& C=Chests[OpenChest];
    return C.Actor.IsValid() && FVector::DistSquared(GetOwner()->GetActorLocation(),C.Location)<=350.f*350.f ? &C.Items : nullptr;
}

void UERInventoryComponent::CycleStorage()
{
    auto* Items=Storage();
    if (Items && !Items->IsEmpty()) StorageIndex=Items->IsValidIndex(StorageIndex) ? (StorageIndex+1)%Items->Num() : 0;
}

void UERInventoryComponent::PackStations()
{
    ClearChests();
    for (auto& Pair : Deployed)
        if (AActor* Station=Pair.Value.Get())
            if (Station->GetOwner()==GetOwner()) Station->Destroy();
    Deployed.Reset();
}

void AERCharacter::DeployStation()
{
    auto* Bag=InventoryComponent.Get();
    if (!Bag || IsInventoryOpen() || !HasAuthority()) return;
    const FName Id=Bag->GetHotbarItemID(Bag->ActiveHotbarIndex);
    auto Notify=[](const FString& S){if (GEngine) GEngine->AddOnScreenDebugMessage(91027,3.f,FColor::White,S);};
    const int32 Target=Bag->AimChest();
    if (Bag->Chests.IsValidIndex(Target))
    {
        auto& C=Bag->Chests[Target];
        if (!C.Items.IsEmpty()) return Notify(TEXT("Empty the chest first [E]."));
        if (Bag->AddItem(TEXT("StorageChest"),TEXT("Storage Chest"),1,1)!=1)
            return Notify(TEXT("No room to pack chest."));
        C.Actor->Destroy();
        Bag->Chests.RemoveAt(Target);
        Bag->OpenChest=INDEX_NONE;
        return Notify(TEXT("Chest packed."));
    }
    if (Id==TEXT("StorageChest") && Bag->Chests.Num()>=256) return Notify(TEXT("Chest limit reached."));
    if (UERInventoryComponent::CategoryOf(Id)!=TEXT("Stations") || !Bag->HasItem(Id))
        return Notify(TEXT("Select a station in the hotbar."));
    if (AActor* Existing=Bag->Deployed.FindRef(Id).Get())
    {
        if (!Bag->StationAvailable(Id)) return Notify(TEXT("Move closer to pack up."));
        Existing->Destroy();
        Bag->Deployed.Remove(Id);
        return Notify(TEXT("Station packed."));
    }
    UStaticMesh* StationMesh=StationModel(Id);
    if (!StationMesh) return Notify(TEXT("Station model or collision unavailable."));
    const FRotator Facing(0,GetControlRotation().Yaw,0);
    const FRotator Rotation(0,Facing.Yaw-(Id==TEXT("StorageChest") ? 90.f : (Id=="Workbench" || Id=="RepairStation") ? -90.f : Id==TEXT("CookStation") ? 180.f : 0.f),0);
    const FVector Point=GetActorLocation()+Facing.Vector()*220.f;
    FHitResult Floor;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(ERStation),false,this);
    // A zero-width ray can miss exactly on a heightfield triangle edge.
    auto FindSupport=[&](FHitResult& Out,const FVector& From,const FVector& To)
    {
        if (GetWorld()->LineTraceSingleByChannel(Out,From,To,ECC_Visibility,Params)) return true;
        return GetWorld()->SweepSingleByChannel(Out,From,To,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(1.f),Params) && !Out.bStartPenetrating;
    };
    if (!FindSupport(Floor,Point+FVector(0,0,60),Point-FVector(0,0,240)) || Floor.ImpactNormal.Z<.99f || (Cast<AStaticMeshActor>(Floor.GetActor()) && Floor.GetActor()->GetOwner()==this))
        return Notify(TEXT("Find level ground."));
    const auto Bounds=StationMesh->GetBounds();
    const FVector Extent=Bounds.BoxExtent;
    const FVector Centre=Floor.ImpactPoint+FVector(0,0,Extent.Z+1);
    if (Extent.GetMin()<1 || Extent.GetMax()>180 || GetWorld()->OverlapBlockingTestByChannel(
        Centre,Rotation.Quaternion(),ECC_Pawn,FCollisionShape::MakeBox(Extent)))
        return Notify(TEXT("Not enough space."));
    // Check support under all four corners and a clear reach from the player.
    for (int32 X : {-1,1})
        for (int32 Y : {-1,1})
        {
            const FVector Foot=Floor.ImpactPoint+Rotation.RotateVector(FVector(X*Extent.X*.93,Y*Extent.Y*.93,0));
            FHitResult Support;
            if (!FindSupport(Support,Foot+FVector(0,0,6),Foot-FVector(0,0,6))
                || FMath::Abs(Support.ImpactPoint.Z-Floor.ImpactPoint.Z)>2.0 || Support.ImpactNormal.Z<.99)
                return Notify(TEXT("All corners need solid ground."));
        }
    if (GetWorld()->LineTraceTestByChannel(GetPawnViewLocation(),Centre,ECC_Visibility,Params))
        return Notify(TEXT("Placement obstructed."));
    auto* Station=SpawnStation(this,StationMesh,Centre-Rotation.RotateVector(Bounds.Origin),Rotation);
    if (!Station) return;
    if (Id==TEXT("StorageChest"))
    {
        if (!Bag->RemoveItem(Id,1)) { Station->Destroy(); return; }
        auto& C=Bag->Chests.AddDefaulted_GetRef();
        C.Id=FGuid::NewGuid();
        C.Actor=Station;
        C.Location=Station->GetActorLocation();
        C.Yaw=Rotation.Yaw;
        C.Items=MoveTemp(Bag->Stored);
        Bag->StorageIndex=INDEX_NONE;
        return Notify(TEXT("Chest placed. Look at it and press E to open."));
    }
    Bag->Deployed.Add(Id,Station);
    Notify(TEXT("Station deployed. L to pack up."));
}


bool FERInventoryItem::IsTool(FName Id)
{
    static const TSet<FName> Tools={TEXT("StoneAxe"),TEXT("StonePickaxe"),TEXT("MetalAxe"),TEXT("MetalPickaxe"),
        TEXT("Shovel"),TEXT("BuildingHammer"),TEXT("FishingRod"),TEXT("FishingNet"),TEXT("FishingMagnet"),TEXT("Flashlight"),TEXT("Binoculars")};
    return Tools.Contains(Id);
}

int32 FERInventoryItem::Grams(FName Id)
{
    static const TMap<FName,int32> Mass={
        {TEXT("Wood"),100},{TEXT("Stone"),300},{TEXT("Fiber"),15},{TEXT("Water"),500},
        {TEXT("Metal"),350},{TEXT("Iron"),350},{TEXT("Silver"),400},{TEXT("Gold"),500},
        {TEXT("Clay"),260},{TEXT("Sand"),200},{TEXT("Berries"),20},{TEXT("Wool"),50},
        {TEXT("WovenPack"),800},{TEXT("ExpeditionPack"),1300},{TEXT("WoodenPlank"),1000},
        {TEXT("FishingNet"),950},{TEXT("FishingMagnet"),2100},{TEXT("DiveTank"),7500},{TEXT("Campfire"),2400},{TEXT("Workbench"),5000},{TEXT("Furnace"),6000}};
    if (const int32* G=Mass.Find(Id)) return *G;
    return IsTool(Id) ? 1500 : 150;
}

int32 UERInventoryComponent::WeightGrams() const
{
    int64 Sum=0;
    for (const auto& Item:InventorySlots)
        if (!Item.IsEmpty()) Sum+=int64(Item.Quantity)*FERInventoryItem::Grams(Item.ItemID);
    return int32(FMath::Min<int64>(Sum,MAX_int32));
}

int32 UERInventoryComponent::ResolveSlot(int32 Index) const
{
    const FName Id=GetHotbarItemID(Index);
    if (Id.IsNone()) return INDEX_NONE;
    const FGuid Which=BarInstances.IsValidIndex(Index)?BarInstances[Index]:FGuid();
    return InventorySlots.IndexOfByPredicate([Id,Which](const FERInventoryItem& I){
        return !I.IsEmpty() && I.ItemID==Id && (!Which.IsValid() || I.Instance==Which);
    });
}

bool UERInventoryComponent::SplitStack(int32 Index,int32 Amount)
{
    if (!InventorySlots.IsValidIndex(Index) || Amount<=0 || Amount>=InventorySlots[Index].Quantity) return false;
    const int32 Free=InventorySlots.IndexOfByPredicate([](const FERInventoryItem& I){return I.IsEmpty();});
    if (Free==INDEX_NONE) return false;
    InventorySlots[Free]=InventorySlots[Index];
    InventorySlots[Free].Quantity=Amount;
    InventorySlots[Index].Quantity-=Amount;
    return true;
}

void UERInventoryComponent::SortItems(int32 Mode)
{
    InventorySlots.StableSort([Mode](const FERInventoryItem& A,const FERInventoryItem& B){
        if (A.IsEmpty() || B.IsEmpty()) return !A.IsEmpty() && B.IsEmpty();
        if (Mode==1) return int64(A.Quantity)*FERInventoryItem::Grams(A.ItemID)>int64(B.Quantity)*FERInventoryItem::Grams(B.ItemID);
        if (Mode==2) return A.Quantity>B.Quantity;
        return A.ItemName.Compare(B.ItemName,ESearchCase::IgnoreCase)<0;
    });
}

FName UERInventoryComponent::WearSlot(FName Id)
{
    static const TMap<FName,FName> Slots={
        {TEXT("WovenPack"),TEXT("Back")},{TEXT("ExpeditionPack"),TEXT("Back")},
        {TEXT("TrailBoots"),TEXT("Feet")},{TEXT("WoolHat"),TEXT("Head")},
        {TEXT("Shirt"),TEXT("Torso")},{TEXT("WinterCoat"),TEXT("Outer")},
        {TEXT("Raincoat"),TEXT("Outer")},{TEXT("Trousers"),TEXT("Legs")},
        {TEXT("Gloves"),TEXT("Hands")},{TEXT("DiveMask"),TEXT("Face")},{TEXT("DiveTank"),TEXT("Air")}};
    return Slots.FindRef(Id);
}

FName UERInventoryComponent::CategoryOf(FName Id)
{
    if (FERInventoryItem::IsTool(Id)) return TEXT("Tools");
    if (!WearSlot(Id).IsNone()) return TEXT("Gear");
    if (Id==TEXT("Water") || Id==TEXT("Berries") || Id==TEXT("Fish") || Id==TEXT("CookedFish") || Id=="RawMeat" || Id=="CookedMeat") return TEXT("Food");
    if (Id==TEXT("Workbench") || Id==TEXT("Furnace") || Id==TEXT("CookStation") ||
        Id==TEXT("Campfire") || Id==TEXT("RepairStation") || Id==TEXT("StorageChest")) return TEXT("Stations");
    return TEXT("Materials");
}

TArray<int32> UERInventoryComponent::FindItems(const FString& Search,FName Category) const
{
    TArray<int32> Matches;
    for (int32 I=0; I<InventorySlots.Num(); ++I)
    {
        const auto& Item=InventorySlots[I];
        if (!Item.IsEmpty() && (Category.IsNone() || CategoryOf(Item.ItemID)==Category) &&
            (Search.IsEmpty() || Item.ItemName.Contains(Search) || Item.ItemID.ToString().Contains(Search))) Matches.Add(I);
    }
    return Matches;
}

int32 UERInventoryComponent::ColdProtection() const
{
    int32 Total=bBoots ? 8 : 0;
    for (const auto& Pair:Clothing)
        Total+=Pair.Value==TEXT("WinterCoat") ? 35 : Pair.Value==TEXT("DiveMask") ? 0 : 7;
    return Total;
}

int32 UERInventoryComponent::RainProtection() const
{
    return (Clothing.FindRef(TEXT("Outer"))==TEXT("Raincoat") ? 70 : 0)+(bBoots ? 10 : 0);
}

bool UERInventoryComponent::WearTool(FName Expected,int32 Loss)
{
    const int32 I=SelectedToolSlot();
    if (I==INDEX_NONE || Loss<=0 || InventorySlots[I].ItemID!=Expected || InventorySlots[I].Durability<=0) return false;
    InventorySlots[I].Durability=FMath::Max(0,InventorySlots[I].Durability-Loss);
    if (!InventorySlots[I].Durability)
    {
        InventorySlots[I]=FERInventoryItem();
        ClearHotbarSlot(ActiveHotbarIndex);
        RefreshHotbar();
    }
    return true;
}

bool UERInventoryComponent::StoreStack(int32 Index)
{
    auto* Items=Storage();
    if (!Items || Items->Num()>=24 || !InventorySlots.IsValidIndex(Index) ||
        InventorySlots[Index].IsEmpty() || InventorySlots[Index].ItemID==TEXT("StorageChest") || StationLocked(InventorySlots[Index].ItemID)) return false;
    Items->Add(InventorySlots[Index]);
    StorageIndex=Items->Num()-1;
    InventorySlots[Index]=FERInventoryItem();
    RefreshHotbar();
    return true;
}
bool UERInventoryComponent::WithdrawLast(FString* Error)
{
    if (Error) Error->Reset();
    auto Fail=[Error](const TCHAR* Message)
    {
        if (Error) *Error=Message;
        return false;
    };
    auto* Items=Storage();
    if (!Items) return Fail(TEXT("Open a chest first"));
    if (Items->IsEmpty()) return Fail(TEXT("Chest is empty"));
    if (!Items->IsValidIndex(StorageIndex)) StorageIndex=Items->Num()-1;
    const auto& V=(*Items)[StorageIndex];
    if (WeightGrams()+int64(V.Quantity)*FERInventoryItem::Grams(V.ItemID)>CapacityGrams())
        return Fail(TEXT("Carry weight limit"));

    // Work on a copy so a stack that does not fit remains entirely in the chest.
    auto Candidate=InventorySlots;
    int32 Left=V.Quantity;
    if (!V.Instance.IsValid() && V.MaxStack>1 && !V.IsGatheringTool())
    {
        for (auto& Dest:Candidate)
        {
            if (Dest.ItemID!=V.ItemID || Dest.Instance.IsValid() || Dest.Durability!=V.Durability ||
                Dest.MaxStack<=Dest.Quantity) continue;
            const int32 Count=FMath::Min(Left,Dest.MaxStack-Dest.Quantity);
            Dest.Quantity+=Count;
            Left-=Count;
            if (!Left) break;
        }
    }
    if (Left>0)
    {
        auto* Free=Candidate.FindByPredicate([](const FERInventoryItem& I){return I.IsEmpty();});
        if (!Free) return Fail(TEXT("Not enough space for this stack"));
        *Free=V;
        Free->Quantity=Left;
    }
    InventorySlots=MoveTemp(Candidate);
    RefreshHotbar();
    Items->RemoveAt(StorageIndex);
    StorageIndex=FMath::Min(StorageIndex,Items->Num()-1);
    return true;
}

bool UERInventoryComponent::DropStack(int32 Index)
{
    auto* Owner=GetOwner();
    if (!Owner || !Owner->HasAuthority() || !GetWorld() || Ground.Num()>=64 ||
        !InventorySlots.IsValidIndex(Index) || InventorySlots[Index].IsEmpty()) return false;
    if (StationLocked(InventorySlots[Index].ItemID)) return false;
    FHitResult Hit;
    const FVector P=Owner->GetActorLocation();
    if (!GetWorld()->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,220),ECC_Visibility,
        FCollisionQueryParams(SCENE_QUERY_STAT(ERDrop),false,Owner)) || Hit.ImpactNormal.Z<.65f) return false;
    auto& Stack=Ground.AddDefaulted_GetRef();
    Stack.Location=Hit.ImpactPoint;
    Stack.Item=InventorySlots[Index];
    InventorySlots[Index]=FERInventoryItem();
    RefreshHotbar();
    return true;
}

int32 UERInventoryComponent::NearbyIndex() const
{
    if (!GetOwner()) return INDEX_NONE;
    int32 Result=INDEX_NONE;
    double Dist=FMath::Square(210.);
    for (int32 I=0;I<Ground.Num();++I)
    {
        const double D=FVector::DistSquared(Ground[I].Location,GetOwner()->GetActorLocation());
        if (D<=Dist) { Result=I; Dist=D; }
    }
    return Result;
}

bool UERInventoryComponent::PickUpNearby()
{
    const int32 I=NearbyIndex();
    if (I==INDEX_NONE || !GetOwner()->HasAuthority()) return false;
    auto& Item=Ground[I].Item;
    if (Item.IsGatheringTool())
    {
        const int32 Free=InventorySlots.IndexOfByPredicate([](const FERInventoryItem& V){return V.IsEmpty();});
        if (Free==INDEX_NONE || WeightGrams()+FERInventoryItem::Grams(Item.ItemID)>CapacityGrams()) return false;
        InventorySlots[Free]=Item;
    }
    else
    {
        const int32 Added=AddItem(Item.ItemID,Item.ItemName,Item.Quantity,Item.MaxStack);
        if (!Added) return false;
        Item.Quantity-=Added;
        if (Item.Quantity>0) return true;
    }
    Ground.RemoveAt(I);
    return true;
}

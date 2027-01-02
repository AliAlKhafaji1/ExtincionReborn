#include "ERPlayerSave.h"
#include "UnrealClient.h"
#include "Gameplay/SaveSystem/SWSession.h"
#include "ERAquatic.h"
#include "ERCraftingComponent.h"
#include "ERCharacter.h"
#include "ERHUD.h"
#include "ERSurvivalComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

bool UERPlayerSave::ValidFor(const FString& WorldName, int32 BaseSize) const
{
    if (!UERAquaticSubsystem::ValidSnapshot(AquaticState)) return false;
    if (Version != 1 || Map.IsEmpty() || Map != WorldName || Position.ContainsNaN() ||
        View.ContainsNaN() || Position.GetAbsMax() > 5.e6 || XP < 0 || XP > 9900 ||
        BaseSize < 1 || BaseSize > 1000 || Slots.Num() != BaseSize + (bPack ? (bLargePack ? 20 : 10) : 0) ||
        Bar.Num() != 10 || Selected < INDEX_NONE || Selected >= 10 || Health <= 0) return false;
    if ((bLargePack && !bPack) || (!ToolLinks.IsEmpty() && ToolLinks.Num()!=10)) return false;
    for (const auto& Pair:Clothing)
        if (Pair.Key.IsNone() || Pair.Key==TEXT("Back") || Pair.Key==TEXT("Feet") || UERInventoryComponent::WearSlot(Pair.Value)!=Pair.Key) return false;
    TSet<FGuid> Seen;
    for (const auto& Item:Slots)
        if (Item.Instance.IsValid())
        {
            if (Seen.Contains(Item.Instance) || !Item.IsGatheringTool()) return false;
            Seen.Add(Item.Instance);
        }
    for (int32 I=0;I<ToolLinks.Num();++I)
        if (ToolLinks[I].IsValid() && !Slots.ContainsByPredicate([&](const FERInventoryItem& V){return V.Instance==ToolLinks[I] && V.ItemID==Bar[I];})) return false;
    for (float Stat : {Health, Hunger, Thirst, Stamina})
        if (!FMath::IsFinite(Stat) || Stat < 0 || Stat > 100) return false;
    if (Stored.Num()>24 || Ground.Num()>64) return false;
    TArray<FERInventoryItem> Outside=Stored;
    if (StationPoses.Num()>5) return false;
    for (const auto& Pair:StationPoses)
    {
        const FName Id=Pair.Key;
        const FTransform& Pose=Pair.Value;
        if ((Id!="Campfire" && Id!="CookStation" && Id!="Workbench" && Id!="Furnace" && Id!="RepairStation") ||
            !Pose.IsValid() || Pose.GetLocation().GetAbsMax()>5.e6 ||
            !Pose.GetScale3D().Equals(FVector::OneVector) || !Pose.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,0.001) ||
            !Slots.ContainsByPredicate([Id](const FERInventoryItem& V){ return V.ItemID==Id && !V.IsEmpty(); })) return false;
    }
    if (Floors58.Num()>1024 || Crops58.Num()>256) return false;
    for(const auto& F:Floors58)
        if(!F.IsValid() || F.GetLocation().GetAbsMax()>5.e6 || (F.GetScale3D()!=FVector::OneVector && F.GetScale3D()!=FVector(2))) return false;
    for(const auto& C:Crops58)
        if(C.ContainsNaN() || FVector(C).GetAbsMax()>5.e6 || C.W<0 || C.W>90) return false;
    if (Chests.Num()>256) return false;
    for (const auto& Chest:Chests)
    {
        if (!Chest.Id.IsValid() || Seen.Contains(Chest.Id) || Chest.Location.ContainsNaN() ||
            Chest.Location.GetAbsMax()>5.e6 || !FMath::IsFinite(Chest.Yaw) || Chest.Items.Num()>24) return false;
        Seen.Add(Chest.Id);
        for (const auto& V:Chest.Items)
            if (V.ItemID==TEXT("StorageChest")) return false;
        Outside.Append(Chest.Items);
    }
    for (const auto& G:Ground)
    {
        if (G.Location.ContainsNaN() || G.Location.GetAbsMax()>5.e6) return false;
        Outside.Add(G.Item);
    }
    for (const auto& V:Outside)
    {
        if (V.IsEmpty() || V.MaxStack<1 || V.MaxStack>10000 || V.Quantity>V.MaxStack ||
            V.Durability<0 || V.Durability>100 || (V.IsGatheringTool() && V.MaxStack!=1)) return false;
        if (V.Instance.IsValid()) { if (Seen.Contains(V.Instance)) return false; Seen.Add(V.Instance); }
    }
    for (const auto& Item : Slots)
    {
        if (Item.ItemID.IsNone() != (Item.Quantity == 0) || Item.Quantity < 0 ||
            Item.MaxStack < 1 || Item.MaxStack > 10000 || Item.Quantity > Item.MaxStack ||
            Item.Durability < 0 || Item.Durability > 100 ||
            (Item.IsGatheringTool() && Item.MaxStack != 1)) return false;
    }
    return true;
}

UERPlayerSave* UERPlayerSave::Read(const FString& Slot, const FString& WorldName, int32 BaseSize)
{
    if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) return nullptr;
    auto* Save = Cast<UERPlayerSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
    return Save && Save->ValidFor(WorldName, BaseSize) ? Save : nullptr;
}

void AERCharacter::QuickSave() { TransferPlayer(true); }
void AERCharacter::QuickLoad() { TransferPlayer(false); }

bool AERCharacter::TransferPlayer(bool bSaving)
{
    auto* PC = Cast<APlayerController>(GetController());
    auto* Bag = InventoryComponent.Get();
    auto* Stats = SurvivalComponent.Get();
    if (!PC || !IsLocallyControlled() || GetNetMode() != NM_Standalone ||
        IsInventoryOpen() || !Bag || !Stats) return false;
    auto Notify = [PC](const FString& Message, bool bSuccess)
    {
        if (auto* HUD = Cast<AERHUD>(PC->GetHUD())) HUD->AddInteractionWarning(Message);
        UE_LOG(LogTemp, Log, TEXT("ER Player: %s"), *Message);
        return bSuccess;
    };
    const FString MapName = UGameplayStatics::GetCurrentLevelName(this, true);
    FString Slot = TEXT("ER_Player_") + MapName;
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("ERCheckSave")))
    {
        static const FString TestId = FGuid::NewGuid().ToString();
        Slot = TEXT("ER_Test_") + TestId;
    }
#endif
#if WITH_DEV_AUTOMATION_TESTS
    FString Run;
    if (FParse::Value(FCommandLine::Get(),TEXT("ERChestRun="),Run))
    {
        FGuid G;
        if (!FGuid::Parse(Run,G)) return false;
        Slot=TEXT("ER_Test_Restart_")+G.ToString();
    }
#endif
    const FString Backup = Slot + TEXT("_Previous");
    const int32 Base = Bag->InventorySlots.Num() - Bag->PackSlots();
    auto* Session=Cast<USWSession>(GetGameInstance());
    const bool Managed=Session && Session->Active && !Session->Key.IsEmpty();
    auto* Previous = Managed ? USWSession::Read(Session->Key) : UERPlayerSave::Read(Slot, MapName, Base);
    if (bSaving)
    {
        if (!Stats->IsAlive() || !GetCharacterMovement()->IsMovingOnGround())
            return Notify(TEXT("Save while standing on solid ground"), false);
        auto* Save = NewObject<UERPlayerSave>();
        Save->Map = MapName;
        if(auto* Ecology=GetWorld()->GetSubsystem<UERAquaticSubsystem>()) Ecology->Snapshot(Save->AquaticState);
        Save->Position = GetActorLocation();
        Save->View = PC->GetControlRotation();
        Save->Slots = Bag->InventorySlots;
        Save->Stored=Bag->Stored;
        Save->Chests=Bag->Chests; RecordCamp(Save);
        for (const auto& Pair:Bag->Deployed)
            if (Pair.Value.IsValid()) Save->StationPoses.Add(Pair.Key,Pair.Value->GetActorTransform());
        Save->Ground=Bag->Ground;
        Save->Bar = Bag->HotbarSlots;
        Save->ToolLinks=Bag->BarInstances;
        Save->Clothing=Bag->Clothing;
        Save->bLargePack=Bag->bLargePack;
        Save->Selected = Bag->ActiveHotbarIndex;
        Save->bPack = Bag->HasBackpack();
        Save->bBoots = Bag->HasBoots();
        Save->XP = Progression.Experience;
        Save->Training63=Training63;
        Save->Tribe63=Tribe63;
        Save->Camp63=Camp63;
        Save->bCamp63=bCamp63;
        Save->Health = Stats->Health;
        Save->Hunger = Stats->Hunger;
        Save->Thirst = Stats->Thirst;
        Save->Stamina = Stats->Stamina;
        if(Managed){
            if(Session->Restore)return false;
            Session->Capture(Save);
            bool Ok=USWSession::Write(Session->Key,Save);
            if(Ok && !FParse::Param(FCommandLine::Get(),TEXT("NullRHI")))
                FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(USWSession::Path(Session->Key)+TEXT(".png")),false,false);
            return Notify(Ok?TEXT("World saved"):TEXT("Save failed"),Ok);
        }
        if (!Save->ValidFor(MapName, Base) ||
            (Previous && !UGameplayStatics::SaveGameToSlot(Previous, Backup, 0)) ||
            !UGameplayStatics::SaveGameToSlot(Save, Slot, 0))
            return Notify(TEXT("Player save failed"), false);
        return Notify(TEXT("Player saved"), true);
    }
    auto* Save = Previous || Managed ? Previous : UERPlayerSave::Read(Backup, MapName, Base);
    if (!Save) return Notify(TEXT("No valid player save"), false);
    TArray<FERPlacedChest> Pending=Save->Chests;
    if (!Bag->StageChests(Pending)) return Notify(TEXT("Chest restore failed"),false);
    TMap<FName,TWeakObjectPtr<AActor>> NewStations;
    if (!Bag->StageStations(Save->StationPoses,NewStations))
    {
        for (auto& Temp:Pending) if (Temp.Actor.IsValid()) Temp.Actor->Destroy();
        return Notify(TEXT("Station restore failed"),false);
    }
    for (auto& Old:Bag->Deployed) if (Old.Value.IsValid()) Old.Value->SetActorEnableCollision(false);
    for (auto& Old:Bag->Chests) if (Old.Actor.IsValid()) Old.Actor->SetActorEnableCollision(false);
    const FRotator Facing(0,Save->View.Yaw,0);
    const bool AlreadyHere=Managed && GetActorLocation().Equals(Save->Position,2.);
    if(AlreadyHere)SetActorRotation(Facing);
    if (!AlreadyHere && !TeleportTo(Save->Position,Facing)
        && !(Managed && TeleportTo(Save->Position+FVector(0,0,15),Facing)))
    {
        for (auto& Temp:Pending) if (Temp.Actor.IsValid()) Temp.Actor->Destroy();
        for (auto& Old:Bag->Chests) if (Old.Actor.IsValid()) Old.Actor->SetActorEnableCollision(true);
        for (auto& Temp:NewStations) if (Temp.Value.IsValid()) Temp.Value->Destroy();
        for (auto& Old:Bag->Deployed) if (Old.Value.IsValid()) Old.Value->SetActorEnableCollision(true);
        return Notify(TEXT("Saved position blocked"), false);
    }
    if (auto* C=FindComponentByClass<UERCraftingComponent>()) C->CancelJobs();
    StopSprint();
    GetCharacterMovement()->StopMovementImmediately();
    PC->SetControlRotation(Save->View);
    Bag->PackStations();
    Bag->Chests=MoveTemp(Pending); RestoreCamp(Save);
    Bag->Deployed=MoveTemp(NewStations);
    Bag->InventorySlots = Save->Slots;
    for (auto& Item : Bag->InventorySlots)
        if (Item.IsGatheringTool() && Item.Durability==0) Item=FERInventoryItem();
    Bag->Stored=Save->Stored;
    Bag->Ground=Save->Ground;
    Bag->InventorySize = Save->Slots.Num();
    Bag->HotbarSlots = Save->Bar;
    Bag->BarInstances=Save->ToolLinks;
    Bag->Clothing=Save->Clothing;
    Bag->bLargePack=Save->bLargePack;
    for (auto& V:Bag->InventorySlots) if (V.IsGatheringTool() && !V.Instance.IsValid()) V.Instance=FGuid::NewGuid();
    Bag->BarInstances.SetNum(10);
    for (int32 I=0;I<10;++I)
    {
        const int32 SlotIndex=Bag->ResolveSlot(I);
        if (SlotIndex!=INDEX_NONE) Bag->BarInstances[I]=Bag->InventorySlots[SlotIndex].Instance;
    }
    Bag->ActiveHotbarIndex = Save->Selected;
    Bag->RestoreGear(Save->bPack, Save->bBoots);
    Bag->RefreshHotbar();
    Progression.Experience = Save->XP;
    Training63=Save->Training63;
    int32 Budget63=Progression.Level()-1;
    for(int32 I=0;I<3;++I){
        Training63[I]=FMath::Clamp(Training63[I],0,FMath::Min(10,Budget63));
        Budget63-=Training63[I];
    }
    Tribe63=Save->Tribe63.Left(24);
    Camp63=Save->Camp63;
    bCamp63=Save->bCamp63 && !Camp63.ContainsNaN() && !Tribe63.IsEmpty();
    if(auto* Ecology=GetWorld()->GetSubsystem<UERAquaticSubsystem>()) Ecology->Restore(Save->AquaticState);
    if(Managed)Session->Apply(Save);
    Stats->Health = Save->Health;
    Stats->Hunger = Save->Hunger;
    Stats->Thirst = Save->Thirst;
    Stats->Stamina = Save->Stamina;
    ClearInteraction();
    return Notify(Previous ? TEXT("Player loaded") : TEXT("Previous player save loaded"), true);
}

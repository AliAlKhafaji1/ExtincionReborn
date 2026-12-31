#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERBuildingAim.h"
#include "ERBuildingFurnishings.h"
#include "ERBuildingUtilities.h"
#include "ERH2TestDriver.generated.h"

class AERH2BuildRuntime;
class APlayerController;
class UERInventoryComponent;
class SWidget;

// Explicit, optional input on a dedicated ER_H2Test_* map only.
UCLASS()
class EXTINCTIONREBORN_API AERH2TestDriver : public AActor
{
    GENERATED_BODY()
public:
    AERH2TestDriver();
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
    UPROPERTY(EditAnywhere, Category="ER|H2")
    TObjectPtr<AERH2BuildRuntime> Runtime;
    UPROPERTY(EditAnywhere, Category="ER|H2")
    bool bEnableTestInput=false;
    UPROPERTY(EditAnywhere, Category="ER|H2")
    bool bShowTestHud=true;
    TSharedPtr<SWidget> HudRoot;
    mutable FString LastMessage;
    ERBuildingLayout::EBuildPart Selected=ERBuildingLayout::EBuildPart::Foundation;
    TWeakObjectPtr<APlayerController> Controller;
    bool bFurnishing=false;
    bool bUpperLevel=false;
    ERBuildingLayout::EFurniture SelectedFurniture=ERBuildingLayout::EFurniture::Chest;
    ERBuildingLayout::EStoredResource StoredResource=ERBuildingLayout::EStoredResource::Wood;

    void ToggleHud();
    void CreateHud();
    void RemoveHud();
    FText HudSelection() const;
    FText HudResources() const;
    FText HudFeedback() const;
    void SelectGroundLevel();
    void SelectUpperLevel();
    void RainPulse();
    void HarvestPlanter();
    void CycleBridge();
    void CycleStair();
    void CycleUtility();
    void ToggleSunlight();
    void ChargeGenerator();
    void PowerPulse();
    ERBuildingLayout::EUtilityChannel UtilityChannel=ERBuildingLayout::EUtilityChannel::Power;
    void CycleUtilityChannel();
    void AddUtilityLink();
    void RemoveUtilityLink();
    void EditUtilityLink(bool bRemove);
    void ClaimSettlement();
    void ReleaseSettlement();
    void SwitchTestOwner();
    void EditClaim(bool bRelease);
    void SelectChest();
    void SelectTable();
    void SelectBed();
    void CycleStoredResource();
    void Deposit();
    void Withdraw();
    void Transfer(bool bDeposit);
    bool MakeFurnitureRequest(bool bExisting,ERBuildingLayout::FFurnishRequest& Out,UERInventoryComponent*& Inventory) const;
    void SelectFoundation();
    void SelectWall();
    void SelectDoor();
    void SelectWindow();
    void SelectRoof();
    void SelectFence();
    void SelectGate();
    void Place();
    void Remove();
    void Save();
    void Load();
    void ToggleDoor();
    void Upgrade();
    void ShowSettlement();
    bool MakeRequest(bool bRemove,ERBuildingLayout::FBuildRequest& Out,UERInventoryComponent*& Inventory) const;
    void Apply(bool bRemove);
    void Message(const FString& Text) const;
};

#include "ERCharacter.h"
#include "ERInventoryComponent.h"
#include "ERSurvivalComponent.h"
#include "Components/SpotLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

void AERCharacter::PickupStack()
{
    if (!IsInventoryOpen() && InventoryComponent && SurvivalComponent && SurvivalComponent->IsAlive())
        InventoryComponent->PickUpNearby();
}

void AERCharacter::UpdateFieldEquipment(float Delta)
{
    if (!IsLocallyControlled() || !InventoryComponent || !SurvivalComponent) return;
    auto* Bag=InventoryComponent.Get();
    const int32 Index=Bag->ActiveHotbarIndex;
    const FName Id=Bag->GetHotbarItemID(Index);
    const bool Available=!IsInventoryOpen() && SurvivalComponent->IsAlive();
    const bool Optical=Available && (Id==TEXT("Binoculars") || Id==TEXT("Flashlight"));
    const bool Using=Optical && Bag->GetHotbarItem(Index).Durability>0;
    const bool Lamp=Using && Id==TEXT("Flashlight");
    const bool Zoom=Using && Id==TEXT("Binoculars");
    if (Lamp && !FieldLamp)
    {
        FieldLamp=NewObject<USpotLightComponent>(this);
        FieldLamp->SetupAttachment(FirstPersonCamera);
        FieldLamp->SetMobility(EComponentMobility::Movable);
        FieldLamp->SetIntensity(6000.f);
        FieldLamp->SetAttenuationRadius(2300.f);
        FieldLamp->SetInnerConeAngle(12.f);
        FieldLamp->SetOuterConeAngle(27.f);
        FieldLamp->SetCastShadows(false);
        FieldLamp->RegisterComponent();
    }
    if (FieldLamp && FieldLamp->IsVisible()!=Lamp) FieldLamp->SetVisibility(Lamp);
    if (Lamp) FieldLamp->SetWorldRotation(GetControlRotation());
    if (Zoom!=bOpticsActive)
    {
        bOpticsActive=Zoom;
        FirstPersonCamera->SetFieldOfView(Zoom?32.f:90.f);
        ThirdPersonCamera->SetFieldOfView(Zoom?32.f:90.f);
    }
    if (Using)
    {
        float& Time=Lamp?LightTime:ZoomTime;
        Time+=Delta;
        if (Time>=10.f){ Time-=10.f; Bag->WearTool(Id,1); }
    }
    PickupHintDelay-=Delta;
    if (PickupHintDelay<=0.f)
    {
        PickupHintDelay=.25f;
        const int32 Nearby=Available ? Bag->NearbyIndex():INDEX_NONE;
        if (GEngine && Nearby!=INDEX_NONE)
        {
            const auto& V=Bag->Ground[Nearby].Item;
            GEngine->AddOnScreenDebugMessage(91025,.3f,FColor::White,
                FString::Printf(TEXT("Nearby: %s x%d   [T] Pick up"),*V.ItemName,V.Quantity));
        }
    }
}

void AERCharacter::CheckFieldEquipment()
{
#if WITH_DEV_AUTOMATION_TESTS
    auto* B=InventoryComponent.Get();
    auto Give=[&](FName Id)
    {
        if (B->AddItem(Id,Id.ToString(),1)!=1 || !B->AssignHotbarItem(9,Id)) return false;
        B->SelectHotbarSlot(9);
        return true;
    };
    bool Ok=Give(TEXT("Flashlight"));
    UpdateFieldEquipment(.01f);
    Ok=Ok && FieldLamp && FieldLamp->IsVisible();
    const int32 Pos=B->ResolveSlot(9);
    B->WearTool(TEXT("Flashlight"),8);
    const FGuid Which=B->GetHotbarItem(9).Instance;
    Ok=Ok && B->DropStack(Pos) && B->PickUpNearby() && B->InventorySlots.ContainsByPredicate([Which](const FERInventoryItem& I){return I.Instance==Which && I.Durability==92;});
    Ok=Ok && Give(TEXT("Binoculars"));
    UpdateFieldEquipment(.01f);
    Ok=Ok && !FieldLamp->IsVisible() && FirstPersonCamera->FieldOfView==32.f && ThirdPersonCamera->FieldOfView==32.f;
    B->ClearHotbarSlot(9);
    UpdateFieldEquipment(.01f);
    Ok=Ok && FirstPersonCamera->FieldOfView==90.f;
    OpenInventory();
    Ok=Ok && IsInventoryOpen();
    CloseInventory();
    Ok=Ok && !IsInventoryOpen();
    UE_LOG(LogTemp,Display,TEXT("ER H1 Field %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
#endif
}
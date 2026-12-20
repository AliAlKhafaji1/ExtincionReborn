#include "ERH2TestDriver.h"
#include "ERH2BuildRuntime.h"
#include "ERBuildingWorldQueries.h"
#include "DrawDebugHelpers.h"
#include "ERInventoryComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

AERH2TestDriver::AERH2TestDriver()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    PrimaryActorTick.TickInterval=0.1f;
    SetActorEnableCollision(false);
}
void AERH2TestDriver::BeginPlay()
{
    Super::BeginPlay();
    if(!bEnableTestInput || !IsValid(Runtime) || GetNetMode()!=NM_Standalone ||
        !UGameplayStatics::GetCurrentLevelName(this,true).StartsWith(TEXT("ER_H2Test_"))) return;
    auto* PC=UGameplayStatics::GetPlayerController(this,0);
    if(!IsValid(PC)) return;
    Controller=PC;
    EnableInput(PC);
    if(!InputComponent) return;
    InputComponent->BindKey(EKeys::NumPadOne,IE_Pressed,this,&AERH2TestDriver::SelectFoundation);
    InputComponent->BindKey(EKeys::NumPadTwo,IE_Pressed,this,&AERH2TestDriver::SelectWall);
    InputComponent->BindKey(EKeys::NumPadThree,IE_Pressed,this,&AERH2TestDriver::SelectDoor);
    InputComponent->BindKey(EKeys::NumPadFour,IE_Pressed,this,&AERH2TestDriver::SelectWindow);
    InputComponent->BindKey(EKeys::NumPadFive,IE_Pressed,this,&AERH2TestDriver::SelectRoof);
    InputComponent->BindKey(EKeys::NumPadSix,IE_Pressed,this,&AERH2TestDriver::Place);
    InputComponent->BindKey(EKeys::NumPadSeven,IE_Pressed,this,&AERH2TestDriver::Remove);
    InputComponent->BindKey(EKeys::NumPadEight,IE_Pressed,this,&AERH2TestDriver::Save);
    InputComponent->BindKey(EKeys::NumPadNine,IE_Pressed,this,&AERH2TestDriver::Load);
    SetActorTickEnabled(true);
    Message(TEXT("H2 TEST: numpad 1-5 select; 6 place; 7 remove; 8/9 isolated save/load"));
}
void AERH2TestDriver::EndPlay(const EEndPlayReason::Type Reason)
{
    if(Controller.IsValid()) DisableInput(Controller.Get());
    Super::EndPlay(Reason);
}
void AERH2TestDriver::Message(const FString& Text) const
{
    if(GEngine) GEngine->AddOnScreenDebugMessage(-1,4.0f,FColor::Cyan,Text);
}
void AERH2TestDriver::SelectFoundation(){Selected=ERBuildingLayout::EBuildPart::Foundation;Message(TEXT("Foundation: 8 Wood"));}
void AERH2TestDriver::SelectWall(){Selected=ERBuildingLayout::EBuildPart::Wall;Message(TEXT("Wall: 5 Wood"));}
void AERH2TestDriver::SelectDoor(){Selected=ERBuildingLayout::EBuildPart::DoorFrame;Message(TEXT("Door frame: 6 Wood"));}
void AERH2TestDriver::SelectWindow(){Selected=ERBuildingLayout::EBuildPart::WindowFrame;Message(TEXT("Window frame: 6 Wood"));}
void AERH2TestDriver::SelectRoof(){Selected=ERBuildingLayout::EBuildPart::Roof;Message(TEXT("Roof: 6 Wood"));}
void AERH2TestDriver::Place(){Apply(false);}
void AERH2TestDriver::Remove(){Apply(true);}
void AERH2TestDriver::Save(){if(IsValid(Runtime)) Message(Runtime->SaveIsolatedTest()?TEXT("H2 isolated layout saved"):TEXT("H2 save rejected"));}
void AERH2TestDriver::Load(){if(IsValid(Runtime)) Message(Runtime->LoadIsolatedTest()?TEXT("H2 isolated layout restored"):TEXT("H2 load rejected"));}

bool AERH2TestDriver::MakeRequest(bool bRemove,ERBuildingLayout::FBuildRequest& Out,
    UERInventoryComponent*& Inventory) const
{
    using namespace ERBuildingLayout;
    if(!IsValid(Runtime) || !Controller.IsValid()) return false;
    APawn* Pawn=Controller->GetPawn();
    if(!IsValid(Pawn)) return false;
    Inventory=Pawn->FindComponentByClass<UERInventoryComponent>();
    if(!IsValid(Inventory) || Inventory->IsInventoryOpen()) return false;
    FVector Camera; FRotator Rotation;
    Controller->GetPlayerViewPoint(Camera,Rotation);
    const auto& Grid=Runtime->GetFixedGrid();
    const FVector LocalCamera=Grid.InverseTransformPosition(Camera);
    const FVector LocalDirection=Grid.InverseTransformVectorNoScale(Rotation.Vector());
    const FVector Source=Grid.InverseTransformPosition(Pawn->GetActorLocation());
    FPoint3 Target;
    if(!TryAimAtBuildPlane(Selected,{LocalCamera.X,LocalCamera.Y,LocalCamera.Z},
        {LocalDirection.X,LocalDirection.Y,LocalDirection.Z},Target))
        return false;
    Out={Selected,bRemove?EBuildAction::Remove:EBuildAction::Place,
        {Source.X,Source.Y,Source.Z},Target};
    return true;
}

void AERH2TestDriver::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    using namespace ERBuildingLayout;
    FBuildRequest R;
    UERInventoryComponent* Inventory=nullptr;
    if(!MakeRequest(false,R,Inventory)) return;
    FBuildQueryPlan Plan;
    if(!TryMakeWorldQueryPlan(R,Plan)) return;
    const auto Outcome=Runtime->PreviewApply(R,Inventory);
    const auto Color=Outcome.Status==ETransactionStatus::Success?FColor::Green:FColor::Red;
    const auto& Grid=Runtime->GetFixedGrid();
    for(const auto& Box:Plan.ClearanceBoxes)
        DrawDebugBox(GetWorld(),Grid.TransformPosition(FVector(Box.X,Box.Y,Box.Z)),
            FVector(Box.SizeX/2,Box.SizeY/2,Box.SizeZ/2),Grid.GetRotation(),Color,false,0.12f,0,2.0f);
}

void AERH2TestDriver::Apply(bool bRemove)
{
    using namespace ERBuildingLayout;
    FBuildRequest R;
    UERInventoryComponent* Inventory=nullptr;
    if(!MakeRequest(bRemove,R,Inventory))
    {
        Message(TEXT("Aim at selected build plane; close inventory"));return;
    }
    const auto Result=Runtime->TryApply(R,Inventory);
    if(Result.Status==ETransactionStatus::Success)
        Message(FString::Printf(TEXT("H2 applied; %d Wood cost"),Result.RequiredWood));
    else
        Message(FString::Printf(TEXT("H2 rejected: transaction %d placement %d"),
            static_cast<int32>(Result.Status),static_cast<int32>(Result.Placement)));
}

#include "SWSession.h"
#include "ERPlayerSave.h"
#include "ERCharacter.h"
#include "ERResourceNode.h"
#include "ERWeatherSubsystem.h"
#include "ERHUD.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/PlayerController.h"
#include "AudioDevice.h"
#include "UI/MainMenu/SWMenu.h"
#include "UnrealClient.h"
#include "TimerManager.h"

FString USWSession::Path(FString Id)
{
 const FString Folder=FPaths::ProjectSavedDir()/TEXT("SaveGames/SurvivalWorld");
 IFileManager::Get().MakeDirectory(*Folder,true);
 return Folder/Id;
}
UERPlayerSave* USWSession::Read(FString Id,bool Fallback)
{
 for(int i=0;i<=(Fallback?1:0);++i)
 {
  FString File=Path(Id)+(i?TEXT(".bak"):TEXT(".sw"));
  int64 N=IFileManager::Get().FileSize(*File);
  if(N<16||N>33554432)continue;
  TArray<uint8> B;
  if(!FFileHelper::LoadFileToArray(B,*File)||B.Num()!=N)continue;
  uint32 C=0;FMemory::Memcpy(&C,B.GetData()+N-4,4);
  B.SetNum(int32(N-4));
  if(C!=FCrc::MemCrc32(B.GetData(),B.Num()))continue;
  auto* S=Cast<UERPlayerSave>(UGameplayStatics::LoadGameFromMemory(B));
  if(S&&S->ValidFor(TEXT("ER_MainWorld"),30)&&S->Minutes>=1&&S->Minutes<=60&&S->SavedAt>0&&S->SavedAt<=FDateTime::MaxValue().GetTicks())return S;
 }
 return nullptr;
}
bool USWSession::Write(FString Id,UERPlayerSave* S)
{
 if(!S||!S->ValidFor(TEXT("ER_MainWorld"),30)||Id.IsEmpty())return false;
 TArray<uint8> B;
 if(!UGameplayStatics::SaveGameToMemory(S,B)||B.Num()>33554428)return false;
 uint32 C=FCrc::MemCrc32(B.GetData(),B.Num());
 B.Append(reinterpret_cast<uint8*>(&C),4);
 auto& F=IFileManager::Get();
 const FString P=Path(Id);
 if(!FFileHelper::SaveArrayToFile(B,*(P+TEXT(".tmp"))))return false;
 if(Read(Id,false)&&F.Copy(*(P+TEXT(".bak")),*(P+TEXT(".sw")))!=COPY_OK)return false;
 return F.Move(*(P+TEXT(".sw")),*(P+TEXT(".tmp")),true);
}
TArray<FString> USWSession::List()
{
 TArray<FString> Files,Ids;
 IFileManager::Get().FindFiles(Files,*(Path(TEXT("*"))),true,false);
 TMap<FString,int64> Times;
 for(auto& F:Files)
 {
  if(!F.EndsWith(TEXT(".sw"))&&!F.EndsWith(TEXT(".bak")))continue;
  FString Id=FPaths::GetBaseFilename(F);
  FGuid G;
  if(FGuid::ParseExact(Id,EGuidFormats::Digits,G)&&!Times.Contains(Id))
   if(auto* S=Read(Id)){Ids.Add(Id);Times.Add(Id,S->SavedAt);}
 }
 Ids.Sort([&](const FString& A,const FString& B){return Times[A]>Times[B];});
 return Ids;
}
bool USWSession::Erase(FString Id)
{
 FGuid G;if(!FGuid::ParseExact(Id,EGuidFormats::Digits,G))return false;
 auto& F=IFileManager::Get();
 for(auto Ext:{TEXT(".bak"),TEXT(".png"),TEXT(".sw")})
  if(!F.Delete(*(Path(Id)+Ext),false))return false;
 return true;
}
void USWSession::Init()
{
 Super::Init();
 GConfig->GetBool(TEXT("SurvivalWorld"),TEXT("LiveScene"),LiveScene,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("SurvivalWorld"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);
 GConfig->GetFloat(TEXT("SurvivalWorld"),TEXT("Volume"),Volume,GGameUserSettingsIni);
}
void USWSession::Settings()
{
 if(auto* P=Cast<AERCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))P->MouseSensitivity=Sensitivity;
 if(auto Device=GetWorld()->GetAudioDevice())Device->SetTransientPrimaryVolume(Volume);
}
void USWSession::SaveSettings()
{
 GConfig->SetBool(TEXT("SurvivalWorld"),TEXT("LiveScene"),LiveScene,GGameUserSettingsIni);
 GConfig->SetFloat(TEXT("SurvivalWorld"),TEXT("Mouse"),Sensitivity,GGameUserSettingsIni);
 GConfig->SetFloat(TEXT("SurvivalWorld"),TEXT("Volume"),Volume,GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);Settings();
}
void USWSession::Travel(FString Id,FString Label)
{
 Restore=!Id.IsEmpty();Key=Restore?Id:NewId();Title=Label;
 Active=true;Played=0;Pending.Reset();Created=FDateTime::Now().GetTicks();
 if(Restore)
 {
  auto* S=Read(Id);
  if(!S){Active=false;Notice=TEXT("Invalid save");return;}
  Played=S->Played;Cycle=S->Cycle;Climate=S->Climate;Minutes=S->Minutes;Title=S->WorldTitle;Created=S->CreatedAt;
 }
 UGameplayStatics::OpenLevel(this,TEXT("/Game/ExtinctionReborn/World/Maps/ER_MainWorld"));
}
void USWSession::Capture(UERPlayerSave* S)
{
 S->WorldTitle=Title;S->CreatedAt=Created;S->SavedAt=FDateTime::Now().GetTicks();
 S->Played=Played+GetWorld()->GetTimeSeconds();S->Minutes=Minutes;S->Cycle=Cycle;S->Climate=Climate;
 if(auto* W=GetWorld()->GetSubsystem<UERWeatherSubsystem>()){S->ForecastTimer=W->Timer;S->ForecastRoll=W->Roll;}
 SyncNodes(true);S->Harvested=Pending;
 
}
void USWSession::Apply(UERPlayerSave* S)
{
 if(auto* W=GetWorld()->GetSubsystem<UERWeatherSubsystem>()){W->Timer=S->ForecastTimer;W->Roll=S->ForecastRoll;}
 Pending=S->Harvested;SyncNodes(false);
}
void USWSession::SyncNodes(bool Writing)
{
 auto& T=GetWorld()->GetTimerManager();
 for(TActorIterator<AERResourceNode> It(GetWorld());It;++It)
 {
  auto* N=*It;
  if(N->ActorHasTag("Meteor59")||N->ActorHasTag("ER_LilyPool"))continue;
  const auto V=N->GetActorLocation();
  const FString Id=FString::Printf(TEXT("%s_%lld_%lld"),*N->GetResourceID().ToString(),FMath::RoundToInt64(V.X),FMath::RoundToInt64(V.Y));
  if(Writing)
  {
   if(N->RemainingResources<N->MaxResources)Pending.Add(Id,FVector2D(N->RemainingResources,T.GetTimerRemaining(N->RespawnTimer)));
   else Pending.Remove(Id);
  }
  else if(auto* State=Pending.Find(Id))
  {
   N->RemainingResources=FMath::Clamp(int32(State->X),0,N->MaxResources);
   if(!N->RemainingResources)
   {
    N->DepleteResource();
    if(State->Y>0)T.SetTimer(N->RespawnTimer,N,&AERResourceNode::RespawnResource,float(State->Y),false);
   }
   Pending.Remove(Id);
  }
 }
}
void USWSession::Start(UWorld* W)
{
 auto* PC=W->GetFirstPlayerController();
 if(!PC||!PC->IsLocalController()||W->GetNetMode()!=NM_Standalone)return;
 bool Lobby=W->GetMapName().EndsWith(TEXT("ER_MainMenu"));
 if(Menu){Menu->RemoveFromParent();Menu=nullptr;}
 if(!Lobby&&!Active){UGameplayStatics::OpenLevel(W,TEXT("/Game/ExtinctionReborn/World/Maps/ER_MainMenu"));return;}
 Menu=CreateWidget<USWMenu>(PC,USWMenu::StaticClass());
 Menu->AddToViewport(200);
 Settings();
 if(Lobby)
 {
  Active=false;Key.Reset();
  auto* Camera=W->SpawnActor<ACameraActor>(FVector(0,0,180),FRotator(3,0,0));
  Camera->GetCameraComponent()->bConstrainAspectRatio=false;
  PC->bAutoManageActiveCameraTarget=false;PC->SetViewTarget(Camera);Menu->Camera=Camera;
  Menu->Show(TEXT("Home"));return;
 }
 Menu->Show(TEXT("Play"));
 FTimerHandle H;
 W->GetTimerManager().SetTimer(H,FTimerDelegate::CreateWeakLambda(this,[this](){
  auto* P=Cast<AERCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
  if(!P)return;
#if WITH_DEV_AUTOMATION_TESTS
  if(FParse::Param(FCommandLine::Get(),TEXT("SWFixture69")) && GetWorld()->WorldType==EWorldType::PIE)
  {
   auto* B=P->InventoryComponent.Get();
   if(!Restore)
   {
    bool Gathered=false;
    for(TActorIterator<AERResourceNode> It(GetWorld());It;++It)
     if(It->IsAvailable()&&It->GatherResource(B)){Gathered=true;break;}
    B->AddItem("Wood",TEXT("Wood"),30);
    B->AddItem("StorageChest",TEXT("Storage Chest"),1,1);
    B->AssignHotbarItem(8,"StorageChest");B->SelectHotbarSlot(8);P->DeployStation();
    if(B->Chests.Num()){
     B->OpenChest=0;
     int32 Slot=B->InventorySlots.IndexOfByPredicate([](const FERInventoryItem& I){return I.ItemID=="Wood";});
     if(Slot>=0)B->StoreStack(Slot);
     B->OpenChest=INDEX_NONE;
    }
    B->AddItem("Wood",TEXT("Wood"),20);
    bool Built=false;
    for(int I=1;I<=8&&!Built;++I)Built=P->PlaceFoundation(P->GetActorLocation()+FRotator(0,45.*I,0).Vector()*320.);
    UE_LOG(LogTemp,Display,TEXT("PROOF69 gathered=%d built=%d"),Gathered,Built);
   }
  }
#endif
  if(Restore)
  {
   if(!P->TransferPlayer(false)){Active=false;Notice=TEXT("Restore failed. Save protected.");UGameplayStatics::OpenLevel(this,TEXT("/Game/ExtinctionReborn/World/Maps/ER_MainMenu"));return;}
   Restore=false;
  }
  else Menu->SaveNow(false);
#if WITH_DEV_AUTOMATION_TESTS
  if(FParse::Param(FCommandLine::Get(),TEXT("SWFixture69"))){
   auto* B=P->InventoryComponent.Get();auto* Proof=NewObject<UERPlayerSave>();P->RecordCamp(Proof);
   UE_LOG(LogTemp,Display,TEXT("PROOF69 floors=%d chests=%d stacks=%d wood=%d pos=%s"),Proof->Floors58.Num(),B->Chests.Num(),B->Chests.Num()?B->Chests[0].Items.Num():0,B->GetItemCount("Wood"),*P->GetActorLocation().ToString());
  }
#endif
 }),1.5f,false);
 FTimerHandle AutoTimer;
 W->GetTimerManager().SetTimer(AutoTimer,FTimerDelegate::CreateWeakLambda(this,[this](){if(Active&&!Restore)Menu->SaveNow(false);}),Minutes*60.f,true);
 FTimerHandle Stream;
 W->GetTimerManager().SetTimer(Stream,FTimerDelegate::CreateWeakLambda(this,[this](){if(!Pending.IsEmpty())SyncNodes(false);}),3.f,true);
}

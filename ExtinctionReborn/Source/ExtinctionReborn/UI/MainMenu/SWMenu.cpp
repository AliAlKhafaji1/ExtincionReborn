#include "SWMenu.h"
#include "EngineUtils.h"
#include "Animation/SkeletalMeshActor.h"
#include "Gameplay/SaveSystem/SWSession.h"
#include "ERCharacter.h"
#include "ERPlayerSave.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"

class FSWKeys final : public IInputProcessor
{
public:
 TWeakObjectPtr<USWMenu> UI;
 virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
 virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& K) override
 {
  if(!UI.IsValid()||!UI->IsInViewport()||K.IsRepeat())return false;
  if(K.GetKey()==EKeys::Escape||K.GetKey()==EKeys::F10)return UI->Escape();
  return false;
 }
};
TSharedRef<SWidget> USWMenu::RebuildWidget(){return SAssignNew(Root,SOverlay);}
void USWMenu::ReleaseSlateResources(bool b){Super::ReleaseSlateResources(b);Root.Reset();Edit.Reset();}
void USWMenu::NativeDestruct()
{
 if(Keys&&FSlateApplication::IsInitialized())FSlateApplication::Get().UnregisterInputPreProcessor(Keys);
 Keys.Reset();Super::NativeDestruct();
}
bool USWMenu::Escape()
{
 if(Page=="Loading")return true;
 if(Page=="Play"){
  auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
  if(!P||P->IsInventoryOpen())return false;
  Paused=true;Show(TEXT("Pause"));
 }else if(Page=="Pause")Show(TEXT("Play"));
 else if(Page!="Home")Show(Paused?TEXT("Pause"):TEXT("Home"));
 return true;
}
void USWMenu::Show(FString Name)
{
 if(!Keys){auto K=MakeShared<FSWKeys>();K->UI=this;Keys=K;FSlateApplication::Get().RegisterInputPreProcessor(Keys,0);}
 Page=Name;
 auto* PC=GetOwningPlayer();
 const bool Playing=Page=="Play";
 if(Playing)Paused=false;
 if(GetWorld()->GetNetMode()==NM_Standalone)UGameplayStatics::SetGamePaused(this,Paused);
 PC->bShowMouseCursor=!Playing;
 if(auto* HUD=PC->GetHUD())HUD->bShowHUD=Playing;
 if(Playing)PC->SetInputMode(FInputModeGameOnly());
 else PC->SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
 SetVisibility(Playing?ESlateVisibility::HitTestInvisible:ESlateVisibility::Visible);
 Layout();
 UE_LOG(LogTemp,Display,TEXT("SW69 page %s"),*Page);
}
void USWMenu::SaveNow(bool Leave)
{
 ExitAfter=Leave;At=FPlatformTime::Seconds()+.12;
 Info=TEXT("Saving ...");Layout();
}
void USWMenu::NativeTick(const FGeometry& G,float Dt)
{
 Super::NativeTick(G,Dt);
 double T=FPlatformTime::Seconds();
 if(Camera){int32 Index=0;for(TActorIterator<ASkeletalMeshActor> It(GetWorld());It;++It)if(It->ActorHasTag("MenuBird")){
    const double Phase=GetWorld()->GetTimeSeconds()*.18+Index++*.36;
    It->SetActorLocationAndRotation(FVector(2600+700*sin(Phase),1750*cos(Phase),850+140*sin(Phase*2)),FRotator(0,90.-FMath::RadiansToDegrees(Phase),0));
 }}
 if(Camera)Camera->SetActorRotation(FRotator(3+.55*sin(T*.13),2.6*sin(T*.09),0));
 if(At>0&&T>=At)
 {
  At=0;auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
  const bool Ok=P&&P->TransferPlayer(true);
  Info=Ok?TEXT("World saved"):TEXT("Could not save. Stand on solid ground and close inventory.");
  Fade=T+3;
  if(Ok&&ExitAfter){Next=TEXT("Lobby");Show(TEXT("Loading"));return;}
  Layout();
 }
 if(Fade>0&&T>Fade){Fade=0;Info.Reset();Layout();}
 if(!Next.IsEmpty())
 {
  FString Action=Next;Next.Reset();
  auto* S=CastChecked<USWSession>(GetGameInstance());
  if(Action=="Lobby"){
   S->Active=false;UGameplayStatics::SetGamePaused(this,false);
   UGameplayStatics::OpenLevel(this,TEXT("/Game/ExtinctionReborn/World/Maps/ER_MainMenu"));
  }else{
   UGameplayStatics::SetGamePaused(this,false);
   S->Travel(Action=="Create"?FString():Chosen,Draft);
  }
 }
}
void USWMenu::Act(FString Id)
{
 auto* S=CastChecked<USWSession>(GetGameInstance());
 if(At>0||Page=="Loading")return;
 if(Edit)Draft=Edit->GetText().ToString().TrimStartAndEnd().Left(36);
 Info.Reset();
 if(Id=="Pause"){Paused=true;Show(Id);return;}
 if(Id=="Back"||Id=="Resume"){Escape();return;}
 if(Id=="Legacy"){
  auto* Old=UERPlayerSave::Read(TEXT("ER_Player_ER_MainWorld"),TEXT("ER_MainWorld"),30);
  if(!Old)Old=UERPlayerSave::Read(TEXT("ER_Player_ER_MainWorld_Previous"),TEXT("ER_MainWorld"),30);
  if(Old){Old->CreatedAt=Old->SavedAt=FDateTime::Now().GetTicks();Old->WorldTitle=TEXT("Legacy survivor");if(S->Write(S->NewId(),Old)){Show(TEXT("Load Game"));return;}}
  Info=TEXT("Legacy import failed");Layout();return;
 }
 if(Id=="Save"||Id=="Return"){SaveNow(Id=="Return");return;}
 if(Id=="Quit"){UKismetSystemLibrary::QuitGame(this,GetOwningPlayer(),EQuitPreference::Quit,false);return;}
 if(Id=="New Game"){Draft=TEXT("My World");S->Minutes=5;S->Cycle=true;S->Climate=true;Show(Id);return;}
 if(Id=="Continue"){
  auto List=S->List();if(List.Num()){Chosen=List[0];Id=TEXT("Load");}else{Info=TEXT("Create a world to begin.");Layout();return;}
 }
 if(Id=="Load"||Id=="Create"){
  if(Id=="Create"&&Draft.IsEmpty()){Info=TEXT("Enter a world name");Layout();return;}
  if(Id=="Load"&&!S->Read(Chosen)){Info=TEXT("Save unavailable");Layout();return;}
  Next=Id;Show(TEXT("Loading"));return;
 }
 if(Id.StartsWith(TEXT("Select:"))){Chosen=Id.Mid(7);Show(TEXT("World"));return;}
 if(Id=="Rename"){if(auto* V=S->Read(Chosen))Draft=V->WorldTitle;Show(Id);return;}
 if(Id=="Duplicate"||Id=="Apply name"){
  if(auto* V=S->Read(Chosen)){
   bool Copy=Id=="Duplicate";
   if(!Copy&&Draft.IsEmpty()){Info=TEXT("Enter a world name");Layout();return;}
   auto Target=Copy?S->NewId():Chosen;
   V->WorldTitle=Copy?V->WorldTitle+TEXT(" - Copy"):Draft;
   if(Copy)V->CreatedAt=V->SavedAt=FDateTime::Now().GetTicks();
   if(!S->Write(Target,V)){Info=TEXT("Write failed");Layout();return;}
   if(Copy)IFileManager::Get().Copy(*(S->Path(Target)+TEXT(".png")),*(S->Path(Chosen)+TEXT(".png")));
   if(Target==S->Key)S->Title=V->WorldTitle;
   Show(TEXT("Load Game"));return;
  }
 }
 if(Id=="Confirm delete"){
  if(Chosen==S->Key||!S->Erase(Chosen)){Info=TEXT("Cannot delete this world");Layout();return;}
  Show(TEXT("Load Game"));return;
 }
 if(Id=="Cycle")S->Cycle=!S->Cycle;
 else if(Id=="Climate")S->Climate=!S->Climate;
 else if(Id=="Interval")S->Minutes=S->Minutes==5?10:S->Minutes==10?15:S->Minutes==15?1:5;
 else if(Page=="Settings"&&Id!="Credits"){
  auto* U=UGameUserSettings::GetGameUserSettings();
  if(Id=="Background")S->LiveScene=!S->LiveScene;
  if(Id=="Mouse")S->Sensitivity=S->Sensitivity>=2?.5f:S->Sensitivity+.25f;
  if(Id=="Volume")S->Volume=S->Volume>=1?0:S->Volume+.25f;
  if(Id=="FPS")U->SetFrameRateLimit(U->GetFrameRateLimit()==60?90:U->GetFrameRateLimit()==90?120:60);
  if(Id=="Graphics")U->SetOverallScalabilityLevel((U->GetOverallScalabilityLevel()+1)%4);
  if(Id=="Shadows")U->SetShadowQuality((U->GetShadowQuality()+1)%4);
  if(Id=="Textures")U->SetTextureQuality((U->GetTextureQuality()+1)%4);
  if(Id=="Effects")U->SetVisualEffectQuality((U->GetVisualEffectQuality()+1)%4);
  if(Id=="Distance")U->SetViewDistanceQuality((U->GetViewDistanceQuality()+1)%4);
  if(Id=="Light")U->SetGlobalIlluminationQuality((U->GetGlobalIlluminationQuality()+1)%4);
  if(Id=="Display")U->SetFullscreenMode(U->GetFullscreenMode()==EWindowMode::Windowed?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
  if(Id=="Resolution")U->SetScreenResolution(U->GetScreenResolution().X==1280?FIntPoint(1920,1080):FIntPoint(1280,720));
  if(Id=="Display"||Id=="Resolution")U->ApplyResolutionSettings(false);
  U->ApplyNonResolutionSettings();U->SaveSettings();S->SaveSettings();
 }
 else{Show(Id);return;}
 Layout();
}

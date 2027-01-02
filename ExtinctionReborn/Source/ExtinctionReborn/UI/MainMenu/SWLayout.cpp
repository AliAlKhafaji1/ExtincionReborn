#include "SWMenu.h"
#include "Kismet/GameplayStatics.h"
#include "Gameplay/SaveSystem/SWSession.h"
#include "ERPlayerSave.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameUserSettings.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace SWArt {
using C=FLinearColor;
const C Gold(1,.62,.18),Ivory(1,.94,.81),Dim(.58,.58,.54),Dark(.008,.009,.011,.88);
TSharedRef<STextBlock> Label(FString T,int Size,C Tint=Ivory,bool Bold=false)
{
 return SNew(STextBlock).Text(FText::FromString(T)).Font(FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",Size))
 .ColorAndOpacity(Tint).ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(C::Black);
}
TSharedRef<SBorder> Panel(C Tint,int Pad=0){
 return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Tint).Padding(Pad);
}
}
void USWMenu::Layout()
{
 using namespace SWArt;
 if(!Root)return;
 Root->ClearChildren();Edit.Reset();Brushes.Reset();Photos.Reset();
 auto* S=CastChecked<USWSession>(GetGameInstance());
 auto Canvas=SNew(SConstraintCanvas);
 if(Page!="Play"&&!Paused&&!S->LiveScene)Root->AddSlot()[Panel(C(.002,.003,.004))];
 Root->AddSlot()[SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox).WidthOverride(1672).HeightOverride(941)[Canvas]]];
 auto Put=[&](float X,float Y,float W,float H,TSharedRef<SWidget> Item){
  Canvas->AddSlot().Anchors(FAnchors(0,0)).Alignment(FVector2D(0,0)).Offset(FMargin(X,Y,W,H))[Item];
 };
 auto Brush=[&](UTexture2D* Tex){
  Photos.Add(Tex);auto B=MakeShared<FSlateBrush>();B->SetResourceObject(Tex);B->DrawAs=ESlateBrushDrawType::Image;
  Brushes.Add(B);return &B.Get();
 };
 if(!Info.IsEmpty())Put(620,850,860,52,Label(Info,17,Gold,true));
 if(Page=="Play")return;
 if(Page=="Loading"){Put(0,0,1672,941,Panel(Dark));Put(665,445,700,70,Label(TEXT("Loading SurvivalWorld ..."),23,Gold,true));return;}
 static TStrongObjectPtr<UTexture2D> Sheet;
 if(!Sheet.IsValid()){
  FImage Src;
  if(FImageUtils::LoadImage(*(FPaths::ProjectContentDir()/TEXT("ExtinctionReborn/UI/MainMenu/Reference.png")),Src)&&Src.SizeX==1672&&Src.SizeY==941){
   Src.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
   auto Pixels=Src.AsBGRA8();
   for(int y=0;y<941;++y)for(int x=0;x<1672;++x){
    auto& P=Pixels[y*1672+x];
    bool Logo=(x>=105&&x<585&&y>=22&&y<211&& (y>=91||FMath::Abs(x-341)<(y-14)*1.95));
    bool Icon=x>=85&&x<=131&&y>=270&&y<=775;
    if(!Logo&&!Icon){P=FColor::Transparent;continue;}
    P.A=uint8(FMath::Clamp((int(FMath::Min(P.R,P.G))-37)*4,0,255));
   }
   Sheet.Reset(FImageUtils::CreateTexture2DFromImage(Src));
  }
 }
 auto Glyph=[&](int X,int Y,int W,int H){
  auto* B=Brush(Sheet.Get());B->SetUVRegion(FBox2f(FVector2f(X/1672.f,Y/941.f),FVector2f((X+W)/1672.f,(Y+H)/941.f)));
  return SNew(SImage).Image(B);
 };
 auto Button=[&](FString Id,FString Text,bool Selected=false,int Icon=-1,bool Enabled=true){
  auto Row=SNew(SHorizontalBox);
  if(Icon>=0)Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(15,0,16,0)[SNew(SBox).WidthOverride(46).HeightOverride(46)[Glyph(85,267+Icon*65.6,46,46)]];
  Row->AddSlot().VAlign(VAlign_Center).Padding(Icon>=0?0:20,0)[Label(Text,Icon>=0?18:16,Selected?Gold:Ivory,Icon>=0)];
  auto Border=Panel(Dark);
  Border->SetContent(Row);
  auto B=SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
   .ContentPadding(0).IsEnabled(Enabled).OnClicked_Lambda([this,Id](){Act(Id);return FReply::Handled();})
   .HAlign(HAlign_Fill).VAlign(VAlign_Fill)[Border];
  TWeakPtr<SButton> Weak=B;
  auto Frame=Panel(Gold,2);Frame->SetContent(B);
  auto A=MakeShared<float>(Selected?1.f:0.f);
  Frame->SetBorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([Weak,A,Selected](){
   auto K=Weak.Pin();*A=FMath::FInterpTo(*A,(Selected||(K&&K->IsHovered()))?1.f:0.f,FApp::GetDeltaTime(),16.f);
   return FSlateColor(FMath::Lerp(C(.21,.17,.13,.42),Gold,*A));
  }));
  Border->SetBorderBackgroundColor(TAttribute<FSlateColor>::CreateLambda([Weak,A](){
   auto K=Weak.Pin();return FSlateColor(K&&K->IsPressed()?C(.45,.22,.04):FMath::Lerp(C(.003,.004,.005,.76),C(.049,.028,.009,.98),*A));
  }));
  return Frame;
 };
 auto Card=[&](FString Id,int X,int Y){
  auto* V=Id.IsEmpty()?nullptr:S->Read(Id);
  Put(X,Y,352,272,Panel(C(.56,.43,.26)));
  Put(X+2,Y+2,348,268,Panel(C(.012,.012,.014)));
  if(!V){Put(X+22,Y+100,300,40,Label(TEXT("Last Save"),19,Gold,true));Put(X+22,Y+150,310,48,Label(TEXT("No worlds saved yet"),15));return;}
  FString Shot=S->Path(Id)+TEXT(".png");
  if(FPaths::FileExists(Shot))if(auto* Tex=FImageUtils::ImportFileAsTexture2D(Shot))Put(X+7,Y+7,338,121,SNew(SImage).Image(Brush(Tex)));
  Put(X+18,Y+108,305,34,Label(TEXT("Last Save"),14,Gold,true));
  Put(X+18,Y+135,320,38,Label(V->WorldTitle.Left(19),18,Ivory,true));
  Put(X+18,Y+171,332,30,Label(FDateTime(V->SavedAt).ToString(TEXT("%d-%m-%Y     %H:%M")),14));
  Put(X+18,Y+202,332,29,Label(FString::Printf(TEXT("Singleplayer    %dh %02dm    %d XP"),int(V->Played/3600),int(V->Played/60)%60,V->XP),12));
  Put(X+18,Y+232,332,26,Label(TEXT("Survival   /   Normal"),12,Dim));
 };
 static TStrongObjectPtr<UTexture2D> Plate;
 if(!Paused&&!S->LiveScene&&!Plate.IsValid())Plate.Reset(FImageUtils::ImportFileAsTexture2D(*(FPaths::ProjectContentDir()/TEXT("ExtinctionReborn/UI/MainMenu/SurvivalWorld.png"))));
 const bool Photo=!Paused&&!S->LiveScene&&Plate.IsValid();
 if(Photo)Put(0,0,1672,941,SNew(SImage).Image(Brush(Plate.Get())));
 if(Page!="Home")Put(0,0,1672,941,Panel(C(.002,.003,.006,.42f)));
 if(!Photo){
 Put(52,19,560,202,Panel(C(.002,.003,.004,.46f)));
 if(Sheet.IsValid())Put(104,21,482,192,Glyph(104,21,482,192));
 else Put(64,91,600,94,Label(TEXT("SURVIVALWORLD"),40,Ivory,true));
 }
 Put(38,887,520,36,Label(TEXT("v0.1.0    Pre-Alpha"),14,Dim));
 if(Page=="Home"){
  auto Worlds=S->List();
  TArray<FString> Titles={TEXT("Continue"),TEXT("New Game"),TEXT("Load Game"),TEXT("Multiplayer"),TEXT("Character"),TEXT("Settings"),TEXT("Credits"),TEXT("Exit Game")};
  for(int i=0;i<Titles.Num();++i)Put(64,261+66*i,299,59,Button(i==7?FString(TEXT("Quit")):Titles[i],Titles[i],i==(Worlds.IsEmpty()?1:0),i,i!=0||Worlds.Num()>0));
  Card(Worlds.IsEmpty()?FString():Worlds[0],1286,628);
  if(!S->Notice.IsEmpty())Put(490,788,800,48,Label(S->Notice,18,Gold));
  return;
 }
 Put(63,229,598,615,Panel(Dark));Put(63,229,598,2,Panel(Gold));
 Put(90,253,550,48,Label(Page.ToUpper(),23,Gold,true));
 auto List=SNew(SScrollBox);
 Put(85,316,552,451,List);
 auto Line=[&](FString T){List->AddSlot().Padding(8,7)[Label(T,14,Dim)];};
 auto Add=[&](FString Id,FString T,bool On=false,bool Enabled=true){
  List->AddSlot().Padding(0,3)[SNew(SBox).HeightOverride(49)[Button(Id,T,On,-1,Enabled)]];
 };
 auto Input=[&](){List->AddSlot().Padding(1,5)[SNew(SBox).HeightOverride(50)[SAssignNew(Edit,SEditableTextBox).Text(FText::FromString(Draft)).Font(FCoreStyle::GetDefaultFontStyle("Regular",17))]];};
 if(Page=="New Game"){
  Line(TEXT("World name"));Input();
  Add(TEXT("Create"),TEXT("Create World"),true);
  Add(TEXT("Cycle"),S->Cycle?TEXT("Day / Night     On"):TEXT("Day / Night     Fixed daylight"));
  Add(TEXT("Climate"),S->Climate?TEXT("Weather     Dynamic"):TEXT("Weather     Clear"));
  Add(TEXT("Interval"),FString::Printf(TEXT("Autosave     %d min"),S->Minutes));
  Line(TEXT("Singleplayer   /   Survival   /   Normal"));
  Line(TEXT("Fixed map and population rules. Seed, spawn rates,\nother difficulties and online slots unavailable."));
 }else if(Page=="Load Game"){
  if(UGameplayStatics::DoesSaveGameExist(TEXT("ER_Player_ER_MainWorld"),0))Add(TEXT("Legacy"),TEXT("Import old quicksave as a copy"));
  auto All=S->List();if(All.IsEmpty())Line(TEXT("No valid saves found."));
  for(auto& Id:All){auto* V=S->Read(Id);if(V)Add(TEXT("Select:")+Id,V->WorldTitle.Left(18)+FDateTime(V->SavedAt).ToString(TEXT("    %d/%m/%y  %H:%M")));}
  if(All.Num())Card(All[0],1286,628);
 }else if(Page=="World"){
  if(auto* V=S->Read(Chosen)){
   Card(Chosen,1286,628);Line(V->WorldTitle);Line(TEXT("Created   ")+FDateTime(V->CreatedAt).ToString());
   if(!S->Read(Chosen,false))Line(TEXT("Primary file damaged. Using backup."));
   Add(TEXT("Load"),TEXT("Load World"),true);Add(TEXT("Rename"),TEXT("Rename World"));Add(TEXT("Duplicate"),TEXT("Duplicate World"));Add(TEXT("Delete"),TEXT("Delete World"),false,Chosen!=S->Key);
  }
 }else if(Page=="Rename"){Input();Add(TEXT("Apply name"),TEXT("Apply name"),true);}
 else if(Page=="Delete"){Line(TEXT("Permanently delete this world and its backup?"));Add(TEXT("Confirm delete"),TEXT("Yes, permanently delete"));}
 else if(Page=="Pause"){
  Add(TEXT("Resume"),TEXT("Resume Game"),true);Add(TEXT("Save"),TEXT("Save Game"));Add(TEXT("Load Game"),TEXT("Load Game"));Add(TEXT("Settings"),TEXT("Settings"));Add(TEXT("Return"),TEXT("Save & Exit to Main Menu"));Add(TEXT("Quit"),TEXT("Exit to Desktop"));
 }else if(Page=="Settings"){
  auto* U=UGameUserSettings::GetGameUserSettings();
  auto Opt=[&](FString Id,FString T,int Val){Add(Id,T+TEXT("      ")+FString::FromInt(Val));};
  Add(TEXT("Background"),S->LiveScene?TEXT("Menu backdrop      Live 3D"):TEXT("Menu backdrop      SurvivalWorld artwork"));
  Opt(TEXT("Mouse"),TEXT("Mouse sensitivity %"),FMath::RoundToInt(S->Sensitivity*100));
  Opt(TEXT("Volume"),TEXT("Audio %"),FMath::RoundToInt(S->Volume*100));
  Opt(TEXT("FPS"),TEXT("FPS limit   (0 = unlimited)"),int(U->GetFrameRateLimit()));
  Opt(TEXT("Graphics"),TEXT("Graphics   (-1 = custom)"),U->GetOverallScalabilityLevel());
  Opt(TEXT("Shadows"),TEXT("Shadows"),U->GetShadowQuality());Opt(TEXT("Textures"),TEXT("Textures"),U->GetTextureQuality());
  Opt(TEXT("Distance"),TEXT("View distance"),U->GetViewDistanceQuality());Opt(TEXT("Effects"),TEXT("Effects"),U->GetVisualEffectQuality());
  Opt(TEXT("Light"),TEXT("Global illumination"),U->GetGlobalIlluminationQuality());
  bool Standalone=GetWorld()->WorldType!=EWorldType::PIE;
  Add(TEXT("Display"),TEXT("Toggle fullscreen"),false,Standalone);
  Add(TEXT("Resolution"),U->GetScreenResolution().ToString(),false,Standalone);
  Line(TEXT("Display changes require standalone play.\nNanite and Lumen follow project settings.\nFixed controls and English only."));
 }else if(Page=="Character"){
  auto All=S->List();
  if(All.Num()){auto* V=S->Read(All[0]);Line(V->WorldTitle);Line(FString::Printf(TEXT("Experience   %d XP\nHealth   %.0f     Stamina   %.0f\nFood   %.0f     Water   %.0f"),V->XP,V->Health,V->Stamina,V->Hunger,V->Thirst));Card(All[0],1286,628);Add(TEXT("Continue"),TEXT("Continue as survivor"),true);}
  else{Line(TEXT("Create your first survivor in a new world."));Add(TEXT("New Game"),TEXT("New Game"),true);}
 }else if(Page=="Multiplayer"){
  Line(TEXT("Offline build   /   Singleplayer only\nServer authority and matchmaking not deployed."));
  for(auto Id:{TEXT("Host Game"),TEXT("Join Game"),TEXT("Server Browser")})Add(Id,Id,false,false);
 }else if(Page=="Credits"){
  Line(TEXT("SURVIVALWORLD\n\nCreated by AliAlKhafaji1\nUnreal Engine 5.8   /   Epic Games\n\nEnvironment and wildlife\nSurvivalWorld   /   Fab   /   Megascans\n\nSee ASSET_LICENSES.md for attribution."));
 }
 if(Page!="Pause")Put(86,783,548,46,Button(TEXT("Back"),TEXT("Back")));
}

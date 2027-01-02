
#include "ERInventoryWidget.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerState.h"
#include "ERSurvivalComponent.h"
#include "ERCharacter.h"
#include "EREquipmentView.h"

#include "ERInventoryComponent.h"
#include "ERCraftingWidget.h"
#include "ERBackpackWidget.h"
#include "ERHotbarWidget.h"
#include "EREquipmentWidget.h"
#include "ERItemDetailsWidget.h"
#include "ERCharacterPreviewWidget.h"

#include "Blueprint/WidgetTree.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScrollBox.h"
#include "Components/WidgetSwitcher.h"

#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

namespace ERUI
{
    const FLinearColor Background(
        0.002f, 0.004f, 0.008f, 0.46f);

    const FLinearColor Panel(
        0.004f, 0.006f, 0.010f, 0.96f);

    const FLinearColor ItemBackground(
        0.007f, 0.009f, 0.012f, 1.0f);

    const FLinearColor Accent(
        1.f, 0.54f, 0.075f, 1.0f);

    const FLinearColor White(
        0.92f, 0.95f, 0.98f, 1.0f);

    const FLinearColor Muted(
        0.40f, 0.48f, 0.55f, 1.0f);
}

// ========================================
// INITIALIZATION
// ========================================

void UERInventoryWidget::NativeTick(const FGeometry& Geometry,float DeltaSeconds)
{
    Super::NativeTick(Geometry,DeltaSeconds);
    if(Page63==4)UpdateHeading65();
    Timer63+=DeltaSeconds;
    if(Timer63>.4f){Timer63=0;Update63();Refresh64();}
    if (!AirLabel) return;
    auto* P=GetOwningPlayerPawn();
    auto* Stats=P ? P->FindComponentByClass<UERSurvivalComponent>() : nullptr;
    if (!Stats || !Stats->bUnderwater)
    {
        if (LastAir>=0) AirLabel->SetVisibility(ESlateVisibility::Collapsed);
        LastAir=-1;
        return;
    }
    const int32 Percent=FMath::CeilToInt(100.f*Stats->AirSeconds/45.f);
    if (LastAir==Percent && LastTank==Stats->bUsingTank) return;
    LastAir=Percent;
    LastTank=Stats->bUsingTank;
    const bool Low=Percent<=20;
    AirLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
    AirLabel->SetColorAndOpacity(FSlateColor(Low ? FLinearColor(1.f,.26f,.08f) : FLinearColor(.25f,.85f,1.f)));
    AirLabel->SetText(FText::FromString(FString::Printf(TEXT("%s  %d%%"),
        Low ? TEXT("LOW AIR  |  CLOSE MENU AND RISE") : LastTank ? TEXT("OXYGEN / TANK") : TEXT("OXYGEN"),Percent)));
}

void UERInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if(PageSwitcher)Open63(0);

    RefreshInventory();
}

TSharedRef<SWidget>
UERInventoryWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(
            this,
            TEXT("WidgetTree"));
    }

    if (!WidgetTree->RootWidget)
    {
        BuildInterface();
    }

    return Super::RebuildWidget();
}

void UERInventoryWidget::SetInventoryComponent(
    UERInventoryComponent* NewInventory)
{
    InventoryComponent = NewInventory;

    if (BackpackWidget)
    {
        BackpackWidget->InitializeBackpack(
            this,
            InventoryComponent);
    }

    if (HotbarWidget)
    {
        HotbarWidget->InitializeHotbar(
            this,
            InventoryComponent);
    }

    if (CraftingWidget)
    {
        CraftingWidget->SetInventoryComponent(
            InventoryComponent);
    }

    if (ItemDetailsWidget)
    {
        ItemDetailsWidget->SetInventoryComponent(
            InventoryComponent);
    }

    RefreshInventory();
}

// ========================================
// UI HELPERS
// ========================================

UTextBlock* UERInventoryWidget::CreateText(
    const FString& Text,
    int32 FontSize,
    const FLinearColor& Color)
{
    UTextBlock* TextWidget =
        WidgetTree->ConstructWidget<UTextBlock>();

    TextWidget->SetText(
        FText::FromString(Text));

    TextWidget->SetColorAndOpacity(
        FSlateColor(Color));

    TextWidget->SetFont(
        FCoreStyle::GetDefaultFontStyle(
            TEXT("Regular"),
            FontSize));

    return TextWidget;
}

UBorder* UERInventoryWidget::CreatePanel(
    const FLinearColor& Color,
    float PanelPadding)
{
    UBorder* PanelWidget =
        WidgetTree->ConstructWidget<UBorder>();

    PanelWidget->SetBrushColor(Color);

    PanelWidget->SetPadding(
        FMargin(PanelPadding));

    return PanelWidget;
}

// ========================================
// MAIN INTERFACE
// ========================================

void UERInventoryWidget::BuildInterface()
{
    UBorder* Root =
        CreatePanel(
            ERUI::Background,
            24.0f);

    WidgetTree->RootWidget = Root;

    UScaleBox* ScreenScale =
        WidgetTree->ConstructWidget<UScaleBox>();

    ScreenScale->SetStretch(
        EStretch::ScaleToFit);

    Root->SetContent(ScreenScale);

    USizeBox* ScreenSize =
        WidgetTree->ConstructWidget<USizeBox>();

    ScreenSize->SetWidthOverride(1440.0f);
    ScreenSize->SetHeightOverride(810.0f);

    ScreenScale->SetContent(ScreenSize);

    UVerticalBox* Main =
        WidgetTree->ConstructWidget<UVerticalBox>();

    auto* Frame64=CreatePanel(FLinearColor::White,12);
    Frame64->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.004f,.006f,.009f,.81f),12.f,FLinearColor(.6f,.32f,.048f),1.6f));
    Frame64->SetContent(Main);
    ScreenSize->SetContent(Frame64);

    // ====================================
    // HEADER
    // ====================================

    auto* Top=WidgetTree->ConstructWidget<UHorizontalBox>();
    Main->AddChildToVerticalBox(Top)->SetPadding(FMargin(0,0,0,8));
    auto* Logo=CreateText(TEXT("SURVIVAL"),25,ERUI::White);
    auto* WorldText=CreateText(TEXT("WORLD"),25,FLinearColor(1.f,.26f,.025f));
    for(auto* Word:{Logo,WorldText}){
        Word->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("BoldItalic"),25));
        Word->SetShadowOffset(FVector2D(2,3));
        Word->SetShadowColorAndOpacity(FLinearColor::Black);
        Top->AddChildToHorizontalBox(Word);
    }
    Clock64=CreateText(TEXT(""),15,ERUI::White);
    Clock64->SetJustification(ETextJustify::Right);
    auto* TimeSlot=Top->AddChildToHorizontalBox(Clock64);
    TimeSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    TimeSlot->SetVerticalAlignment(VAlign_Center);
    auto* Nav=WidgetTree->ConstructWidget<UHorizontalBox>();
    Main->AddChildToVerticalBox(Nav)->SetPadding(FMargin(65,0,65,5));
    Tabs63.Reset();
    for(const TCHAR* Title:{TEXT("INVENTORY"),TEXT("CRAFTING"),TEXT("CHARACTER"),TEXT("SKILLS"),TEXT("MAP"),TEXT("TRIBE")})
    {
        auto* Button=WidgetTree->ConstructWidget<UButton>();
        auto* Label=CreateText(Title,14,ERUI::White);
        Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),14));
        // Small line icons drawn in a 24-unit square.
        const int32 K=Tabs63.Num();
        auto* Symbol=UTexture2D::CreateTransient(72,72,PF_B8G8R8A8);
        auto& Bits=Symbol->GetPlatformData()->Mips[0].BulkData;
        auto* Pixels=static_cast<FColor*>(Bits.Lock(LOCK_READ_WRITE));
        for(int32 Y=0;Y<72;++Y)for(int32 X=0;X<72;++X){
            const FVector2D V((X+.5)/3.,(Y+.5)/3.);
            double D=30.;
            auto Stroke=[&](std::initializer_list<FVector2D> Points){
                auto A=*Points.begin();
                for(auto B:Points){
                    auto L=B-A;
                    if(L.SizeSquared()>0.)D=FMath::Min(D,(V-A-L*FMath::Clamp(((V-A)|L)/L.SizeSquared(),0.,1.)).Size());
                    A=B;
                }
            };
            auto Ring=[&](double A,double B,double Radius){D=FMath::Min(D,FMath::Abs((V-FVector2D(A,B)).Size()-Radius));};
            switch(K){
            case 0:Stroke({{4,20},{4,8},{7,5},{17,5},{20,8},{20,20},{4,20}});Stroke({{9,5},{9,2},{15,2},{15,5}});Stroke({{7,18},{7,12},{17,12},{17,18}});Stroke({{5,9},{19,9}});break;
            case 1:Stroke({{2,5},{22,5},{19,10},{15,11},{14,16},{19,19},{5,19},{10,16},{9,11},{5,11},{2,5}});Stroke({{6,8},{20,8}});break;
            case 2:Ring(12,7,4.4);Stroke({{8,12},{3,16},{2,21},{22,21},{21,16},{16,12},{12,16},{8,12}});break;
            case 3:Ring(12,4,2.4);Ring(4,19,2.4);Ring(20,19,2.4);Stroke({{5,16},{12,7},{19,16}});Stroke({{7,19},{17,19}});break;
            case 4:Stroke({{2,6},{9,3},{15,6},{22,3},{22,18},{15,21},{9,18},{2,21},{2,6}});Stroke({{9,3},{9,18}});Stroke({{15,6},{15,21}});break;
            default:Stroke({{10,2},{22,21},{2,21},{14,2}});Stroke({{8,21},{12,13},{16,21}});break;
            }
            Pixels[Y*72+X]=FColor(255,255,255,uint8(255*FMath::Clamp((1.-D)*3.,0.,1.)));
        }
        Bits.Unlock();Symbol->UpdateResource();
        auto* Icon=WidgetTree->ConstructWidget<UImage>();Icon->SetBrushFromTexture(Symbol);
        auto* IconBox=WidgetTree->ConstructWidget<USizeBox>();IconBox->SetWidthOverride(24);IconBox->SetHeightOverride(24);IconBox->SetContent(Icon);
        auto* Group=WidgetTree->ConstructWidget<UHorizontalBox>();
        Group->AddChildToHorizontalBox(IconBox)->SetPadding(FMargin(0,0,10,0));
        Group->AddChildToHorizontalBox(Label)->SetVerticalAlignment(VAlign_Center);
        Button->SetContent(Group);

        auto S=Button->GetStyle();
        S.Normal=FSlateRoundedBoxBrush(FLinearColor::White,5.f,FLinearColor(.53f,.38f,.17f),1.f);
        S.Hovered=FSlateRoundedBoxBrush(FLinearColor::White,5.f,ERUI::Accent,2.f);
        S.Pressed=S.Hovered;
        S.NormalPadding=S.PressedPadding=FMargin(8,7);
        Button->SetStyle(S);
        auto* Slot63=Nav->AddChildToHorizontalBox(Button);
        Slot63->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Slot63->SetPadding(FMargin(2,0));
        Tabs63.Add(Button);
    }
    Tabs63[0]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowInventory);
    Tabs63[1]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowCrafting);
    Tabs63[2]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowCharacter);
    Tabs63[3]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowSkills);
    Tabs63[4]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowMap);
    Tabs63[5]->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowTribe);

    AirLabel=CreateText(TEXT(""),16,ERUI::White);
    AirLabel->SetVisibility(ESlateVisibility::Collapsed);
    Main->AddChildToVerticalBox(AirLabel);
        // ACCENT LINE
    // ====================================

    USizeBox* AccentLine =
        WidgetTree->ConstructWidget<USizeBox>();

    AccentLine->SetHeightOverride(2.0f);

    AccentLine->SetContent(
        CreatePanel(
            ERUI::Accent,
            0.0f));

    Main->AddChildToVerticalBox(
        AccentLine)
        ->SetPadding(
            FMargin(0, 0, 0, 8));

    // ====================================
    // PAGE SWITCHER
    // ====================================

    PageSwitcher =
        WidgetTree->ConstructWidget<UWidgetSwitcher>();

    PageSwitcher->AddChild(
        CreateInventoryPage());

    CraftingWidget =
        CreateWidget<UERCraftingWidget>(
            this,
            UERCraftingWidget::StaticClass());

    if (CraftingWidget)
    {
        CraftingWidget->SetInventoryComponent(
            InventoryComponent);

        CraftingWidget->OnItemCrafted.AddUObject(
            this,
            &UERInventoryWidget::RefreshInventory);

        PageSwitcher->AddChild(
            CraftingWidget);
    }

    Content63=WidgetTree->ConstructWidget<UHorizontalBox>();
    PageSwitcher->AddChild(Content63);
    Main->AddChildToVerticalBox(
        PageSwitcher)
        ->SetSize(
            FSlateChildSize(
                ESlateSizeRule::Fill));

    PageSwitcher->SetActiveWidgetIndex(0);

    // ====================================
    // HOTBAR WIDGET
    // ====================================

    HotbarWidget =
        CreateWidget<UERHotbarWidget>(
            this,
            UERHotbarWidget::StaticClass());

    if (HotbarWidget)
    {
        HotbarWidget->InitializeHotbar(
            this,
            InventoryComponent);

        Main->AddChildToVerticalBox(
            HotbarWidget)
            ->SetPadding(
                FMargin(0, 8, 0, 0));
    }

    // ====================================
    // FOOTER
    // ====================================

    Footer63=CreateText(TEXT(""),13,ERUI::Muted);
    Main->AddChildToVerticalBox(Footer63)->SetPadding(FMargin(0,10,0,0));
    Open63(0);
    RefreshInventory();
}

// ========================================
// INVENTORY PAGE
// ========================================

UHorizontalBox*
UERInventoryWidget::CreateInventoryPage()
{
    UHorizontalBox* Content =
        WidgetTree->ConstructWidget<UHorizontalBox>();

    // ====================================
    // BACKPACK WIDGET
    // ====================================

    BackpackWidget =
        CreateWidget<UERBackpackWidget>(
            this,
            UERBackpackWidget::StaticClass());

    if (BackpackWidget)
    {
        BackpackWidget->InitializeBackpack(
            this,
            InventoryComponent);

        UHorizontalBoxSlot* BackpackLayout =
            Content->AddChildToHorizontalBox(
                BackpackWidget);

        FSlateChildSize BackpackSize(
            ESlateSizeRule::Fill);

        BackpackSize.Value = 1.62f;

        BackpackLayout->SetSize(
            BackpackSize);

        BackpackLayout->SetPadding(
            FMargin(0, 0, 12, 0));
    }

    // ====================================
    // CHARACTER AND ITEM DETAILS
    // ====================================

    auto Add=[&](UWidget* Element,float Width){
        auto* Wrap=CreatePanel(ERUI::Panel,9);
        Wrap->SetBrushColor(FLinearColor::White);
        Wrap->SetBrush(FSlateRoundedBoxBrush(ERUI::Panel,8.f,FLinearColor(.47f,.29f,.08f),1.f));
        Wrap->SetContent(Element);
        auto* Section=Content->AddChildToHorizontalBox(Wrap);
        FSlateChildSize Scale(ESlateSizeRule::Fill);Scale.Value=Width;
        Section->SetSize(Scale);
        Section->SetPadding(FMargin(2,0));
    };
    EquipmentWidget=CreateWidget<UEREquipmentWidget>(this,UEREquipmentWidget::StaticClass());
    Add(EquipmentWidget,.45f);
    Add(CreateCharacterPanel(),1.1f);
    auto* Side=WidgetTree->ConstructWidget<UVerticalBox>();
    Add(Side,.98f);
    Status64=WidgetTree->ConstructWidget<UVerticalBox>();
    Side->AddChildToVerticalBox(Status64)->SetPadding(FMargin(11,8));
    auto Header64=[&](FString Title){
        auto* Label=CreateText(Title,16,ERUI::Accent);
        Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),16));
        Status64->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,7,0,6));
    };
    Header64(TEXT("SURVIVOR"));
    Level64=CreateText(TEXT(""),14,ERUI::White);
    Status64->AddChildToVerticalBox(Level64);
    auto Bar=[&](FLinearColor Color){
        auto* Gauge=WidgetTree->ConstructWidget<UProgressBar>();
        auto Style=Gauge->GetWidgetStyle();
        Style.BackgroundImage=FSlateRoundedBoxBrush(FLinearColor(.048f,.045f,.042f),3.f);
        Style.FillImage=FSlateRoundedBoxBrush(FLinearColor::White,3.f);
        Gauge->SetWidgetStyle(Style);
        Gauge->SetFillColorAndOpacity(Color);
        auto* Box=WidgetTree->ConstructWidget<USizeBox>();
        Box->SetHeightOverride(8);Box->SetContent(Gauge);
        Status64->AddChildToVerticalBox(Box)->SetPadding(FMargin(0,4,0,7));
        Bars64.Add(Gauge);
    };
    Bar(ERUI::Accent);
    Header64(TEXT("STATUS"));
    const FLinearColor Palette[]={FLinearColor(.91f,.04f,.035f),FLinearColor(.15f,.76f,.065f),ERUI::Accent,FLinearColor(.02f,.51f,.98f)};
    for(const auto& Tint:Palette){
        auto* Value=CreateText(TEXT(""),13,ERUI::White);
        Status64->AddChildToVerticalBox(Value);
        Values64.Add(Value);
        Bar(Tint);
    }
    Weather64=CreateText(TEXT(""),13,ERUI::Muted);
    Status64->AddChildToVerticalBox(Weather64)->SetPadding(FMargin(0,5));
    Header64(TEXT("ATTRIBUTES"));
    auto* Attr=CreateText(TEXT(""),13,ERUI::White);
    Values64.Add(Attr);
    Status64->AddChildToVerticalBox(Attr)->SetPadding(FMargin(0,0,0,10));
    auto* Manage=WidgetTree->ConstructWidget<UButton>();
    Manage->SetContent(CreateText(TEXT("+   Train skills"),14,ERUI::Accent));
    Manage->SetBackgroundColor(ERUI::ItemBackground);
    Manage->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowSkills);
    Status64->AddChildToVerticalBox(Manage);
    Details64=WidgetTree->ConstructWidget<UScrollBox>();
    Side->AddChildToVerticalBox(Details64)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Back=WidgetTree->ConstructWidget<UButton>();
    Back->SetContent(CreateText(TEXT("<   Survivor status"),14,ERUI::Accent));
    Back->SetBackgroundColor(ERUI::ItemBackground);
    Back->OnClicked.AddDynamic(this,&UERInventoryWidget::Back64);
    Details64->AddChild(Back);
    ItemDetailsWidget=CreateWidget<UERItemDetailsWidget>(this,UERItemDetailsWidget::StaticClass());
    ItemDetailsWidget->SetInventoryComponent(InventoryComponent);
    Details64->AddChild(ItemDetailsWidget);
    Back64();
    return Content;
}

// ========================================
// CHARACTER PANEL
// ========================================

UVerticalBox*
UERInventoryWidget::CreateCharacterPanel()
{
    UVerticalBox* CharacterPanel =
        WidgetTree->ConstructWidget<UVerticalBox>();

    // ====================================
    // CHARACTER PREVIEW WIDGET
    // ====================================

    CharacterPreviewWidget =
        CreateWidget<UERCharacterPreviewWidget>(
            this,
            UERCharacterPreviewWidget::StaticClass());

    if (CharacterPreviewWidget)
    {
        CharacterPreviewWidget->SetCharacterName(
            TEXT("SURVIVOR"));

        CharacterPreviewWidget->SetCharacterLevel(
            1);

        UVerticalBoxSlot* PreviewLayout =
            CharacterPanel->AddChildToVerticalBox(
                CharacterPreviewWidget);

        FSlateChildSize PreviewSize(
            ESlateSizeRule::Fill);

        PreviewSize.Value = 2.4f;

        PreviewLayout->SetSize(
            PreviewSize);

        PreviewLayout->SetPadding(
            FMargin(0, 0, 0, 12));
    }

    // ====================================
    // ITEM DETAILS WIDGET
    // ====================================

    return CharacterPanel;
}

// ========================================
// NAVIGATION
// ========================================

void UERInventoryWidget::ShowInventory(){Open63(0); RefreshInventory();}
void UERInventoryWidget::ShowCrafting(){Open63(1); CraftingWidget->SetInventoryComponent(InventoryComponent); CraftingWidget->RefreshCrafting();}
void UERInventoryWidget::ShowCharacter(){Open63(2);}
void UERInventoryWidget::ShowSkills(){Open63(3);}
void UERInventoryWidget::ShowMap(){Open63(4);}
void UERInventoryWidget::ShowTribe(){Open63(5);}
void UERInventoryWidget::RunTraining(){Train63(0);}
void UERInventoryWidget::FoodTraining(){Train63(1);}
void UERInventoryWidget::WaterTraining(){Train63(2);}
void UERInventoryWidget::Train63(int32 Index)
{
    auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
    if(!P || !P->HasAuthority())return;
    auto& T=P->Training63;
    if(T.X+T.Y+T.Z<P->Progression.Level()-1 && T[Index]<10)++T[Index];
    ShowSkills();
}
void UERInventoryWidget::ResetTraining()
{
    if(auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());P && P->HasAuthority())P->Training63=FIntVector::ZeroValue;
    ShowSkills();
}
void UERInventoryWidget::SaveTribe()
{
    auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
    if(!P || !Name63 || !P->HasAuthority())return;
    FString Value=Name63->GetText().ToString().TrimStartAndEnd().Left(24);
    if(Value.IsEmpty()){Name63->SetHintText(FText::FromString(TEXT("Enter a name first")));return;}
    P->Tribe63=Value;
    ShowTribe();
}
void UERInventoryWidget::MarkCamp()
{
    if(auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());P && P->HasAuthority() && !P->Tribe63.IsEmpty())
    {
        P->Camp63=P->GetActorLocation();
        P->bCamp63=true;
        ShowMap();
    }
}
void UERInventoryWidget::LeaveTribe()
{
    if(auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());P && P->HasAuthority()){
        P->Tribe63.Empty();P->bCamp63=false;
    }
    ShowTribe();
}
namespace ERChart65
{
    // Same axes as the atlas raster: right = -Y, down = +X. Input in cm.
    FVector2D Project(const FVector& Point)
    {
        return FVector2D(285.,285.)+FVector2D(-Point.Y,Point.X).ClampAxes(-800000.,800000.)*(570./1600000.);
    }
}
void UERInventoryWidget::UpdateHeading65()
{
    auto* P=GetOwningPlayerPawn();
    auto* PC=GetOwningPlayer();
    if(!P || !PC || !Marker63 || !Heading65)return;
    const auto At=ERChart65::Project(P->GetActorLocation());
    const auto Look=FRotator(0,PC->GetControlRotation().Yaw,0).Vector();
    Marker63->SetPosition(At);
    Heading65->SetRenderTransformAngle(float(FMath::RadiansToDegrees(FMath::Atan2(-Look.Y,-Look.X))));
}
void UERInventoryWidget::Update63()
{
    auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
    if(!P || !Live63)return;
    const auto V=P->GetActorLocation()/100.;
    FString Line=FString::Printf(TEXT("X  %+.0f m     Y  %+.0f m     Altitude  %.0f m"),V.X,V.Y,V.Z);
    if(Page63==2 && P->SurvivalComponent){
        const auto* S=P->SurvivalComponent.Get();
        Line=FString::Printf(TEXT("Health    %.0f     /     Stamina    %.0f\n\nFood       %.0f     /     Water        %.0f"),S->Health,S->Stamina,S->Hunger,S->Thirst);
    }
    if(Page63==4){
        if(P->bCamp63)Line+=FString::Printf(TEXT("\n\nCamp    %.0f m away"),FVector::Dist2D(P->Camp63,P->GetActorLocation())/100.);
        UpdateHeading65();
    }
    Live63->SetText(FText::FromString(Line));
}
void UERInventoryWidget::Open63(int32 Index)
{
    if(!PageSwitcher || !Content63 || Tabs63.Num()!=6)return;
    Page63=Index;
    if(Index==0)Back64();
    Refresh64();
    for(int32 I=0;I<6;++I){
        auto Style=Tabs63[I]->GetStyle();
        Style.Normal=FSlateRoundedBoxBrush(I==Index?FLinearColor(.115f,.047f,.005f):ERUI::ItemBackground,5.f,I==Index?ERUI::Accent:FLinearColor(.16f,.14f,.11f),I==Index?2.f:1.f);
        Style.Hovered=FSlateRoundedBoxBrush(FLinearColor(.085f,.046f,.012f),5.f,ERUI::Accent,2.f);
        Style.Pressed=Style.Hovered;
        Tabs63[I]->SetStyle(Style);
        auto* Group=CastChecked<UHorizontalBox>(Tabs63[I]->GetContent());
        CastChecked<UTextBlock>(Group->GetChildAt(1))->SetColorAndOpacity(FSlateColor(I==Index?ERUI::Accent:ERUI::White));
        Tabs63[I]->SetColorAndOpacity(I==Index?ERUI::Accent:ERUI::White);
    }
    PageSwitcher->SetActiveWidgetIndex(FMath::Min(Index,2));
    HotbarWidget->SetVisibility(Index<2?ESlateVisibility::Visible:ESlateVisibility::Collapsed);
    Footer63->SetText(FText::FromString(Index==0?TEXT("[ I ]   Close        [ LMB ]   Select        Drag to move or assign        [ RMB ]   Remove shortcut"):TEXT("[ I ]   Close        /        SurvivalWorld")));
    Content63->ClearChildren();
    Name63=nullptr;Live63=nullptr;Marker63=nullptr;Heading65=nullptr;
    auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
    if(Index<2 || !P)return;
    auto Column=[&](float Width){
        auto* Box=WidgetTree->ConstructWidget<UVerticalBox>();
        auto* Panel63=CreatePanel(ERUI::Panel,30);
        Panel63->SetContent(Box);
        auto* Layout=Content63->AddChildToHorizontalBox(Panel63);
        FSlateChildSize Size(ESlateSizeRule::Fill); Size.Value=Width;
        Layout->SetSize(Size);Layout->SetPadding(FMargin(5,0));
        return Box;
    };
    auto* Left=Column(Index==4?1.f:.85f);
    auto* Right=Column(1.f);
    auto Line=[&](UVerticalBox* Box,FString Value,int32 Size,FLinearColor Color){
        auto* Label=CreateText(Value,Size,Color);
        Box->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,0,0,16));
        return Label;
    };
    auto Action=[&](UVerticalBox* Box,FString Label){
        auto* Button=WidgetTree->ConstructWidget<UButton>();
        Button->SetBackgroundColor(FLinearColor(.04f,.16f,.17f));
        Button->SetContent(CreateText(Label,15,ERUI::White));
        auto Style=Button->GetStyle();Style.NormalPadding=Style.PressedPadding=FMargin(8,7);Button->SetStyle(Style);
        Box->AddChildToVerticalBox(Button)->SetPadding(FMargin(0,0,0,14));
        return Button;
    };
    auto Meter=[&](UVerticalBox* Box,float Fraction){
        auto* Bar=WidgetTree->ConstructWidget<UProgressBar>();
        Bar->SetFillColorAndOpacity(FLinearColor(.1f,.66f,.54f));
        Bar->SetPercent(Fraction);
        auto* Size=WidgetTree->ConstructWidget<USizeBox>(); Size->SetHeightOverride(8);Size->SetContent(Bar);
        Box->AddChildToVerticalBox(Size)->SetPadding(FMargin(0,0,0,22));
    };
    const int32 XP=P->Progression.Experience;
    const int32 Level=P->Progression.Level();
    const auto& T=P->Training63;
    if(Index==2){
        Line(Left,TEXT("01    /    SURVIVOR"),15,ERUI::Accent);
        auto* Portrait=CreateWidget<UERCharacterPreviewWidget>(this,UERCharacterPreviewWidget::StaticClass());
        Left->AddChildToVerticalBox(Portrait)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Portrait->SetCharacterLevel(Level);
        if(P->EquipmentView)if(auto* Image=P->EquipmentView->Inspect(NAME_None,true,0.f))Portrait->SetPreviewRenderTarget(Image);
        Portrait->RefreshCharacterPreview();
        Line(Right,TEXT("FIELD STATUS"),15,ERUI::Accent);
        Line(Right,FString::Printf(TEXT("Level %d    /    %d XP"),Level,XP),27,ERUI::White);
        Meter(Right,Level==100?1.f:(XP%100)/100.f);
        Live63=Line(Right,TEXT(""),18,ERUI::White);
        if(InventoryComponent){
            Line(Right,TEXT("PACK WEIGHT"),14,ERUI::Accent);
            Line(Right,FString::Printf(TEXT("%.1f  /  %.1f kg"),InventoryComponent->WeightGrams()/1000.,InventoryComponent->CapacityGrams()/1000.),20,ERUI::White);
            Meter(Right,float(InventoryComponent->WeightGrams())/InventoryComponent->CapacityGrams());
        }
        Line(Right,P->Tribe63.IsEmpty()?TEXT("Independent survivor"):P->Tribe63,17,ERUI::Muted);
        Action(Right,TEXT("View skills"))->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowSkills);
    }
    if(Index==3){
        const int32 Free=Level-1-T.X-T.Y-T.Z;
        Line(Left,TEXT("TRAINING    /    LEVEL ")+FString::FromInt(Level),16,ERUI::Accent);
        Line(Left,FString::Printf(TEXT("%d available points"),Free),28,ERUI::White);
        Line(Left,Level==100?TEXT("Maximum level"):FString::Printf(TEXT("%d XP until the next point"),100-XP%100),16,ERUI::Muted);
        Meter(Left,Level==100?1.f:(XP%100)/100.f);
        Line(Left,TEXT("Earn XP by gathering resources.\nOne point per level. Ten ranks per skill."),15,ERUI::White);
        auto* Reset=Action(Left,TEXT("Refund all skill points"));Reset->SetIsEnabled(T.X+T.Y+T.Z>0);
        Reset->OnClicked.AddDynamic(this,&UERInventoryWidget::ResetTraining);
        const TCHAR* Labels[]={TEXT("Endurance    /    stamina recovery"),TEXT("Nutrition    /    slower hunger"),TEXT("Hydration    /    slower thirst")};
        for(int32 I=0;I<3;++I){
            Line(Right,FString::Printf(TEXT("%s      +%d%%"),Labels[I],T[I]*3),17,ERUI::White);
            Meter(Right,T[I]/10.f);
            auto* Button=Action(Right,FString::Printf(TEXT("Train    +3%%          Rank %d / 10"),T[I]));
            Button->SetIsEnabled(Free>0 && T[I]<10 && P->HasAuthority());
            if(I==0)Button->OnClicked.AddDynamic(this,&UERInventoryWidget::RunTraining);
            if(I==1)Button->OnClicked.AddDynamic(this,&UERInventoryWidget::FoodTraining);
            if(I==2)Button->OnClicked.AddDynamic(this,&UERInventoryWidget::WaterTraining);
        }
    }
    if(Index==4){
        Line(Left,TEXT("SOUTH COAST    /    REGIONAL CHART"),14,ERUI::Accent);
        auto* Chart=WidgetTree->ConstructWidget<UCanvasPanel>();
        auto* Frame=WidgetTree->ConstructWidget<USizeBox>();Frame->SetHeightOverride(570);Frame->SetContent(Chart);
        Left->AddChildToVerticalBox(Frame);
        auto Plot=[&](UWidget* W,double X,double Y,double Width,double Height){
            auto* Point=Chart->AddChildToCanvas(W);
            Point->SetPosition(FVector2D(X,Y));Point->SetSize(FVector2D(Width,Height));return Point;
        };
        if(!Atlas63){
            Atlas63=UTexture2D::CreateTransient(512,512,PF_B8G8R8A8);
            auto& Data=Atlas63->GetPlatformData()->Mips[0].BulkData;
            auto* Pixels=static_cast<FColor*>(Data.Lock(LOCK_READ_WRITE));
            for(int32 J=0;J<512;++J)for(int32 I=0;I<512;++I){
                double X=(J-256)*31.25,Y=(256-I)*31.25;
                double BX=X+147*sin(Y*.002)+64*cos(Y*.007),BY=Y+245*sin(X*.001)+63*sin(X*.005);
                FColor C=X<-4300+180*sin(Y*.0017)+73*cos(Y*.004)?FColor(23,69,90):
                    BX>3500 && BY<-3000?FColor(110,53,43):BY<-3150?FColor(82,119,145):
                    BX>3500?FColor(139,96,59):BY>2200 && BX<650?FColor(24,89,72):
                    FMath::Square(X-1600)+FMath::Square(Y-1850)<1550000?FColor(81,77,87):FColor(61,97,72);
                int32 Shade=int32(14*FMath::PerlinNoise2D(FVector2D(I*.05,J*.05)))+(I%64==0||J%64==0?18:0);
                Pixels[J*512+I]=FColor(C.R+Shade,C.G+Shade,C.B+Shade);
            }
            Data.Unlock();Atlas63->UpdateResource();
        }
        auto* Map=WidgetTree->ConstructWidget<UImage>();Map->SetBrushFromTexture(Atlas63);
        Plot(Map,0,0,570,570);
        auto Tag=[&](const TCHAR* Label,int X,int Y){Plot(CreateText(Label,12,ERUI::White),X,Y,155,25);};
        Tag(TEXT("South Coast"),230,66);Tag(TEXT("Frostlands"),430,222);Tag(TEXT("Pine Valley"),268,216);
        Tag(TEXT("Lost City"),181,340);Tag(TEXT("Primal Jungle"),38,213);Tag(TEXT("Badlands"),174,466);Tag(TEXT("Volcanic Zone"),422,466);
        if(P->bCamp63)Plot(CreatePanel(ERUI::Accent,0),ERChart65::Project(P->Camp63).X,ERChart65::Project(P->Camp63).Y,18,18)->SetAlignment(FVector2D(.5,.5));
        if(!Compass65){
            constexpr int32 N=144;
            Compass65=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8);
            auto& Buffer=Compass65->GetPlatformData()->Mips[0].BulkData;
            auto* Out=static_cast<FColor*>(Buffer.Lock(LOCK_READ_WRITE));
            for(int32 J=0;J<N;++J)for(int32 I=0;I<N;++I){
                const double X=FMath::Abs((I+.5)/3.-24.),Y=(J+.5)/3.-24.;
                const double Radius=FMath::Sqrt(X*X+Y*Y);
                const double Edge=FMath::Min((Y+21.)*.54-X, -9.-Y+.42*X);
                FColor Pixel=FColor::Transparent;
                if(Radius<7. || Edge>-1.2)Pixel=FColor(9,17,23);
                if(Edge>0.)Pixel=FColor(255,215,95);
                if(Radius<5.)Pixel=FColor::White;
                Out[J*N+I]=Pixel;
            }
            Buffer.Unlock();Compass65->UpdateResource();
        }
        Heading65=WidgetTree->ConstructWidget<UImage>();
        Heading65->SetBrushFromTexture(Compass65);
        Heading65->SetRenderTransformPivot(FVector2D(.5,.5));
        Heading65->SetVisibility(ESlateVisibility::HitTestInvisible);
        Marker63=Plot(Heading65,285,285,48,48);Marker63->SetAlignment(FVector2D(.5,.5));
        Line(Right,TEXT("SurvivalWorld  /  MAIN WORLD"),15,ERUI::Accent);
        Line(Right,TEXT("Your position"),28,ERUI::White);
        Live63=Line(Right,TEXT(""),16,ERUI::White);
        Line(Right,TEXT("White dot    /    Your location\nGold arrow    /    View direction\nGold square    /    Tribe camp\n\nApproximate biome boundaries\nEach grid square spans 2 km. South is up."),15,ERUI::Muted);
        Action(Right,TEXT("Manage camp"))->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowTribe);
    }
    if(Index==5){
        const bool Joined=!P->Tribe63.IsEmpty();
        Line(Left,TEXT("TRIBE    /    LOCAL PROFILE"),15,ERUI::Accent);
        Line(Left,Joined?P->Tribe63:FString(TEXT("Create a tribe")),23,ERUI::White);
        Name63=WidgetTree->ConstructWidget<UEditableTextBox>();
        Name63->SetHintText(FText::FromString(TEXT("Tribe name (24 characters)")));
        Name63->SetText(FText::FromString(P->Tribe63));
        auto InputStyle=Name63->GetWidgetStyle(); InputStyle.SetForegroundColor(FLinearColor(.01f,.02f,.03f)); InputStyle.TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),18)); Name63->SetWidgetStyle(InputStyle);
        Left->AddChildToVerticalBox(Name63)->SetPadding(FMargin(0,0,0,18));
        Action(Left,Joined?TEXT("Rename tribe"):TEXT("Create tribe"))->OnClicked.AddDynamic(this,&UERInventoryWidget::SaveTribe);
        if(Joined){
            Action(Left,TEXT("Set camp here and view map"))->OnClicked.AddDynamic(this,&UERInventoryWidget::MarkCamp);
            Action(Left,TEXT("Leave tribe and clear camp"))->OnClicked.AddDynamic(this,&UERInventoryWidget::LeaveTribe);
        }
        Line(Right,TEXT("MEMBERS"),15,ERUI::Accent);
        Line(Right,Joined?TEXT("01    /    You     •     Founder"):TEXT("No members yet"),20,ERUI::White);
        Line(Right,TEXT("Local survival only. Online invitations are unavailable."),14,ERUI::Muted);
        Line(Right,TEXT("CURRENT LOCATION"),14,ERUI::Accent);
        Live63=Line(Right,TEXT(""),16,ERUI::White);
        Action(Right,TEXT("View map"))->OnClicked.AddDynamic(this,&UERInventoryWidget::ShowMap);
    }
    Update63();
}


// REFRESH ALL INVENTORY WIDGETS
// ========================================

void UERInventoryWidget::RefreshInventory()
{
    if (BackpackWidget)
    {
        BackpackWidget->SelectSlot(
            SelectedSlotIndex);

        BackpackWidget->RefreshBackpack();

        SelectedSlotIndex =
            BackpackWidget->GetSelectedSlotIndex();
    }

    UpdateSelectedItem();

    RefreshHotbar();

    if (CraftingWidget)
    {
        CraftingWidget->RefreshCrafting();
    }

    if (EquipmentWidget)
    {
        if (InventoryComponent)
        {
            for (FName K : {FName(TEXT("Head")),FName(TEXT("Chest")),FName(TEXT("Hands")),FName(TEXT("Legs"))})
            {
                FString Wearing;
                for (const auto& P:InventoryComponent->Clothing)
                {
                    const FName Display=(P.Key==TEXT("Torso") || P.Key==TEXT("Outer"))?FName(TEXT("Chest")):
                        P.Key==TEXT("Face")?FName(TEXT("Head")):P.Key;
                    if (Display==K)
                    {
                        if (!Wearing.IsEmpty()) Wearing+=TEXT(" + ");
                        Wearing+=FName::NameToDisplayString(P.Value.ToString(),false);
                    }
                }
                if (Wearing.IsEmpty()) EquipmentWidget->ClearEquipmentItem(K);
                else EquipmentWidget->SetEquipmentItem(K,Wearing);
            }
        }
        FString Back;
        if (InventoryComponent && InventoryComponent->HasBackpack())
            Back=InventoryComponent->bLargePack ? TEXT("Expedition Pack") : TEXT("Woven Pack");
        if (InventoryComponent && InventoryComponent->Clothing.FindRef(TEXT("Air"))==TEXT("DiveTank"))
            Back+=Back.IsEmpty() ? TEXT("Dive Tank") : TEXT(" + Dive Tank");
        if (Back.IsEmpty()) EquipmentWidget->ClearEquipmentItem(TEXT("Backpack"));
        else EquipmentWidget->SetEquipmentItem(TEXT("Backpack"),Back);
        if (InventoryComponent && InventoryComponent->HasBoots())
            EquipmentWidget->SetEquipmentItem(TEXT("Feet"),TEXT("Trail Boots [J]"));
        else EquipmentWidget->ClearEquipmentItem(TEXT("Feet"));
    }

    if (CharacterPreviewWidget)
    {
        if (auto* Player=Cast<AERCharacter>(GetOwningPlayerPawn()))
        {
            CharacterPreviewWidget->SetCharacterLevel(Player->Progression.Level());
            if (auto* RT=Player->EquipmentView->Inspect(NAME_None,true,0.f))
                CharacterPreviewWidget->SetPreviewRenderTarget(RT);
        }
        CharacterPreviewWidget->RefreshCharacterPreview();
    }
}

// ========================================
// INVENTORY SELECTION
// ========================================

void UERInventoryWidget::SelectSlot(
    int32 Index)
{
    if(Status64 && Details64 && InventoryComponent && InventoryComponent->InventorySlots.IsValidIndex(Index) && !InventoryComponent->InventorySlots[Index].ItemID.IsNone()){
        Status64->SetVisibility(ESlateVisibility::Collapsed);
        Details64->SetVisibility(ESlateVisibility::Visible);
    }else Back64();
    SelectedSlotIndex = Index;

    if (BackpackWidget)
    {
        BackpackWidget->SelectSlot(Index);

        SelectedSlotIndex =
            BackpackWidget->GetSelectedSlotIndex();
    }

    UpdateSelectedItem();
}

void UERInventoryWidget::UpdateSelectedItem()
{
    if (ItemDetailsWidget)
    {
        ItemDetailsWidget->SelectItem(
            SelectedSlotIndex);
    }
}

// ========================================
// HOTBAR
// ========================================

void UERInventoryWidget::RefreshHotbar()
{
    if (HotbarWidget)
    {
        HotbarWidget->RefreshHotbar();
    }
}

void UERInventoryWidget::SelectHotbarSlot(
    int32 Index)
{
    if (HotbarWidget)
    {
        HotbarWidget->SelectHotbarSlot(
            Index);
    }
    else if (InventoryComponent)
    {
        InventoryComponent->SelectHotbarSlot(
            Index);
    }
}

// ========================================
// INVENTORY DRAG AND DROP
// ========================================

bool UERInventoryWidget::MoveInventoryItem(
    int32 FromIndex,
    int32 ToIndex)
{
    if (InventoryComponent &&
        InventoryComponent->MoveItem(
            FromIndex,
            ToIndex))
    {
        SelectedSlotIndex = ToIndex;

        RefreshInventory();

        return true;
    }

    return false;
}

// ========================================
// ASSIGN TO HOTBAR
// ========================================

bool UERInventoryWidget::AssignToHotbar(
    int32 InventoryIndex,
    int32 HotbarIndex)
{
    if (InventoryComponent &&
        InventoryComponent
        ->AssignInventorySlotToHotbar(
            InventoryIndex,
            HotbarIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

// ========================================
// MOVE HOTBAR SHORTCUT
// ========================================

bool UERInventoryWidget::MoveHotbarShortcut(
    int32 FromIndex,
    int32 ToIndex)
{
    if (InventoryComponent &&
        InventoryComponent->MoveHotbarItem(
            FromIndex,
            ToIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

// ========================================
// REMOVE HOTBAR SHORTCUT
// ========================================

bool UERInventoryWidget::RemoveHotbarShortcut(
    int32 HotbarIndex)
{
    if (InventoryComponent &&
        InventoryComponent->ClearHotbarSlot(
            HotbarIndex))
    {
        RefreshHotbar();

        return true;
    }

    return false;
}

void UERInventoryWidget::SlotAction(int32 BagIndex,bool Split,bool Store,bool Drop)
{
    if (!InventoryComponent || !InventoryComponent->InventorySlots.IsValidIndex(BagIndex)) return;
    const auto Item=InventoryComponent->InventorySlots[BagIndex];
    if (Item.IsEmpty()) return;
    if (Drop) InventoryComponent->DropStack(BagIndex);
    else if (Split) InventoryComponent->SplitStack(BagIndex,Item.Quantity/2);
    else if (Store) InventoryComponent->StoreStack(BagIndex);
    else InventoryComponent->ToggleGear(Item.ItemID);
    RefreshInventory();
}

void UERInventoryWidget::Back64()
{
    if(Status64)Status64->SetVisibility(ESlateVisibility::Visible);
    if(Details64)Details64->SetVisibility(ESlateVisibility::Collapsed);
}
void UERInventoryWidget::Refresh64()
{
    auto* P=Cast<AERCharacter>(GetOwningPlayerPawn());
    if(!P || !P->SurvivalComponent || !Clock64 || Bars64.Num()!=5 || Values64.Num()!=5)return;
    const auto* S=P->SurvivalComponent.Get();
    const int32 Minutes=FMath::FloorToInt(GetWorld()->GetTimeSeconds()*.8+426.);
    Clock64->SetText(FText::FromString(FString::Printf(TEXT("DAY  %02d      /      %02d:%02d       |       %.0f °C"),1+Minutes/1440,(Minutes/60)%24,Minutes%60,S->AmbientCelsius)));
    if(Page63!=0)return;
    const int32 XP=P->Progression.Experience;
    Level64->SetText(FText::FromString(FString::Printf(TEXT("LEVEL %d             %d / %d XP"),P->Progression.Level(),XP,FMath::Min(9900,P->Progression.Level()*100))));
    Bars64[0]->SetPercent(XP>=9900?1.f:XP%100/100.f);
    const float Stats[]={S->Health,S->Stamina,S->Hunger,S->Thirst};
    const TCHAR* Names[]={TEXT("Health"),TEXT("Stamina"),TEXT("Food"),TEXT("Water")};
    for(int32 I=0;I<4;++I){
        Bars64[I+1]->SetPercent(Stats[I]/100.f);
        Values64[I]->SetText(FText::FromString(FString::Printf(TEXT("%s                 %.0f / 100"),Names[I],Stats[I])));
    }
    Weather64->SetText(FText::FromString(FString::Printf(TEXT("Temperature    %.0f °C      Rain    %.0f%%"),S->AmbientCelsius,S->RainIntensity*100.f)));
    const auto T=P->Training63;
    Values64[4]->SetText(FText::FromString(FString::Printf(TEXT("Endurance      %d / 10\nNutrition          %d / 10\nHydration        %d / 10"),T.X,T.Y,T.Z)));
}

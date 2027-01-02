#include "ERWeatherSubsystem.h"
#include "Gameplay/SaveSystem/SWSession.h"
#include "ERResourceNode.h"
#include "ERSurvivalComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "ERVolcanicVent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PhysicsVolume.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/AutomationTest.h"

namespace
{
TAutoConsoleVariable<int32> WeatherMode(TEXT("er.Weather.Mode"),-1,TEXT("-1 auto 0 clear 1 rain 2 thunder 3 snow 4 blizzard 5 dust 6 ash 7 surge"));
struct Forecast { int32 Mode; float Celsius; };
Forecast LocalWeather(float X,float Y,float Chance)
{
    const float Coast=-4300+180*sin(Y*.0017)+73*cos(Y*.004)+24*sin(Y*.011)+8*cos(Y*.023);
    const float BX=X+147*sin(Y*.002)+64*cos(Y*.007);
    const float BY=Y+245*sin(X*.001)+63*sin(X*.005);
    if(X<Coast+300) return {Chance<.09?2:Chance<.31?1:0,23};
    if(BX>3500 && BY<-3000) return {Chance<.28?6:0,34};
    if(BY<-3150) return {Chance<.13?4:Chance<.58?3:0,-9};
    if(BX>3500) return {Chance<.17?5:Chance>.96?2:0,32};
    if(BY>2200 && BX<650) return {Chance<.16?2:Chance<.56?1:0,28};
    return {Chance<.07?2:Chance<.31?1:0,20};
}
}

void UERWeatherSubsystem::Tick(float Dt)
{
    auto* W=GetWorld();
    if(!W || (!Ready && !W->GetMapName().EndsWith(TEXT("ER_MainWorld")))) return;
    auto* PC=W->GetFirstPlayerController();
    if(!PC || !PC->IsLocalController() || !PC->GetPawn()) return;
    if(!Ready)
    {
        Surge=-FMath::FRandRange(2100.f,3900.f);
        Bolt=3;
        Volume=W->SpawnActor<APostProcessVolume>();
        auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/World/Weather38/M_ER38_Weather.M_ER38_Weather"));
        if(Volume && Mat)
        {
            FX=UMaterialInstanceDynamic::Create(Mat,this);
            Volume->bUnbound=true;
            Volume->Priority=50;
            Volume->Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f,FX));
        }
        Ready=true;
        UE_LOG(LogTemp,Display,TEXT("WX38 FX %d"),FX!=nullptr);
    }
    auto* Session=Cast<USWSession>(W->GetGameInstance());
    const int32 Forced=Session && Session->Active && !Session->Climate ? 0 : WeatherMode.GetValueOnGameThread();
    if((Timer-=Dt)<=0) { Timer=FMath::FRandRange(90.f,230.f); Roll=FMath::FRand(); }
    FVector Eye;
    FRotator View;
    PC->GetPlayerViewPoint(Eye,View);
    const auto F=LocalWeather(Eye.X*.01,Eye.Y*.01,Roll);
    const bool Winter61=FMath::Sin(2.f*PI*W->GetTimeSeconds()/28800.f)<-.59f;
    const int32 M=Forced<0?(Winter61 && F.Celsius<=20 && (F.Mode==1 || F.Mode==2)?3:F.Mode):Forced;
    if((Cover-=Dt)<=0)
    {
        Cover=.25f;
        const auto* Water=PC->GetPawn()->GetPhysicsVolume();
        Sheltered=(Water && Water->bWaterVolume && Water->EncompassesPoint(Eye)) ||
            W->LineTraceTestByChannel(Eye,Eye+FVector(0,0,3500),ECC_Visibility,FCollisionQueryParams(NAME_None,false,PC->GetPawn()));
    }
    Temperature=F.Celsius-(M==4?10:M==2?4:0);
    Wet=Sheltered?0:M==1?.55f:M==2?1.f:0;
    Nature61(Dt,M,Eye);
    const float Targets[]={Wet,float(M==3||M==4),float(M==5),(M==6 ? .34f : 0.f),float(M==2||M==4||M==5),0};
    static const FName Names[]={TEXT("RainAmt"),TEXT("SnowAmt"),TEXT("DustAmt"),TEXT("AshAmt"),TEXT("StormAmt"),TEXT("FlashAmt")};
    Flash=FMath::Max(0.f,Flash-Dt*2);
    if(M==2 && !Sheltered && (Bolt-=Dt)<=0)
    {
        Bolt=FMath::FRandRange(12.f,25.f);
        Flash=.43f;
        Delay=1.4f;
    }
    if(Thunder && (SoundTime-=Dt)<=0) { Thunder->Stop(); Thunder=nullptr; }
    if(Delay>=0 && (Delay-=Dt)<0 && W->AllowAudioPlayback())
    {
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(24000);
        Wave->NumChannels=1;
        Wave->Duration=3;
        TArray<int16> Samples;
        Samples.Reserve(72000);
        float Low=0,Deep=0;
        for(int i=0;i<72000;i++)
        {
            float T=i/24000.f;
            Low+=.055f*(FMath::FRandRange(-1.f,1.f)-Low);
            Deep+=.022f*(Low-Deep);
            float Env=FMath::Min(1.f,T*50)*FMath::Exp(-1.6f*T)*(1+.35f*FMath::Sin(T*16));
            Samples.Add(int16(FMath::Clamp((Low+Deep*3)*Env,-1.f,1.f)*31000));
        }
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*2);
        Thunder=UGameplayStatics::SpawnSound2D(this,Wave,.65f);
        SoundTime=3.1f;
    }
    if(FX && Volume)
    {
        bool Active=false;
        for(int i=0;i<6;i++)
        {
            Levels[i]=i==5?Flash:FMath::FInterpConstantTo(Levels[i],Sheltered?0.f:Targets[i],Dt,Forced>=0?1.f:.24f);
            FX->SetScalarParameterValue(Names[i],Levels[i]);
            Active|=Levels[i]>0;
        }
        Volume->bEnabled=Active;
    }
    Surge+=Dt;
    if(Surge>190) Surge=-FMath::FRandRange(3000.f,6000.f);
    if(!Sea && (Retry-=Dt)<=0)
    {
        Retry=10;
        for(TActorIterator<AStaticMeshActor> It(W);It;++It)
        {
            auto* Mesh=It->GetStaticMeshComponent();
            if(Mesh && Mesh->GetMaterial(0) && Mesh->GetMaterial(0)->GetName()==TEXT("M_ER22_Ocean"))
            {
                Sea=Mesh->CreateDynamicMaterialInstance(0);
                UE_LOG(LogTemp,Display,TEXT("WX38 ocean connected"));
                break;
            }
        }
    }
    if(Sea)
    {
        for(TActorIterator<AERVolcanicVent> It(W);It;++It)
        {
            if(!It->ActorHasTag(TEXT("ER_Sea53"))) continue;
            const auto& State=It->SeaState;
            const FVector P=It->GetActorLocation()*.01;
            Sea->SetVectorParameterValue(It->ActorHasTag(TEXT("ER_SeaEast53"))?TEXT("East54"):TEXT("West54"),
                FLinearColor(P.X,P.Y,State.WaveAge<0?-30000.:State.WaveX(P.X)-P.X,35.+30.*State.Power));
        }
    }
    if(Sea) Sea->SetScalarParameterValue(TEXT("SurgeX"),Forced==7?-6120.f+20*FMath::Fmod(W->GetTimeSeconds(),8.f):Forced<0 && Surge>=0?-8070.f+22*Surge:-15000.f);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERClimate38,"ExtinctionReborn.Weather.Regions",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERClimate38::RunTest(const FString&)
{
    TestEqual(TEXT("Frost"),LocalWeather(0,-5000,.05).Mode,4);
    TestEqual(TEXT("Snow"),LocalWeather(0,-5000,.4).Mode,3);
    TestEqual(TEXT("Ash"),LocalWeather(6000,-5800,.1).Mode,6);
    TestEqual(TEXT("Dust"),LocalWeather(5500,0,.1).Mode,5);
    TestEqual(TEXT("Coast"),LocalWeather(-6000,0,.01).Mode,2);
    TestEqual(TEXT("Jungle"),LocalWeather(0,5000,.45).Mode,1);
    TestEqual(TEXT("City"),LocalWeather(1600,1850,.2).Mode,1);
    TestEqual(TEXT("Valley"),LocalWeather(0,0,.9).Mode,0);
    return true;
}
#endif



void UERWeatherSubsystem::Ignite61(AActor* Tree)
{
    if(!Tree || Tree->ActorHasTag("Scorched61") || Fires61.Num()>=7)return;
    const FVector Point=Tree->GetActorLocation();
    auto* Flame=GetWorld()->SpawnActor<AStaticMeshActor>(Point+FVector(0,0,Tree->ActorHasTag("Log61")?80:185),FRotator::ZeroRotator);
    if(!Flame)return;
    Tree->Tags.Add("Scorched61");
    auto* Mesh=Flame->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/World/Volcano33/M_ER_Fire33.M_ER_Fire33")));
    Mesh->SetCastShadow(false);
    Flame->SetLifeSpan(70);
    Fires61.Add(Tree,Flame);
    Fire61=Point;
    Burn61=FMath::Max(Burn61,38.f);
}
void UERWeatherSubsystem::Nature61(float Dt,int Mode,const FVector& Eye)
{
    UWorld* W=GetWorld();
    const float Clock=W->GetTimeSeconds();
    // Four seasons per sixteen 30-minute days.
    const float Summer=FMath::Sin(2.f*PI*Clock/28800.f);
    Season61=Summer;
    Temperature+=Summer*(Temperature<=20?22.f:7.f)+Heat61;
    if(Mode==3 || Mode==4) Temperature=FMath::Min(Temperature,-2.f);
#if WITH_DEV_AUTOMATION_TESTS
    const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ERNature61")) && FParse::Param(FCommandLine::Get(),TEXT("ERCheckSave"));
    if(Probe)
    {
        if(Clock<6){Soil61=.06f;Mode=2;Flash=.43;}
        else if(Clock<14){Soil61=.98f;Mode=2;Water61=22;}
        else if(Clock<19){Mode=4;Snow61=.85;}
        else {Mode=0;Soil61=.02f;Water61=-20;}
    }
#endif
    const bool Rain=Mode==1 || Mode==2;
    const bool Snow=Mode==3 || Mode==4;
    const float Evaporation=FMath::Clamp((Temperature+4.f)*.000036f,0.f,.002f);
    const float Melt=Temperature>0?FMath::Min(Snow61,Dt*.004f):0.f;
    Soil61=FMath::Clamp(Soil61+Melt*.44f+Dt*(Rain?(Mode==2?.009f:.004f):-Evaporation),0.f,1.f);
    Dry61=1.f-FMath::SmoothStep(.04f,.34f,Soil61);
    Snow61=FMath::Clamp(Snow61+Dt*(Snow?.009f:Temperature>0?-.004f:0.f),0.f,1.f);
    Water61=FMath::FInterpConstantTo(Water61,(Soil61-.48f)*45,Dt,1.3f);
    if(Soil61>.84f && (Rain || Melt>0))
    {
        Scour61=FMath::Min(1.f,Scour61+Dt*.002f);
        Slide61=FMath::Min(1.f,Slide61+Dt*.16f);
    }
    if((Step61-=Dt)>0)return;
    const float Elapsed=.2f-Step61;
    Step61=.2f;
    if((Scan61-=Elapsed)<=0)
    {
        Scan61=4;
        for(auto It=Sites61.CreateIterator();It;++It)if(!It.Key().IsValid())It.RemoveCurrent();
        for(TActorIterator<AStaticMeshActor> It(W);It;++It)
        {
            if(!It->ActorHasTag("ER_Nature61") || Sites61.Contains(*It))continue;
            Sites61.Add(*It,It->GetActorLocation());
            auto* C=It->GetStaticMeshComponent();
            if(It->ActorHasTag("Water61") || It->ActorHasTag("Lily61") || It->ActorHasTag("Slide61") || It->ActorHasTag("Bank61"))
                C->SetMobility(EComponentMobility::Movable);
            if(auto* Mat=C->GetMaterial(0); Mat && Mat->GetName().StartsWith(TEXT("M_ER61_"))) C->CreateDynamicMaterialInstance(0);
        }
    }
    auto* Pawn=UGameplayStatics::GetPlayerPawn(W,0);
    Heat61=0;
    for(const auto& Entry:Sites61)
    {
        auto* A=Cast<AStaticMeshActor>(Entry.Key.Get());
        if(!A)continue;
        const FVector At=Entry.Value;
        const double Range=FVector::DistSquared(Eye,At);
        if(Range>180000.*180000.)continue;
        auto* C=A->GetStaticMeshComponent();
        if(auto* Mat=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)))
        {
            Mat->SetScalarParameterValue("Snow61",At.Y < -315000 && At.X<350000?FMath::Max(.63f,Snow61):Snow61);
            Mat->SetScalarParameterValue("Dry61",Dry61);
        }
        if(A->ActorHasTag("Water61") || A->ActorHasTag("Lily61"))
        {
            const bool Hot=A->ActorHasTag("Thermal61");
            double Rise=Hot?2*sin(.45*Clock):A->ActorHasTag("Brackish61")?14*sin(.012*Clock):Water61;
            A->SetActorLocation(At+FVector(0,0,Rise));
            if(A->ActorHasTag("Water61") && !Hot)
            {
                const double Flood=FMath::SmoothStep(11.,23.,Rise);
                const double Base=A->ActorHasTag("Marsh61")?2.45:A->ActorHasTag("Brackish61")?1.23:1.;
                const double Radius=Base*(1.+Flood*.46-.23*FMath::SmoothStep(7.,21.,-Rise));
                A->SetActorScale3D(FVector(Radius,Radius,1));
                if(Flood>.1 && FVector::Dist2D(Eye,At)<Radius*560 && Eye.Z<At.Z+250)Wet=FMath::Max(.72f,Wet);
            }
            if(Hot && Range<820.*820.)Heat61=14;
        }
        if(A->ActorHasTag("Bank61"))A->SetActorLocation(At-FVector(0,0,Scour61*13));
        if(A->ActorHasTag("Slide61"))
        {
            const double T=FMath::SmoothStep(0.,1.,double(Slide61));
            const FVector Destination=At+FVector(0,-T*420,55*FMath::Abs(sin(T*PI*3))*(1.-T)-T*16);
            A->SetActorLocation(Destination);
            A->SetActorRotation(FRotator(0,0,T*310));
        }
        if(A->ActorHasTag("Snag61") && Range<16000.*16000. && Range>900.*900. && Fires61.IsEmpty() && Mode==2 && Soil61<.25f && Flash>.01f)
            Ignite61(A);
    }
#if WITH_DEV_AUTOMATION_TESTS
    if(Probe && int32(Clock)/4!=Report61)
    {
        Report61=int32(Clock)/4;
        int32 WaterCount=0;
        double Width=0;
        for(const auto& P:Sites61)
            if(P.Key.IsValid() && P.Key->ActorHasTag("Falls61") && P.Key->ActorHasTag("Water61"))
            {++WaterCount;Width=P.Key->GetActorScale3D().X;}
        FCollisionQueryParams Query(NAME_None,true);
        const bool Block=W->SweepTestByChannel(FVector(3400,4300,110),FVector(6000,4300,110),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(35,90),Query);
        const bool Roof=W->LineTraceTestByChannel(FVector(4700,4300,120),FVector(4700,4300,1100),ECC_Visibility,Query);
        UE_LOG(LogTemp,Display,TEXT("NATURE61 t=%d water=%d width=%.2f soil=%.2f snow=%.2f dry=%.2f scour=%.2f slide=%.2f fire=%d passage=%d roof=%d"),int32(Clock),WaterCount,Width,Soil61,Snow61,Dry61,Scour61,Slide61,Fires61.Num(),!Block,Roof);
    }
#endif
    if(!Fires61.IsEmpty())
    {
        Burn61=FMath::Max(0.f,Burn61-Elapsed*(Rain?1.9f:1.f));
        Spread61-=Elapsed;
        AActor* Next=nullptr;
        double Best=1450.*1450.;
        bool Hurt=false;
        for(auto It=Fires61.CreateIterator();It;++It)
        {
            AActor* Tree=It.Key().Get();
            AActor* Flame=It.Value().Get();
            if(!Tree || !Flame || Burn61<=0 || Soil61>.62f)
            {
                if(Flame)Flame->Destroy();
                It.RemoveCurrent();
                continue;
            }
            const FVector Point=Tree->GetActorLocation();
            Fire61=Point;
            if(Pawn && FVector::DistSquared(Pawn->GetActorLocation(),Point)<230.*230.)Hurt=true;
            Flame->SetActorRotation(FRotationMatrix::MakeFromZ((Eye-Flame->GetActorLocation()).GetSafeNormal()).Rotator());
            Flame->SetActorScale3D(FVector((4.8+.6*sin(14*Clock))*FMath::Min(1.f,Burn61*.5f)));
            if(Spread61<=0 && Soil61<.38f && Fires61.Num()<7)
                for(const auto& Site:Sites61)
                {
                    AActor* Other=Site.Key.Get();
                    if(!Other || Other->ActorHasTag("Scorched61") ||
                       !(Other->ActorHasTag("Snag61") || Other->ActorHasTag("Pine61") || Other->ActorHasTag("Log61")))continue;
                    const double D=FVector::DistSquared(Point,Site.Value);
                    if(D<Best){Best=D;Next=Other;}
                }
        }
        if(Hurt)if(auto* S=Pawn->FindComponentByClass<UERSurvivalComponent>())S->TakeSurvivalDamage(Elapsed*4);
        if(Spread61<=0){Spread61=3.5f;if(Next)Ignite61(Next);}
        if(Fires61.IsEmpty())Burn61=0;
    }
}

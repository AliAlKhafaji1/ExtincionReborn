#include "ERVolcanicVent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ERSurvivalComponent.h"
#include "ERLavaBomb.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Math/RotationMatrix.h"
#include "Misc/AutomationTest.h"
#if WITH_EDITOR
#include "Editor.h"
#include "LevelEditorViewport.h"
#endif

AERVolcanicVent::AERVolcanicVent()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Vent")));
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("VentGlow"));
    Glow->SetupAttachment(RootComponent);
    Glow->SetRelativeLocation(FVector(0,0,4300));
    Glow->SetMobility(EComponentMobility::Movable);
    Glow->SetCastShadows(false);
    Glow->SetAttenuationRadius(46000.f);
    Glow->SetIntensity(0.f);
    Ash=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("AshCloud"));
    Cinders=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Cinders"));
    for(auto* C:{Ash.Get(),Cinders.Get()})
    {
        C->SetupAttachment(RootComponent);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(false);
        C->SetReceivesDecals(false);
    }
}

#if WITH_EDITOR
void AERVolcanicVent::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
    if(!GetWorld() || GetWorld()->WorldType!=EWorldType::Editor || EditorTicker.IsValid() || IsRunningCommandlet()) return;
    EditorTicker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float Delta)
    {
        if(!GEditor || GEditor->PlayWorld || !GetWorld() || !Ash || !Cinders) return true;
        for(auto* V:GEditor->GetLevelViewportClients())
        {
            if(!V || V->GetWorld()!=GetWorld() || !V->IsPerspective()) continue;
            if(FVector::DistSquared(V->GetViewLocation(),GetActorLocation())<(ActorHasTag(TEXT("ER_Sea53"))?4.e12:1.e12))
            {
                if(Seconds==0. && ActorHasTag(TEXT("ER_SeaEast53"))) Seconds=108.;
                Seconds+=Delta;
                UpdatePlume(V->GetViewLocation(),Eruption(Seconds));
            }
            break;
        }
        return true;
    }),.08f);
}
void AERVolcanicVent::PostUnregisterAllComponents()
{
    FTSTicker::GetCoreTicker().RemoveTicker(EditorTicker);
    EditorTicker.Reset();
    if(PreviewAsh)
    {
        if(Ash) Ash->SetIsTemporarilyHiddenInEditor(false);
        PreviewAsh->DestroyComponent();
        PreviewAsh=nullptr;
    }
    if(PreviewCinders)
    {
        if(Cinders) Cinders->SetIsTemporarilyHiddenInEditor(false);
        PreviewCinders->DestroyComponent();
        PreviewCinders=nullptr;
    }
    Super::PostUnregisterAllComponents();
}
#endif

double AERVolcanicVent::Eruption(double Time)
{
    const double Phase=FMath::Fmod(Time,120.);
    return FMath::SmoothStep(0.,5.,Phase)*(1.-FMath::SmoothStep(13.,24.,Phase));
}

// Same polar channels as the Blender source, mirrored in Y on FBX export.
double AERVolcanicVent::HeatRate(const FVector& P,double Pulse)
{
    const double R=P.Size2D();
    if(R>960.) return 0.;
    const double A=FMath::Atan2(-P.Y,P.X);
    const double Lake=104+13*sin(2*A)+7*cos(3*A);
    double Distance=R-Lake;
    constexpr double Channels[][3]={{.12,930,17},{.98,660,10},{2.34,720,15},{3.91,860,14},{5.63,540,9}};
    for(int K=0;K<5;++K)
    {
        const double U=R-135;
        const double End=Channels[K][1];
        const double Path=Channels[K][0]+.13*sin(U*.011+K)+.035*sin(U*.038+K)+.012*sin(U*.087);
        const double Width=Channels[K][2]*(.88+.19*cos(R*.049)+.12*sin(R*.107))*FMath::SmoothStep(0.,95.,End-R);
        Distance=FMath::Min(Distance,FMath::Max(R-End+12,R*FMath::Abs(FMath::UnwindRadians(A-Path))-Width));
    }
    const double Burn=1.-FMath::SmoothStep(-2.,2.,Distance);
    const double Radiation=1.-FMath::SmoothStep(0.,8.+Pulse*7.,Distance);
    return 17.*Burn+Radiation*(3.+Pulse*5.);
}

void AERVolcanicVent::UpdatePlume(FVector Eye,double Pulse)
{
    // Time shifted ballistic droplets share a launch direction per jet.
    const bool Deep=ActorHasTag(TEXT("ER_Deep55"));
    const bool Island=ActorHasTag(TEXT("ER_Island55"));
    const bool Sea=ActorHasTag(TEXT("ER_Sea53"));
    const bool Distant=FVector::DistSquared(Eye,GetActorLocation())>4.e10;
    const int Jets=Distant?(Sea?28:14):38, Samples=Distant?(Sea?19:10):32;
    const double Phase=FMath::Fmod(Seconds,120.);
    const double BoltTime=FMath::Fmod(Phase,5.7);
    const bool Bolt=!Island && !Sea && Pulse>.65 && (BoltTime<.14 || (BoltTime>.23 && BoltTime<.31));
    if(GetWorld()->IsGameWorld() && Glow)
    {
        Glow->SetLightColor(Bolt?FLinearColor(.62,.75,1.):FLinearColor(1.,.135,.018));
        Glow->SetIntensity(float(12000.+Pulse*(180000.+32000.*sin(Seconds*11.))+(Bolt?290000.:0.)));
    }
    auto* PlumeAsh=Ash.Get();
    auto* PlumeCinders=Cinders.Get();
#if WITH_EDITOR
    if(GetWorld()->WorldType==EWorldType::Editor)
    {
        // ISM batch writes call Modify(). Keep the moving instance buffers outside
        // the actor package, even when the map contains previously saved frames.
        auto Preview=[this](UInstancedStaticMeshComponent* Source,
                            TObjectPtr<UInstancedStaticMeshComponent>& Buffer)
        {
            if(!Buffer)
            {
                Buffer=NewObject<UInstancedStaticMeshComponent>(GetTransientPackage(),NAME_None,
                    RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
                Buffer->SetMobility(EComponentMobility::Movable);
                Buffer->SetCanEverAffectNavigation(false);
                Buffer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Buffer->SetGenerateOverlapEvents(false);
                Buffer->SetCastShadow(false);
                Buffer->SetReceivesDecals(false);
                Source->SetIsTemporarilyHiddenInEditor(true);
            }
            if(Buffer->GetStaticMesh()!=Source->GetStaticMesh())
                Buffer->SetStaticMesh(Source->GetStaticMesh());
            for(int32 Slot=0;Slot<Source->GetNumMaterials();++Slot)
                if(Buffer->GetMaterial(Slot)!=Source->GetMaterial(Slot))
                    Buffer->SetMaterial(Slot,Source->GetMaterial(Slot));
            Buffer->SetWorldTransform(Source->GetComponentTransform());
            Buffer->SetVisibility(Source->GetVisibleFlag() && !IsHiddenEd());
            if(!Buffer->IsRegistered()) Buffer->RegisterComponentWithWorld(GetWorld());
            return Buffer.Get();
        };
        PlumeAsh=Preview(Ash.Get(),PreviewAsh);
        PlumeCinders=Preview(Cinders.Get(),PreviewCinders);
    }
#endif
    for(auto* C:{PlumeAsh,PlumeCinders})
    {
        if(!C->GetStaticMesh()) continue;
        const bool Smoke=C==PlumeAsh; if(Deep && !Smoke){if(C->GetInstanceCount()) C->ClearInstances(); continue;}
        const int Count=Smoke?64:38;
        TArray<FTransform> Batch;
        Batch.Reserve(Count+(Smoke?0:Jets*Samples+26));
        for(int I=0;I<Count;++I)
        {
            const double Angle=I*2.399963;
            const double Age=FMath::Frac(Seconds/(Smoke?38.:12.+4.*sin(Angle))+I*.754877666+0.173*sin(I*17.53));
            const double Burst=Eruption(FMath::Max(0.,Seconds-Age*(Smoke?38.:12.+4.*sin(Angle))));
            FVector Offset;
            double Size;
            if(Smoke)
            {
                const double Drift=Age*Age*(390.+85.*sin(Seconds*.044))+sin(Age*16.)*Age*48.;
                const double Spread=(22.+Age*164.)*(.60+.38*sin(Angle*3.1));
                Offset=FVector(Drift+cos(Angle+Age)*Spread,Drift*.42+sin(Angle+Age)*Spread,Age*(540.+Burst*260.)+30.+sin(Angle*5.)*Age*42.);
                Size=((95.+Age*285.+Burst*125.)*(.84+.24*sin(Angle*7.)))*FMath::SmoothStep(0.,.09,Age)*(1.-FMath::SmoothStep(.73,1.,Age));
            }
            else
            {
                const double Flight=12.+4.*sin(Angle);
                Offset=FVector(cos(Angle)*Age*260,sin(Angle)*Age*260,4.905*Flight*Flight*Age*(1.-Age));
                Size=(2.+4.*sin(Angle)*sin(Angle))*Burst*(1.-Age);
            }
            if(Sea && Smoke)
            {
                Size*=.16+Burst*1.48;
                Offset.Z*=.52+1.04*Burst;
                Offset.X*=.64;
            }
            if(Deep){ Offset*=.18; Size*=.19; }
            if(Island){ Offset*=.46; Size*=.46; }
            const FVector Location=GetActorLocation()+100.*Offset;
            const FQuat Facing=FRotationMatrix::MakeFromZ((Eye-Location).GetSafeNormal()).ToQuat();
            Batch.Emplace(Facing*FQuat(FVector::UpVector,Angle+Age),Location,FVector(FMath::Max(.001,Size)));
        }
        if(!Smoke && Phase<34.)
        {
            for(int J=0;J<Jets;++J)
            {
                const double A=J*2.399963;
                const double Vz=(Sea && SeaState.Power>0.?(1.42+.81*SeaState.Power-.003*SeaState.Depth):(Sea?1.91:1.))*(43.+24.*sin(A*1.7)+10.*cos(A*4.));
                const double Side=(Sea?1.6:1.)*(9.+23.*FMath::Square(sin(A*.83)));
                for(int K=0;K<Samples;++K)
                {
                    const double Life=1.84*Vz/9.81;
                    const double T=FMath::Fmod(Seconds+Life*(K+.37*sin(K*24.+J))/Samples+Life,Life);
                    const double Launch=Phase-T;
                    if(Launch<0. || Launch>24.) continue;
                    const double Power=Eruption(Launch);
                    const double Angle=A+.12*sin(Launch*2.+J)+.032*sin(K*17.);
                    const double R=6.+Side*T;
                    const FVector P=GetActorLocation()+(Island?42.:100.)*FVector(R*cos(Angle),R*sin(Angle),12.+Vz*T-4.905*T*T);
                    const double Size=(Sea?7.4:(Island?.5:1.))*(J%3==0?13.:6.)*Power*(1.-.84*T/Life);
                    if(Size<.25) continue;
                    const FVector Axis(Side*cos(Angle),Side*sin(Angle),Vz-9.81*T);
                    Batch.Emplace(FRotationMatrix::MakeFromZX(Eye-P,Axis).ToQuat(),P,FVector(Size*2.4,Size,1.));
                }
            }
            if(Bolt)
            {
                FVector Prev=GetActorLocation()+FVector(0,0,39500);
                FRandomStream Storm(77+int(Phase/5.7));
                for(int L=0;L<26;++L)
                {
                    const FVector Next=Prev+FVector(Storm.FRandRange(-970.f,970.f),Storm.FRandRange(-740.f,740.f),-1030.);
                    Batch.Emplace(FRotationMatrix::MakeFromZX(Eye-Prev,Next-Prev).ToQuat(),(Prev+Next)*.5,FVector((Next-Prev).Size()*.048,3.,1.));
                    Prev=Next;
                }
            }
        }
                if(Smoke && Sea && !Deep)
        {
            // A short-lived crown of backlit sea spray and expanding foam at each blast.
            for(int Wave=0;Wave<3;++Wave)
            {
                const double T=Phase-1.6-Wave*5.2;
                if(T<0. || T>10.) continue;
                const int N=Distant?60:120;
                for(int J=0;J<N;++J)
                {
                    const double A=J*2.*PI/N+Wave;
                    const double R=35.+T*(46.+3.*sin(7.*A));
                    const double S=(36.+T*6.)*(1.-FMath::SmoothStep(5.,10.,T));
                    Batch.Emplace(FRotator(0,FMath::RadiansToDegrees(A),0).Quaternion(),GetActorLocation()+100.*FVector(R*cos(A),R*sin(A),3.+sin(13.*A)),FVector(S,S*1.6,1.));
                    const double Z=(54.+22.*cos(A*11.+Wave))*T-4.905*T*T;
                    if(Z<=0.) continue;
                    const FVector P=GetActorLocation()+100.*FVector(.59*R*cos(A),.59*R*sin(A),Z);
                    Batch.Emplace(FRotationMatrix::MakeFromZX(Eye-P,FVector(.42*cos(A),.42*sin(A),1)).ToQuat(),P,FVector(S*2.,S*.64,1.));
                }
            }
        }
        if(C->GetInstanceCount()!=Batch.Num())
        {
            C->ClearInstances();
            C->AddInstances(Batch,false,true,false);
        }
        else C->BatchUpdateInstancesTransforms(0,Batch,true,true,true);
    }
}

void AERVolcanicVent::Tick(float Dt)
{
    Super::Tick(Dt);
    UWorld* W=GetWorld();
    if(Seconds==0. && ActorHasTag(TEXT("ER_SeaEast53"))) Seconds=108.;
    Seconds+=Dt;
    const double Pulse=Eruption(Seconds);
    double Nearest=DBL_MAX;
    FVector Eye=GetActorLocation();
    for(const FVector& V:W->ViewLocationsRenderedLastFrame)
    {
        const double Dist=FVector::DistSquared(V,GetActorLocation());
        if(Dist<Nearest){Nearest=Dist;Eye=V;}
    }
#if WITH_EDITOR
    if(!W->IsGameWorld() && GEditor)
    {
        if(GEditor->PlayWorld) return;
        for(auto* V:GEditor->GetLevelViewportClients())
            if(V && V->GetWorld()==W && V->IsPerspective())
            {
                Eye=V->GetViewLocation();
                Nearest=FVector::DistSquared(Eye,GetActorLocation());
                break;
            }
    }
#endif
    if(W->IsGameWorld())
    {
        for(auto It=W->GetPlayerControllerIterator();It;++It)
        {
            APlayerController* PC=It->Get();
            if(!PC) continue;
            if(PC->IsLocalController())
            {
                FRotator Rotation;
                PC->GetPlayerViewPoint(Eye,Rotation);
                Nearest=FVector::DistSquared(Eye,GetActorLocation());
            }
            APawn* Pawn=PC->GetPawn();
            if(!HasAuthority() || !Pawn) continue;
            const FVector P=Pawn->GetActorLocation();
            const double Rate=HeatRate((P-GetActorLocation())*(ActorHasTag(TEXT("ER_Island55"))?.04:.01),Pulse);
            if(Rate<=0.) continue;
            FHitResult Hit;
            if(W->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,410),ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn))
                && Hit.GetActor() && (Hit.GetActor()->ActorHasTag(TEXT("ER_Volcano30")) || Hit.GetActor()->ActorHasTag(TEXT("ER_Island55"))))
                if(auto* Survival=Pawn->FindComponentByClass<UERSurvivalComponent>())
                    Survival->TakeSurvivalDamage(Rate*Dt);
        }
    }
    const double Phase=FMath::Fmod(Seconds,120.);
    if(ActorHasTag(TEXT("ER_Sea53")) || ActorHasTag(TEXT("ER_Island55")))
    {
        if(W->GetNetMode()==NM_DedicatedServer) return;
        if(ActorHasTag(TEXT("ER_Deep55")))
        {
            SeaState.Advance(Seconds,Dt,false);
            SeaState.Depth=349.;
            SeaState.Pumice=0.;
            if(!SeaState.Collapse && SeaState.Power<.82) SeaState.WaveAge=-1.;
        }
        else if(ActorHasTag(TEXT("ER_Sea53"))) UpdateSea(Dt);
        for(double Start : {1.6,6.8,12.})
            if(Phase>=Start && Phase-Dt<Start) AERLavaBomb::Shock(W,GetActorLocation(),Start!=1.6);
        Timer+=Dt;
        if(Nearest<4.e12 && Timer>=(Nearest>9.e10?.08:.033))
        {
            Timer=0;
            UpdatePlume(Eye,Pulse);
        }
        return;
    }
    if(W->IsGameWorld() && Phase>=116. && Phase-Dt<116.) AERLavaBomb::Shock(W,GetActorLocation(),false);
    if(W->IsGameWorld() && HasAuthority() && Phase>=1.8 && Phase<16.)
    {
        const int32 Slot=FMath::FloorToInt((Phase-1.8)/1.2);
        const int32 Id=FMath::FloorToInt(Seconds/120.)*12+Slot;
        if(Id!=LastBomb)
        {
            LastBomb=Id;
            FRandomStream Stream(719+Id*1033);
            const double A=3.78+Id*2.399963+Stream.FRandRange(-.16f,.16f);
            const double Lateral=Slot%3==1 ? Stream.FRandRange(8500.f,9900.f) : Stream.FRandRange(3600.f,6100.f);
            const FVector Start=GetActorLocation()+FVector(0,0,690);
            const double Up=Stream.FRandRange(6300.f,8550.f);
            const double G=-W->GetGravityZ();
            FVector Speed(cos(A)*Lateral,sin(A)*Lateral,Up);
            if(Slot%3==1 && G>0.)
            {
                // Pick a loaded landing zone. Avoid aiming beyond the world or into unloaded cells.
                double Range=FMath::Min(172000.,Lateral*18.);
                for(;Range>=96000.;Range-=8000.)
                {
                    const FVector XY=Start+FVector(cos(A),sin(A),0)*Range;
                    if(FMath::Max(FMath::Abs(XY.X),FMath::Abs(XY.Y))>790000.) continue;
                    FHitResult Floor;
                    if(!W->LineTraceSingleByChannel(Floor,XY+FVector(0,0,60000),XY-FVector(0,0,130000),ECC_Visibility)) continue;
                    if(!Floor.GetComponent() || Floor.GetComponent()->GetCollisionObjectType()!=ECC_WorldStatic || Floor.ImpactNormal.Z<.55) continue;
                    const double D=Up*Up+2.*G*(Start.Z-Floor.ImpactPoint.Z-450.);
                    if(D<=0.) continue;
                    const double V=Range*G/(Up+FMath::Sqrt(D));
                    Speed=FVector(cos(A)*V,sin(A)*V,Up);
                    break;
                }
                if(Range<96000.) Speed=FVector(cos(A)*4750.,sin(A)*4750.,Up);
            }
            if(Slot==0 || Slot==5 || Slot==10) AERLavaBomb::Shock(W,Start,false);
            if(auto* Bomb=W->SpawnActor<AERLavaBomb>(Start,FRotator::ZeroRotator))
                Bomb->Launch(Speed,Stream.FRandRange(300.f,500.f),Id);
        }
    }
    Timer+=Dt;
    if(W->IsNetMode(NM_DedicatedServer) || Nearest>1.e12 || Timer<(Nearest>9.e10?.25:.033)) return;
    Timer=0;
    UpdatePlume(Eye,Pulse);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERVolcanoTest,"ExtinctionReborn.Volcano.Heat",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERVolcanoTest::RunTest(const FString&)
{
    TestEqual(TEXT("Lake"),AERVolcanicVent::HeatRate(FVector::ZeroVector,0.),20.);
    TestEqual(TEXT("Outside"),AERVolcanicVent::HeatRate(FVector(1200,0,0),1.),0.);
    TestEqual(TEXT("Dry flank"),AERVolcanicVent::HeatRate(FVector(0,500,0),0.),0.);
    TestTrue(TEXT("Surge"),AERVolcanicVent::HeatRate(FVector::ZeroVector,AERVolcanicVent::Eruption(10))>20.);
    TestEqual(TEXT("Quiet"),AERVolcanicVent::Eruption(60),0.);
    return true;
}
#endif








void AERVolcanicVent::UpdateSea(double Dt)
{
    const int32 Old=SeaState.Cycle;
    SeaState.Advance(Seconds,Dt,ActorHasTag(TEXT("ER_SeaEast53")));
    if(Old<0)
    {
        for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
            if(It->ActorHasTag(TEXT("ER_Sea53")) && FVector::Dist2D(It->GetActorLocation(),GetActorLocation())<200.)
            {
                Crater53=*It;
                It->GetRootComponent()->SetMobility(EComponentMobility::Movable);
                break;
            }
        if(UStaticMesh* Stone=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ExtinctionReborn/Effects/Harvest/RockFlake.RockFlake")))
        {
            Raft53=NewObject<UInstancedStaticMeshComponent>(this);
            Raft53->SetupAttachment(GetRootComponent());
            Raft53->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Raft53->SetCanEverAffectNavigation(false);
            Raft53->SetCastShadow(false);
            Raft53->SetStaticMesh(Stone);
            Raft53->RegisterComponent();
        }
    }
    if(Old!=SeaState.Cycle)
        UE_LOG(LogTemp,Display,TEXT("SEA53 cycle %d power %.2f depth %.1f crater %d raft %d"),SeaState.Cycle,SeaState.Power,SeaState.Depth,Crater53.IsValid(),Raft53!=nullptr);
    if(Timer+Dt<.033) return;
    if(AActor* Bottom=Crater53.Get())
        Bottom->SetActorLocation(GetActorLocation()+FVector(0,0,(SeaState.Lift-12.)*100.));
    if(!Raft53 || FMath::FloorToInt(Seconds*4)==FMath::FloorToInt((Seconds-Dt)*4)) return;
    TArray<FTransform> Stones;
    const double Unit=100./FMath::Max(1.,double(Raft53->GetStaticMesh()->GetBounds().SphereRadius));
    for(int I=0;I<96 && SeaState.Pumice>.04;++I)
    {
        const double A=I*2.399963;
        const double R=58.+I*.7+SeaState.Phase*(.7+.35*sin(A));
        const double Drift=SeaState.Phase*1.6;
        const double K=Unit*SeaState.Pumice*(.5+.45*cos(I*31.));
        Stones.Emplace(FRotator(4.*sin(Seconds+A),I*137.,0),FVector(Drift+R*cos(A),R*sin(A),.35+.44*sin(Seconds+A))*100.,FVector(K,K,K*.55));
    }
    if(Raft53->GetInstanceCount()!=Stones.Num()){Raft53->ClearInstances();Raft53->AddInstances(Stones,false,false,false);}
    else if(Stones.Num()) Raft53->BatchUpdateInstancesTransforms(0,Stones,false,true,true);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSea53Test,"ExtinctionReborn.Volcano.SeaCycle",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FSea53Test::RunTest(const FString&)
{
    FERSeaCycle S;
    bool Emerged=false,Collapsed=false,Wave=false,Quiet=false,Life=false;
    for(int I=0;I<36000;++I)
    {
        S.Advance(I*.1,.1,false);
        Emerged|=S.Lift>12;
        Collapsed|=S.Collapse && S.Lift<8;
        Wave|=S.WaveX(-9725)>-8000;
        Quiet|=S.Phase>50 && S.WaveAge<0;
        Life|=S.Reef>0 && S.Minerals>0 && S.Shoal<99 && S.Gas>0 && S.Acid>0 && S.Pumice>0;
    }
    FERSeaCycle First;
    First.Advance(0.,.01,false);
    TestTrue(TEXT("No premature wave"),First.WaveAge<0);
    First.Advance(27.,.01,false);
    TestTrue(TEXT("First eruption reaches playable ocean"),First.WaveX(-10770)>-8000);
    First.Advance(121.,.01,false);
    TestTrue(TEXT("Wave resets"),First.WaveAge<0);
    TestTrue(TEXT("Island"),Emerged);
    TestTrue(TEXT("Collapse"),Collapsed);
    TestTrue(TEXT("Wave and calm"),Wave && Quiet);
    TestTrue(TEXT("Ecology"),Life);
    TestEqual(TEXT("No distant heat"),S.Hazard(2000.),0.);
    return true;
}
#endif




#include "ERAquatic.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSequence.h"

#include "EROcean.h"
#include "ERCreature.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

namespace Aqua45
{
TConstArrayView<Species> Catalog()
{
    static constexpr Species SpeciesList[]={
#include "ERAquaticSpecies.inl"
    };
    static_assert(UE_ARRAY_COUNT(SpeciesList)==62);
    return MakeArrayView(SpeciesList);
}

Water Sample(FVector Pos,double Depth,double Day,bool Ocean,double Base)
{
    const double Z=FMath::Max(Depth,0.);
    const double Tide=Ocean?.55*sin(Day*12.14):0.;
    const double Front=EROcean::FrontY(Pos.X*.01)-Pos.Y*.01+Tide*12.;
    const double Salt=Ocean?.15+34.85*FMath::SmoothStep(-55.,55.,Front):.15;
    const double Temp=Base+FMath::Min(5.,(32.-Base)*.55)*sin(Day*2.*PI/365.)-FMath::Min(9.,Z*.04);
    const double Mud=Ocean?.065+.33*exp(-FMath::Abs(Front)*.03):.31;
    const double Sun=FMath::Max(0.,-cos(Day*2.*PI));
    const double Light=(.015+.985*Sun)*exp(-Z*(.045+Mud*.43));
    const double DO=FMath::Clamp(14.-.25*Temp-.04*Salt+Light-.008*Z,1.,15.);
    return {Salt,Temp,DO,Z,Light,Mud,1.013+Z*(.098+.00007*Salt),Tide,
        Ocean?FVector(15.*cos(Day*12.14),9.*sin(Day*12.14),0):FVector(0,23,0)};
}

static bool Fits(const Species& S,const Water& W)
{
    return W.Salt>=S.MinSalt && W.Salt<=S.MaxSalt && W.Temp>=S.MinC && W.Temp<=S.MaxC && W.Oxygen>=S.Oxygen();
}
void Cell::Seed(Habitat H,double C,FVector Pos,double D)
{
    Place=H; Climate=C; Centre=Pos; Depth=D;
    const Water W=Sample(Pos,D,0,H==Offshore || H==Estuary || H==Coast || H==Reef || H==Cave || H==Rocks || (H==Sand && D>10),C);
    Population.Reset();
    for(const Species& S:Catalog())
    {
        Stock B;
        if(!Fits(S,W) || (S.Home!=H && !(H==Offshore && S.Home==Coast && S.Group>20)) || FCStringAnsi::Strcmp(S.Id,"Koi")==0)
            B.Young=B.Adult=0.;
        else { B.Adult=FMath::Clamp(double(S.Group),2.,65.); B.Young=B.Adult*.45; }
        Population.Add(B);
    }
    for(double& Mass:FoodMass) Mass=25.;
    if(W.Salt<10) { FoodMass[3]=FoodMass[9]=FoodMass[13]=FoodMass[14]=0; }
    else { FoodMass[4]=FoodMass[5]=0; }
}

double Cell::Take(uint32 Diet,double Amount)
{
    if(Amount<=0.) return 0.;
    double Available=0.;
    for(int I=0;I<17;++I) if(Diet&(1u<<I)) Available+=FoodMass[I];
    if(Available<=0.) return 0.;
    const double Portion=FMath::Min(1.,Amount/Available);
    for(int I=0;I<17;++I) if(Diet&(1u<<I)) FoodMass[I]*=1.-Portion;
    return Available*Portion;
}

// One fixed hour per step. Biomass indices represent local food availability, not kilograms.
void Cell::Step(double Day)
{
    const bool Sea=Place==Offshore || Place==Estuary || Place==Coast || Place==Reef || Place==Cave || Place==Rocks || (Place==Sand && Depth>10);
    const Water W=Sample(Centre,Depth,Day,Sea,Climate);
    constexpr uint32 Feed[]={0,Phyto,0,0,0,Algae|Detritus,Detritus,Algae,Phyto,Phyto,Zoo|Algae,Worm|Shrimp,Mussel|Crab,Shrimp|Zoo,Crab|Lobster,0,Detritus};
    for(int I=0;I<17;++I)
    {
        if(I==15 || FoodMass[I]<=0.) continue;
        double& Mass=FoodMass[I];
        const double Input=Feed[I]?Take(Feed[I],.00065*Mass):(.003+W.Light*.017)*Mass*(1.+FoodMass[16]*.005);
        const double Lost=Mass*.00024;
        Mass=FMath::Min(240.,Mass-Lost+Input*.68);
        FoodMass[15]+=Lost*.9;
    }
    const auto List=Catalog();
    const int Month=1+int(Day*12./365.)%12;
    for(int I=0;I<Population.Num();++I)
    {
        Stock& B=Population[I];
        if(B.Number()<.001) {B.Adult=B.Young=0.;continue;}
        const Species& S=List[I];
        const double Need=.0012*B.Number()*sqrt(S.Cm/20.)*(S.Night==(W.Light<.05)?1.2:.78);
        double Eaten=0;
        if(S.Diet&Fish)
        {
            for(int J=0;J<Population.Num() && Eaten<Need*.65;++J)
            {
                Stock& Prey=Population[J];
                if(J==I || Prey.Number()<.1 || List[J].Cm>S.Cm*.52) continue;
                const double Meal=FMath::Min(Prey.Number()*.0007,Need*.65-Eaten);
                const double Ratio=1.-Meal/Prey.Number();
                Prey.Adult*=Ratio; Prey.Young*=Ratio; Eaten+=Meal;
            }
        }
        Eaten+=Take(S.Diet,Need-Eaten);
        const double Quality=Fits(S,W)?Eaten/Need:0.;
        B.Condition=FMath::Clamp(B.Condition+.04*(Quality-B.Condition),0.,1.);
        B.Age+=1./8760.;
        B.Size+=B.Condition*(1.-B.Size)/(S.Years*900.);
        const double Mature=B.Young*B.Condition/(S.Years*950.);
        B.Adult+=Mature; B.Young-=Mature;
        const double Capacity=FMath::Max(4.,(S.Group+4.)*2.*B.Condition);
        const int Year=int(Day/365.);
        if(Month==S.SpawnMonth && B.LastSpawn!=Year && B.Condition>.55 && B.Adult>=1.8 && Fits(S,W))
        {
            B.Young+=FMath::Max(0.,FMath::Min(Capacity-B.Number(),B.Adult*.55*B.Condition));
            B.LastSpawn=Year;
        }
        const double Loss=FMath::Min(.08,1./(8760.*S.Years)+.006*(1.-B.Condition)+.001*FMath::Max(0.,B.Number()/Capacity-1.));
        FoodMass[15]+=Loss*B.Number()*.75;
        B.Young*=1.-Loss; B.Adult*=1.-Loss;
    }
    FoodMass[15]=FMath::Min(300.,FoodMass[15]);
}
// Exchange cohorts only between neighbouring, compatible cells. Fractions represent
// expected abundance, so no rounding loss at low population density.
static double Exchange(Cell& A,Cell& B,double Day)
{
    const auto WaterAt=[Day](const Cell& C){return Sample(C.Centre,C.Depth,Day,C.Place!=River,C.Climate);};
    const Water WA=WaterAt(A), WB=WaterAt(B);
    const int Month=1+int(Day*12./365.)%12;
    double Moved=0.;
    const auto List=Catalog();
    for(int I=0;I<List.Num();++I)
    {
        const auto& S=List[I];
        if(S.MinSalt>0 || S.MaxSalt<30) continue;
        auto& From=A.Population[I];
        auto& To=B.Population[I];
        if(!Fits(S,WB) || From.Number()<.05 || To.Number()>2.*S.Group+6.) continue;
        const bool Eel=FCStringAnsi::Strcmp(S.Id,"EuropeanEel")==0;
        const bool RiverSpawn=S.Home==River || Eel;
        const bool Breeding=S.SpawnMonth==Month || S.SpawnMonth==1+Month%12;
        const bool Seasonal=RiverSpawn && ((Breeding!=Eel)==(WB.Salt<WA.Salt));
        const double Rate=!Fits(S,WA)?.16:Seasonal?.024:From.Condition+.12<To.Condition?.009:0.;
        if(Rate==0.) continue;
        const double N=From.Number()*Rate;
        const double F=N/(N+To.Number());
        To.Condition+=F*(From.Condition-To.Condition);
        To.Size+=F*(From.Size-To.Size);
        To.Age+=F*(From.Age-To.Age);
        To.LastSpawn=FMath::Max(From.LastSpawn,To.LastSpawn);
        To.Young+=Rate*From.Young; To.Adult+=Rate*From.Adult;
        From.Young*=1.-Rate; From.Adult*=1.-Rate;
        Moved+=N;
    }
    return Moved;
}

}

void UERAquaticSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    using namespace Aqua45;
    auto Add=[this](Habitat H,double C,double D,FVector Pos){ Cells.AddDefaulted_GetRef().Seed(H,C,Pos,D); };
    Add(Offshore,18,8,FVector(-610000,-18000,0));
    Add(Estuary,16,6,FVector(-610000,1325,0));
    Add(River,15,2,FVector(-2350,15500,0));
    Add(Lake,15,4,FVector::ZeroVector);
    Add(Meadow,16,2,FVector::ZeroVector);
    Add(Mud,16,2,FVector::ZeroVector);
    Add(Coast,18,14,FVector(-610000,-11000,0));
    for(double Y:{-15500.,63500.,-63500.,126000.,-126000.})
        Add(River,15,2,FVector(-2350,Y,0));
}
TStatId UERAquaticSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UERAquaticSubsystem,STATGROUP_Tickables);
}
void UERAquaticSubsystem::Tick(float Dt)
{
    if(!GetWorld()->IsGameWorld() || GetWorld()->GetNetMode()==NM_Client) return;
    SchoolTimer-=Dt;
    if(SchoolTimer<=0){ SchoolTimer=.5f; RefreshSchool(); }
    Accumulator+=Dt;
    if(Accumulator<75.) return;
    Accumulator-=75.;
    Days+=1./24.;
    for(auto& C:Cells) C.Step(Days);
    for(int I=0;I<2;++I)
    {
        Aqua45::Exchange(Cells[I],Cells[I+1],Days);
        Aqua45::Exchange(Cells[I+1],Cells[I],Days);
    }
    School.RemoveAll([](const Member& M){return !M.Actor.IsValid();});
}

FVector UERAquaticSubsystem::Guide(AERCreature* Agent,FVector Home,float Dt)
{
    using namespace Aqua45;
    Member* M=School.FindByPredicate([Agent](const Member& Other){return Other.Actor.Get()==Agent;});
    if(!M)
    {
        M=&School.AddDefaulted_GetRef();
        M->Actor=Agent;
        UE_LOG(LogTemp,Display,TEXT("AQUA45 registered %s"),*Agent->GetName());
    }
    M->Delay-=Dt;
    if(M->Delay>0.) return M->Target;
    const auto* Player=UGameplayStatics::GetPlayerPawn(this,0);
    const FVector Pos=Agent->GetActorLocation();
    const double Range=Player?FVector::Dist(Player->GetActorLocation(),Pos):1.e8;
    const float Interval=Range<5000?.12f:Range<25000?.45f:1.2f;
    M->Delay=Interval;
    const double T=GetWorld()->GetTimeSeconds();
    const Water W=Sample(Pos,FMath::Max(0.,(900.-Pos.Z)*.01),T/1800.,true,18);
    const auto& Profile=Catalog()[24];
    FVector Centre=FVector::ZeroVector, Align=Centre, Avoid=Centre;
    int Count=0;
    for(const Member& Other:School)
    {
        auto* Peer=Other.Actor.Get();
        if(!Peer || Peer==Agent || Peer->IsHidden() || !Peer->IsAlive()) continue;
        const FVector Delta=Peer->GetActorLocation()-Pos;
        const double D=Delta.Size();
        if(D>2200.) continue;
        Centre+=Delta; Align+=Peer->GetVelocity(); ++Count;
        if(D<290.) Avoid-=Delta.GetSafeNormal()*(290.-D)*1.8;
    }
    const double Phase=T*.17+Home.Y*.0005;
    const FVector Patch(-610000.+850.*sin(.135*T),-18350.+620.*cos(.135*T),585.+46.*sin(.28*T));
    M->Hunger=FMath::Min(1.f,M->Hunger+Interval*.009f);
    if(M->Hunger>.45 && FVector::Dist(Pos,Patch)<360.)
    {
        const float Meal=float(Cells[0].Take(Profile.Diet,.025)*8.);
        M->Hunger-=Meal;
        Agent->Needs.Nutrition=FMath::Min(100.f,Agent->Needs.Nutrition+Meal*20.f);
    }
    const FVector Roam=Home+FVector(850.*sin(Phase),680.*cos(Phase),58.*sin(Phase*1.6));
    FVector Direction=(FMath::Lerp(Roam,Patch,double(M->Hunger))-Pos).GetSafeNormal()*155.;
    if(Count) Direction+=Centre.GetClampedToMaxSize(480.)*.12+Align*(.32/Count);
    Direction+=Avoid+W.Flow;
    if(Range<650.) Direction+=(Pos-Player->GetActorLocation()).GetSafeNormal2D()*(650.-Range);
    if(!Fits(Profile,W)) Direction+=FVector(0,-325,0);
    Direction.Z=FMath::Clamp((Roam.Z-Pos.Z)*.66,-28.,28.);
    if(Pos.Z>694.) Direction.Z=-48.;
    if(Pos.Z<475.) Direction.Z=48.;
    if(Range<9000.)
    {
        FHitResult Hit;
        if(GetWorld()->SweepSingleByChannel(Hit,Pos,Pos+Direction.GetSafeNormal()*310.,FQuat::Identity,
            ECC_WorldStatic,FCollisionShape::MakeSphere(46.f),FCollisionQueryParams(NAME_None,false,Agent)))
            Direction+=Hit.ImpactNormal*310.+FVector::CrossProduct(Hit.ImpactNormal,FVector::UpVector)*120.;
    }
    const bool Escape=Range<510. && M->Energy>.18;
    M->Energy=FMath::Clamp(M->Energy+Interval*(Escape?-.12f:.039f),0.f,1.f);
    const double Speed=Escape?FMath::Min(365.,Profile.Burst()*100.):Profile.Cruise*(72.+28.*M->Energy);
    M->Target=Direction.GetSafeNormal()*Speed;
    M->Target.Z=FMath::Clamp(M->Target.Z,-42.,42.);
    return M->Target;
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquaProfileTest,"ExtinctionReborn.Aquatic.Catalog",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAquaProfileTest::RunTest(const FString&)
{
    using namespace Aqua45;
    TSet<FString> Names;
    for(const auto& S:Catalog())
    {
        Names.Add(UTF8_TO_TCHAR(S.Id));
        TestTrue(TEXT("Profile"),S.Diet && S.MinC<S.MaxC && S.MinSalt<S.MaxSalt && S.Years>0 && S.Burst()>S.Cruise);
    }
    TestEqual(TEXT("Distinct species profiles"),Names.Num(),62);
    TestTrue(TEXT("Tuna"),FCStringAnsi::Strcmp(Catalog()[24].Id,"Tuna")==0);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquaWaterTest,"ExtinctionReborn.Aquatic.Water",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAquaWaterTest::RunTest(const FString&)
{
    using namespace Aqua45;
    const FVector P(-610000,1325,0);
    const auto Front=Sample(P,1,.5,true,18);
    const auto Deep=Sample(P,80,.5,true,18);
    TestTrue(TEXT("Estuary"),Front.Type()==Zone::Brackish);
    TestTrue(TEXT("Gradient"),Deep.Bar>Front.Bar && Deep.Light<Front.Light);
    TestTrue(TEXT("Fresh"),Sample(P+FVector(0,8000,0),1,.5,true,18).Type()==Zone::Fresh);
    TestTrue(TEXT("Salt"),Sample(P-FVector(0,8000,0),1,.5,true,18).Type()==Zone::Marine);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquaFoodTest,"ExtinctionReborn.Aquatic.Food",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAquaFoodTest::RunTest(const FString&)
{
    using namespace Aqua45;
    Cell Full;
    Full.Seed(Offshore,18,FVector(-610000,-18000,0),8);
    Cell Empty=Full;
    for(auto& Mass:Empty.FoodMass) Mass=0.;
    for(int I=0;I<62;++I) if(I!=24) Empty.Population[I].Adult=Empty.Population[I].Young=0;
    for(int I=0;I<240;++I){Full.Step(I/24.); Empty.Step(I/24.);}
    TestTrue(TEXT("Food changes survival"),Full.Population[24].Number()>Empty.Population[24].Number());
    TestTrue(TEXT("No carp in open ocean"),Full.Population[0].Number()==0);
    const double Start=FPlatformTime::Seconds();
    for(int I=240;I<8760;++I) Full.Step(I/24.);
    AddInfo(FString::Printf(TEXT("8520 hourly updates for one marine cell %.3f ms"),(FPlatformTime::Seconds()-Start)*1000.));
    for(const auto& B:Full.Population) TestTrue(TEXT("Annual bounds"),B.Number()>=0 && B.Number()<400.);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquaMigrationTest,"ExtinctionReborn.Aquatic.Migration",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAquaMigrationTest::RunTest(const FString&)
{
    using namespace Aqua45;
    Cell A,B;
    A.Seed(River,14,FVector::ZeroVector,2);
    B.Seed(Estuary,14,FVector(-610000,1325,0),4);
    double Before=0,After=0;
    for(int I=0;I<62;++I) Before+=A.Population[I].Number()+B.Population[I].Number();
    TestTrue(TEXT("Spring migration"),Exchange(A,B,120.)>0.);
    for(int I=0;I<62;++I) After+=A.Population[I].Number()+B.Population[I].Number();
    TestTrue(TEXT("Conservation"),FMath::Abs(Before-After)<.00001);
    TestEqual(TEXT("No carp crossing"),B.Population[0].Number(),0.);
    return true;
}
#endif

namespace Aqua46
{
constexpr int NumCells=12;
constexpr int Schema=4601;
constexpr int PerCell=17+62*6;
static int Pool(double Y)
{
    constexpr double Sites[]={15500,-15500,63500,-63500,126000,-126000};
    int Best=0;
    for(int I=1;I<6;++I)
        if(FMath::Abs(Y-Sites[I])<FMath::Abs(Y-Sites[Best])) Best=I;
    return Best==0?2:6+Best;
}
static int Available(const Aqua45::Cell& C)
{
    int N=0;
    for(const auto& B:C.Population) N+=FMath::Max(0,FMath::FloorToInt(B.Adult)-2);
    return N;
}
static int Remove(Aqua45::Cell& C,int Count)
{
    int Taken=0;
    while(Taken<Count)
    {
        int Best=INDEX_NONE;
        for(int I=0;I<C.Population.Num();++I)
            if(C.Population[I].Adult>=3. && (Best<0 || C.Population[I].Adult>C.Population[Best].Adult)) Best=I;
        if(Best<0) break;
        C.Population[Best].Adult-=1.;
        ++Taken;
    }
    return Taken;
}
static void Encode(const TArray<Aqua45::Cell>& Cells,double Day,double Timer,TArray<double>& Data)
{
    Data.Reset();
    Data.Append({double(Schema),Day,Timer});
    for(const auto& C:Cells)
    {
        Data.Append(C.FoodMass,17);
        for(const auto& B:C.Population)
            Data.Append({B.Young,B.Adult,B.Condition,B.Age,B.Size,double(B.LastSpawn)});
    }
}
static bool Decode(const TArray<double>& Data,TArray<Aqua45::Cell>* Cells)
{
    if(Data.Num()!=3+NumCells*PerCell || Data[0]!=Schema || (Cells && Cells->Num()!=NumCells)) return false;
    auto Within=[](double V,double Cap){return FMath::IsFinite(V) && V>=0. && V<=Cap;};
    if(!Within(Data[1],1.e7) || !Within(Data[2],75.)) return false;
    int K=3;
    for(int I=0;I<NumCells;++I)
    {
        for(int J=0;J<17;++J)
        {
            double V=Data[K++];
            if(!Within(V,300.)) return false;
            if(Cells) (*Cells)[I].FoodMass[J]=V;
        }
        for(int J=0;J<62;++J)
        {
            const double* V=&Data[K]; K+=6;
            if(!Within(V[0],10000.) || !Within(V[1],10000.) || !Within(V[2],1.) ||
               !Within(V[3],1.e6) || !Within(V[4],1.) || !Within(V[5]+1.,1.e6) || int(V[5])!=V[5]) return false;
            if(Cells) (*Cells)[I].Population[J]={V[0],V[1],V[2],V[3],V[4],int(V[5])};
        }
    }
    return true;
}
}
int UERAquaticSubsystem::FishingLimit(FVector P) const
{
    return Aqua46::Available(Cells[Aqua46::Pool(P.Y)]);
}
void UERAquaticSubsystem::LandCatch(FVector P,int Count)
{
    const int Index=Aqua46::Pool(P.Y);
    const int Taken=Aqua46::Remove(Cells[Index],Count);
    UE_LOG(LogTemp,Display,TEXT("AQUA46 catch pool=%d taken=%d left=%d"),Index,Taken,FishingLimit(P));
}
void UERAquaticSubsystem::Snapshot(TArray<double>& Out) const
{
    Aqua46::Encode(Cells,Days,Accumulator,Out);
}
bool UERAquaticSubsystem::ValidSnapshot(const TArray<double>& In)
{
    return In.IsEmpty() || Aqua46::Decode(In,nullptr);
}
void UERAquaticSubsystem::Restore(const TArray<double>& In)
{
    if(In.IsEmpty() || !ValidSnapshot(In)) return;
    if(Aqua46::Decode(In,&Cells)){Days=In[1]; Accumulator=In[2];}
}
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAquaCatch46,"ExtinctionReborn.Aquatic.HarvestAndRestore",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAquaCatch46::RunTest(const FString&)
{
    using namespace Aqua46;
    TArray<Aqua45::Cell> C;
    for(int I=0;I<NumCells;++I) C.AddDefaulted_GetRef().Seed(Aqua45::River,15,FVector::ZeroVector,2);
    int A=Pool(15500),B=Pool(-15500);
    const int Start=Available(C[A]);
    TestTrue(TEXT("River populated"),Start>=4);
    TestEqual(TEXT("Partial net"),Remove(C[A],2),2);
    TestEqual(TEXT("Second pool unaffected"),Available(C[B]),Start);
    TArray<double> Data;
    Encode(C,4.,13.,Data);
    TestEqual(TEXT("Reserve"),Remove(C[A],9999),Start-2);
    TestEqual(TEXT("Exhausted"),Remove(C[A],1),0);
    TestTrue(TEXT("Decode"),Decode(Data,&C));
    TestEqual(TEXT("Stock restored"),Available(C[A]),Start-2);
    Data.Last()=3.5;
    TestFalse(TEXT("Reject invalid year"),Decode(Data,nullptr));
    Data.Pop();
    TestFalse(TEXT("Reject truncation"),Decode(Data,nullptr));
    TestTrue(TEXT("Legacy save"),UERAquaticSubsystem::ValidSnapshot({}));
    return true;
}
#endif

// Preserve the three authored fish. Reuse up to nine runtime fish around them.
void UERAquaticSubsystem::RefreshSchool()
{
    auto* W=GetWorld();
    if(W->GetNetMode()!=NM_Standalone) return;
    auto* Player=UGameplayStatics::GetPlayerPawn(W,0);
    const FVector Centre(-610000,-18350,595);
    const double Range=Player?FVector::Dist(Player->GetActorLocation(),Centre):DBL_MAX;
    AERCreature* Source=nullptr;
    for(const auto& M:School)
        if(auto* A=M.Actor.Get(); A && !A->ActorHasTag("ER_Pool46") && A->ActorHasTag("ER_Tuna40"))
        { Source=A;break; }
    const int Wanted=Source && Range<19000. ? FMath::Clamp(FMath::FloorToInt(Cells[0].Population[24].Number()*.5)-3,0,Range<9000.?9:4) : 0;
    Pool.RemoveAll([](const auto& Ref){return !Ref.IsValid();});
    if(Pool.Num()<Wanted && Source && Source->WalkAnimation && Source->GetMesh()->GetSkeletalMeshAsset())
    {
        const int I=Pool.Num();
        const double A=I*2.39996;
        const FTransform Pose(FRotator(0,A*57.2958,0),Centre+FVector(1000*cos(A),850*sin(A),40*sin(A*3)));
        auto* Fish=W->SpawnActorDeferred<AERCreature>(AERCreature::StaticClass(),Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding);
        if(Fish)
        {
            Fish->SetFlags(RF_Transient);
            Fish->Tags.Add("ER_Tuna40");
            Fish->Tags.Add("ER_Pool46");
            Fish->AutoPossessAI=EAutoPossessAI::Disabled;
            Fish->GetCharacterMovement()->bRunPhysicsWithNoController=true;
            Fish->CreatureID="Tuna";
            Fish->SwimRadius=400.f;
            Fish->WalkSpeed=132.f;
            Fish->WalkAnimation=Source->WalkAnimation;
            Fish->IdleAnimation=Source->IdleAnimation;
            Fish->RunAnimation=Source->RunAnimation;
            auto* Mesh=Fish->GetMesh();
            Mesh->SetSkeletalMeshAsset(Source->GetMesh()->GetSkeletalMeshAsset());
            Mesh->SetRelativeTransform(Source->GetMesh()->GetRelativeTransform());
            Mesh->SetRelativeScale3D(Mesh->GetRelativeScale3D()*(.80+.19*FMath::Abs(sin(A))));
            Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            Fish->FinishSpawning(Pose);
            if(IsValid(Fish)) Pool.Add(Fish);
        }
    }
    for(int I=0;I<Pool.Num();++I)
    {
        auto* A=Pool[I].Get();
        if(!A) continue;
        const bool Active=I<Wanted && A->IsAlive();
        if(A->IsHidden()==Active)
        {
            A->SetActorHiddenInGame(!Active);
            A->SetActorEnableCollision(Active);
            A->SetActorTickEnabled(Active);
            A->GetCharacterMovement()->SetComponentTickEnabled(Active);
            A->GetMesh()->SetComponentTickEnabled(Active);
        }
    }
}

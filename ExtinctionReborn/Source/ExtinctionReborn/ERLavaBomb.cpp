#include "ERLavaBomb.h"
#include "ERResourceNode.h"
#include "ERInventoryComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "ERCreature.h"
#include "ERSurvivalComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/OverlapResult.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/AutomationTest.h"

bool UERVolcanoShake::ModifyCamera(float Dt,FMinimalViewInfo& POV)
{
    if(Strength>.001f)
    {
        const double T=GetWorld()->GetTimeSeconds();
        POV.Rotation.Pitch+=Strength*(.46*sin(68*T)+.18*cos(101*T));
        POV.Rotation.Roll+=Strength*.24*sin(49*T);
        Strength*=FMath::Exp(-3.2f*Dt);
    }
    return false;
}

void AERLavaBomb::Shock(UWorld* W,FVector At,bool bBlast)
{
    if(W->IsNetMode(NM_DedicatedServer)) return;
    auto* Camera=UGameplayStatics::GetPlayerCameraManager(W,0);
    if(!Camera) return;
    const double Range=bBlast?180000.:1150000.;
    const float Gain=1.-FMath::SmoothStep(0.,Range,FVector::Dist(Camera->GetCameraLocation(),At));
    if(Gain<=0) return;
    auto* Sound=LoadObject<USoundWave>(nullptr,bBlast?
        TEXT("/Game/ExtinctionReborn/World/Volcano33/S_ER_Blast.S_ER_Blast"):
        TEXT("/Game/ExtinctionReborn/World/Volcano33/S_ER_Rumble.S_ER_Rumble"));
    if(Sound)
    {
        auto* Audio=UGameplayStatics::SpawnSound2D(W,Sound,Gain*(bBlast?.55f:1.f),FMath::FRandRange(.89f,1.04f));
        UE_LOG(LogTemp,Display,TEXT("VOL44 %s gain %.3f audio %d"),*Sound->GetName(),Gain,Audio!=nullptr);
    }
    auto* Modifier=Camera->FindCameraModifierByClass(UERVolcanoShake::StaticClass());
    if(!Modifier) Modifier=Camera->AddNewCameraModifier(UERVolcanoShake::StaticClass());
    if(auto* Shake=Cast<UERVolcanoShake>(Modifier))
        Shake->Strength=FMath::Max(Shake->Strength,Gain*Gain*(bBlast?1.f:.55f)*(1.-FMath::SmoothStep(0.,250000.,FVector::Dist(Camera->GetCameraLocation(),At))));
}

AERLavaBomb::AERLavaBomb()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Trajectory")));
    Rock=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Basalt"));
    Smoke=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Trail"));
    Flame=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Fire"));
    Chips=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Debris"));
    Flash=CreateDefaultSubobject<UPointLightComponent>(TEXT("ImpactLight"));
    Flash->SetupAttachment(RootComponent);
    Flash->SetCastShadows(false);
    Flash->SetLightColor(FLinearColor(1,.17,.018));
    Flash->SetAttenuationRadius(2300.f);
    Flash->SetIntensity(0);
    for(UStaticMeshComponent* C:TArray<UStaticMeshComponent*>{Rock.Get(),Smoke.Get(),Flame.Get(),Chips.Get()})
    {
        C->SetupAttachment(RootComponent);
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetReceivesDecals(false);
        C->SetCastShadow(C==Rock.Get());
    }
}

void AERLavaBomb::Launch(FVector Speed,float RadiusCm,int32 Seed)
{
    Number=Seed;
    InitialSpeed=Velocity=Speed;
    LaunchPoint=GetActorLocation();
    Radius=RadiusCm;
    SetLifeSpan(60);
    if(GetNetMode()!=NM_DedicatedServer)
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ExtinctionReborn/World/Volcano33/SM_ER_Bomb.SM_ER_Bomb"));
        Rock->SetStaticMesh(Mesh);
        Chips->SetStaticMesh(Mesh);
        Rock->SetRelativeScale3D(FVector(Radius*.01));
        Heat=Rock->CreateDynamicMaterialInstance(0);
        auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
        Smoke->SetStaticMesh(Plane);
        Flame->SetStaticMesh(Plane);
        Smoke->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/World/Volcano32/M_ER_Ash32.M_ER_Ash32")));
        Flame->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ExtinctionReborn/World/Volcano33/M_ER_Fire33.M_ER_Fire33")));
    }
    UE_LOG(LogTemp,Display,TEXT("ER33 Launch %d radius=%.0f"),Seed,Radius);
}

float AERLavaBomb::BlastDamage(float Distance)
{
    return 74.f*(1.f-FMath::SmoothStep(150.f,1250.f,Distance));
}

void AERLavaBomb::Impact(const FHitResult& Hit)
{
    SinceHit=0;
    SetActorLocation(Hit.Location);
    Normal=Hit.ImpactNormal;
    Shock(GetWorld(),Hit.Location,true);
    SetLifeSpan(19);
    if(bMeteor59 && HasAuthority())
    {
        Rock->SetVisibility(false);
        FHitResult Ground;
        const FVector Point=Hit.ImpactPoint;
        bool Found=false;
        for(int I=0;I<25 && !Found;++I)
        {
            const FVector Offset=FRotator(0,I*137.5,0).Vector()*(I?220.+I*21.:0.);
            Found=GetWorld()->LineTraceSingleByChannel(Ground,Point+Offset+FVector(0,0,240),Point+Offset-FVector(0,0,6500),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
                && Ground.GetActor() && Ground.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape")) && Ground.ImpactNormal.Z>.78
                && !GetWorld()->OverlapBlockingTestByChannel(Ground.ImpactPoint+FVector(0,0,115),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(100));
        }
        if(!Found || Ground.ImpactPoint.Size2D()<25000.){UE_LOG(LogTemp,Warning,TEXT("METEOR59 no safe ground at %s"),*Point.ToString());return;}
        using R=ERResourceType;
        const R Table[]={R::Iron,R::Iron,R::Coal,R::Copper,R::Silver,R::Gold,R::Crystal,R::RareMineral,R::Diamond,R::Iron};
        const R Kind=Table[Number%UE_ARRAY_COUNT(Table)];
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fab/Megascans/3D/Rock_Granite_pkjsG/Raw/pkjsG_tier_0/StaticMeshes/pkjsG_tier_0.pkjsG_tier_0"));
        if(!Mesh) return;
        auto SpawnOre = [&](const FTransform& Pose, int32 Amount) -> AERResourceNode*
        {
            auto* Ore=GetWorld()->SpawnActorDeferred<AERResourceNode>(AERResourceNode::StaticClass(),Pose,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if(!Ore) return nullptr;
            Ore->ResourceType=Kind;
            Ore->MaxResources=Amount;
            Ore->AmountPerGather=1;
            Ore->bCanRespawn=false;
            Ore->ResourceMesh->SetStaticMesh(Mesh);
            Ore->ResourceMesh->SetReceivesDecals(false);
            const FString Id=Ore->GetResourceName();
            const FString Path=FString::Printf(TEXT("/Game/ExtinctionReborn/World/Ores59/M_ER59_%s.M_ER59_%s"),*Id,*Id);
            if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path)) Ore->ResourceMesh->SetMaterial(0,Mat);
            Ore->Tags.Add("Meteor59");
            Ore->FinishSpawning(Pose);
            Ore->SetLifeSpan(40.f * 60.f);
            return Ore;
        };
        const int32 Yield=Kind==R::Diamond?4:12;
        const FVector Center=Ground.ImpactPoint;
        auto* Node=SpawnOre(FTransform(FRotator(0,Number%360,0),Center,FVector(2.8,2.4,2.9)),Yield);
        if(!Node) return;
        int32 Fragments=0;
        for(int32 Sector=0; Sector<3; ++Sector)
        {
            for(int32 Try=0; Try<12; ++Try)
            {
                const double Angle=Number%360+120*Sector+(Try%5-2)*16;
                const FVector Target=Center+FRotator(0,Angle,0).Vector()*(395.+Try*32.);
                FHitResult Hit;
                if(!GetWorld()->LineTraceSingleByChannel(Hit,Target+FVector(0,0,500),Target-FVector(0,0,500),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))
                    || !Hit.GetActor() || !Hit.GetActor()->GetClass()->GetName().Contains(TEXT("Landscape"))
                    || Hit.ImpactNormal.Z<.78 || Hit.ImpactPoint.Size2D()<25000.
                    || GetWorld()->OverlapBlockingTestByChannel(Hit.ImpactPoint+FVector(0,0,85),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(75))) continue;
                const FVector Scale(1.25+.11*Sector,1.22,1.3-.08*Sector);
                if(SpawnOre(FTransform(FRotator(0,Angle,0),Hit.ImpactPoint,Scale),Yield/4))
                {
                    ++Fragments;
                    break;
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("METEOR67 main=%d fragments=%d each=%d"),Yield,Fragments,Yield/4);
        const FString Id=Node->GetResourceName();
        if(GEngine) GEngine->AddOnScreenDebugMessage(590,6,FColor::Orange,TEXT("Meteorite | ")+Id+TEXT(" | Mine with pickaxe"));
        UE_LOG(LogTemp,Display,TEXT("METEOR59 landed %s age %.1f"),*Id,Age);
#if WITH_DEV_AUTOMATION_TESTS
        if(FParse::Param(FCommandLine::Get(),TEXT("EROre59")) && FParse::Param(FCommandLine::Get(),TEXT("ERCheckSave")))
        {
            auto* Bag=NewObject<UERInventoryComponent>(this);
            Bag->InventorySlots.SetNum(32); Bag->HotbarSlots.Init(NAME_None,10);
            bool Blocked=!Node->GatherResource(Bag);
            Bag->AddItem("StonePickaxe",TEXT("Stone Pickaxe"),1,1);
            Bag->AssignInventorySlotToHotbar(0,0); Bag->SelectHotbarSlot(0);
            bool Mine=Node->GatherResource(Bag) && Bag->GetItemCount(Node->GetResourceID())>0;
            TSet<FName> Types;
            for(TActorIterator<AERResourceNode> It(GetWorld());It;++It)
                if(It->ActorHasTag("ER_Ore59") && It->NeedsPickaxe() && !Types.Contains(It->GetResourceID()) && It->GatherResource(Bag)) Types.Add(It->GetResourceID());
            UE_LOG(LogTemp,Display,TEXT("ORE59 handBlocked=%d meteorMined=%d minedTypes=%d"),Blocked,Mine,Types.Num());
        }
#endif
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("ER33 Hit %d t=%.2f %s"),Number,Age,*Hit.Location.ToString());
    if(Hit.GetActor() && Hit.GetActor()->IsA<APawn>())
    {
        FHitResult Ground;
        if(GetWorld()->SweepSingleByObjectType(Ground,Hit.Location,Hit.Location-FVector(0,0,5000),
            FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(Radius*.85f)))
        {
            SetActorLocation(Ground.Location);
            Normal=Ground.ImpactNormal;
        }
        else SetLifeSpan(1.5f);
    }
    if(!HasAuthority()) return;
    TArray<FOverlapResult> Targets;
    GetWorld()->OverlapMultiByObjectType(Targets,Hit.Location,FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn),FCollisionShape::MakeSphere(1250.f));
    TSet<AActor*> Seen;
    for(const auto& Overlap:Targets)
    {
        AActor* Target=Overlap.GetActor();
        if(!Target || Seen.Contains(Target)) continue;
        Seen.Add(Target);
        const FVector End=Target->GetActorLocation();
        const float Damage=BlastDamage(FVector::Dist(End,Hit.Location));
        FCollisionQueryParams Query(NAME_None,false,this);
        Query.AddIgnoredActor(Target);
        if(Damage<=0 || GetWorld()->LineTraceTestByChannel(Hit.Location,End,ECC_Visibility,Query)) continue;
        if(auto* Stats=Target->FindComponentByClass<UERSurvivalComponent>())
            Stats->TakeSurvivalDamage(Damage);
        else if(auto* Creature=Cast<AERCreature>(Target))
            Creature->Health=FMath::Max(0.f,Creature->Health-Damage);
        else continue;
        UE_LOG(LogTemp,Display,TEXT("ER33 Damage %s %.1f"),*Target->GetName(),Damage);
    }
}

void AERLavaBomb::Tick(float Dt)
{
    Super::Tick(Dt);
    Age+=Dt;
    if(SinceHit<0)
    {
        const FVector G(0,0,GetWorld()->GetGravityZ()*(bMeteor59?.35:1.));
        const FVector From=GetActorLocation();
        const FVector To=From+Velocity*Dt+G*(.5*Dt*Dt);
        FHitResult Hit;
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_WorldStatic);
        Objects.AddObjectTypesToQuery(ECC_Pawn);
        if(GetWorld()->SweepSingleByObjectType(Hit,From,To,FQuat::Identity,Objects,
            FCollisionShape::MakeSphere(Radius*.88f),FCollisionQueryParams(NAME_None,false,this)))
            Impact(Hit);
        else
        {
            SetActorLocation(To);
            Velocity+=G*Dt;
            Rock->AddLocalRotation(FRotator(84*Dt,53*Dt,37*Dt));
        }
    }
    else SinceHit+=Dt;
    VisualTime+=Dt;
    if(GetNetMode()==NM_DedicatedServer || VisualTime<.024) return;
    VisualTime=0;
    if(SinceHit>=0)
    {
        if(Heat) Heat->SetScalarParameterValue(TEXT("Heat"),FMath::Exp(-SinceHit*.57));
        Flash->SetIntensity(280000.f*FMath::Exp(-SinceHit*5.));
        if(SinceHit>5.)
        {
            SetActorTickInterval(.15f);
            if(SinceHit>16.) Rock->SetRelativeScale3D(FVector(Radius*.01*(1.-FMath::SmoothStep(16.,19.,SinceHit))));
            return;
        }
    }
    DrawEffects();
}

void AERLavaBomb::DrawEffects()
{
    auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);
    if(!Camera) return;
    const FVector Eye=Camera->GetCameraLocation();
    const FVector Here=GetActorLocation();
    const double Gravity=GetWorld()->GetGravityZ()*(bMeteor59?.35:1.);
    for(auto* C:{Smoke.Get(),Flame.Get(),Chips.Get()})
    {
        const bool Dust=C==Smoke.Get(),Debris=C==Chips.Get();
        if(Debris && SinceHit<0) continue;
        TArray<FTransform> Batch;
        const int Count=Debris?20:(bMeteor59?110:26);
        for(int I=0;I<Count;++I)
        {
            const double A=I*2.39996+Number;
            const double F=(I+.5)/Count;
            FVector P;
            double Size;
            if(SinceHit<0)
            {
                const double T=FMath::Max(0.,Age-F*(bMeteor59?(Dust?3.5:1.55):(Dust?1.45:.73)));
                P=LaunchPoint+InitialSpeed*T+FVector(0,0,.5*Gravity*T*T);
                Size=(bMeteor59?3.5:1.)*Radius*.01*(Dust?4.8+F*3.:4.8)*(1.-F);
            }
            else
            {
                const double T=SinceHit;
                const FVector Side=FVector(cos(A),sin(A),0);
                if(Dust)
                {
                    P=Here+Side*(110+F*810)*FMath::Min(1.,T)+FVector(0,0,T*(190+F*210));
                    Size=(4.+T*6.)*(1.-FMath::SmoothStep(1.,4.7,T));
                }
                else
                {
                    const double Life=Debris?1.+1.8*F:.48+F*.55;
                    const double U=FMath::Min(1.,T/Life);
                    P=Here+Side*T*(400.+680.*F)+Normal*(-.5*Gravity*T*(Life-T));
                    Size=(Debris?.26+.52*F:15.-F*8.)*(1.-U);
                }
            }
            const FQuat Q=Debris?FRotator(A*70,Age*180,A*30).Quaternion():
                FRotationMatrix::MakeFromZ((Eye-P).GetSafeNormal()).ToQuat()*FQuat(FVector::UpVector,A);
            Batch.Emplace(Q,P,FVector(FMath::Max(.001,Size)));
        }
        if(C->GetInstanceCount()==0) C->AddInstances(Batch,false,true,false);
        else C->BatchUpdateInstancesTransforms(0,Batch,true,true,true);
    }
}
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERBlastRange,"ExtinctionReborn.Volcano.BlastRange",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERBlastRange::RunTest(const FString&)
{
    TestEqual(TEXT("Centre"),AERLavaBomb::BlastDamage(0),74.f);
    TestEqual(TEXT("Outside"),AERLavaBomb::BlastDamage(1251),0.f);
    TestTrue(TEXT("Falloff"),AERLavaBomb::BlastDamage(600)>AERLavaBomb::BlastDamage(900));
    return true;
}
#endif


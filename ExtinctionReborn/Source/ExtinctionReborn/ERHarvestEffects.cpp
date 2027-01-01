#include "ERCharacter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void AERCharacter::HarvestBurst(FName Id,const FHitResult& Contact)
{
    if (!IsLocallyControlled() || GetNetMode()==NM_DedicatedServer) return;
    const bool Leaf=Id=="Fiber" || Id=="Berries";
    const bool Wood=Id=="Wood";
    static const TSet<FName> Stone={"Stone","Metal","Iron","Copper","Coal","Gold","Silver","Crystal","Diamond","RareMineral"};
    if (!Leaf && !Wood && !Stone.Contains(Id)) return;
    const int32 Index=Leaf?2:Wood?0:1;
    if (!HarvestMeshes.IsValidIndex(Index) || !HarvestMeshes[Index]) return;
    auto* Batch=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient);
    Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Batch->SetCanEverAffectNavigation(false);
    Batch->SetStaticMesh(HarvestMeshes[Index]);
    const FVector Origin=Contact.ImpactPoint+Contact.ImpactNormal*3;
    Batch->SetWorldLocation(Origin);
    Batch->RegisterComponent();
    struct FChip { FVector V; FRotator Spin; double Scale, Floor, HitTime, Bounce; };
    const bool Last=Contact.GetActor() && !Contact.GetActor()->GetActorEnableCollision();
    const int32 Big=Leaf?0:Last?9:4;
    TArray<FChip> Chips;
    FRandomStream R;
    R.GenerateNewSeed();
    for (int32 I=0;I<(Leaf?9:Wood?14:18);++I)
    {
        const FVector Kick=R.VRandCone(Contact.ImpactNormal,1.31f)*R.FRandRange(55,Leaf?130:210);
        const FVector V=Kick+FVector(0,0,R.FRandRange(60,Leaf?118:190));
        const double Scale=I<Big?R.FRandRange(Wood?1.7:2.6,Wood?2.9:4.7):R.FRandRange(.32f,1.04f);
        double Ground=GetActorLocation().Z-GetSimpleCollisionHalfHeight()-Origin.Z;
        if (I<Big)
        {
            FHitResult Land;
            const FVector Probe=Origin+FVector(V.X,V.Y,0)*.62;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ERChip),false,this);
            Query.AddIgnoredActor(Contact.GetActor());
            if (GetWorld()->LineTraceSingleByChannel(Land,Probe+FVector(0,0,85),Probe-FVector(0,0,500),ECC_Visibility,Query))
                Ground=FMath::Min(-1.,Land.ImpactPoint.Z-Origin.Z+Scale*(Wood?.35:.85));
        }
        const double Fall=FMath::Sqrt(FMath::Max(0.,V.Z*V.Z-1960.*Ground));
        Chips.Add({V,FRotator(R.FRandRange(-580,580),R.FRandRange(-440,440),R.FRandRange(-720,720)),Scale,Ground,(V.Z+Fall)/980.,Fall*.23});
        Batch->AddInstance(FTransform::Identity);
    }
    const double Start=GetWorld()->GetTimeSeconds();
    const double Life=Leaf?1.32:Last?4.8:2.7;

    FTimerHandle Timer;
    GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Batch,
        [Batch,Chips=MoveTemp(Chips),Start,Life,Leaf,Big]()
    {
        const double T=Batch->GetWorld()->GetTimeSeconds()-Start;
        if (T>=Life)
        {
            Batch->GetWorld()->GetTimerManager().ClearAllTimersForObject(Batch);
            Batch->DestroyComponent();
            return;
        }
        for (int32 I=0;I<Chips.Num();++I)
        {
            const auto& C=Chips[I];
            FVector D=C.V*T;
            D.Z-=(Leaf?142.:490.)*T*T;
            if (Leaf) D.Y+=10*(FMath::Sin(12*T+I)-FMath::Sin(double(I)));
            const double Length=I<Big?Life:Leaf?1.32:.89;
            const double Scale=C.Scale*(1.-FMath::SmoothStep(Length*.73,Length,T));
            double SpinTime=T;
            if (!Leaf && T>C.HitTime)
            {
                const double U=FMath::Min(T-C.HitTime,C.Bounce/490.);
                D=C.V*(C.HitTime+.34*U);
                D.Z=C.Floor+U*(C.Bounce-490.*U);
                SpinTime=C.HitTime+.4*U;
            }
            else if (Leaf) D.Z=FMath::Max(D.Z,C.Floor);
            Batch->UpdateInstanceTransform(I,FTransform(C.Spin*SpinTime,D,FVector(Scale)),false,I==Chips.Num()-1,true);
        }
    }),1.f/60.f,true);
}

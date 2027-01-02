#include "ERGroundGrassSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LandscapeProxy.h"
#include "Misc/App.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarERGrassBands(
    TEXT("er.GrassBands"), 2, TEXT("Grass detail bands: 1 close, 2 medium, 3 full."));
#if WITH_EDITOR
#include "Editor.h"
#include "LevelEditorViewport.h"
#endif

void UERGroundGrassSubsystem::Deinitialize()
{
    for(auto C:Tiles) if(IsValid(C)) C->DestroyComponent();
    Tiles.Reset();
    Grass.Reset();
    GrassMaterials.Reset();
    Super::Deinitialize();
}

void UERGroundGrassSubsystem::Tick(float)
{
    UWorld* W=GetWorld();
    if(!FApp::CanEverRender() || !W || W->IsNetMode(NM_DedicatedServer) ||
       !W->GetMapName().EndsWith(TEXT("ER_MainWorld"))) return;
    FVector Eye=FVector::ZeroVector;
    if(W->IsGameWorld())
    {
        auto* PC=W->GetFirstPlayerController();
        if(!PC) return;
        FRotator R;
        PC->GetPlayerViewPoint(Eye,R);
    }
    else
    {
#if WITH_EDITOR
        if(!GEditor || GEditor->PlayWorld) return;
        FLevelEditorViewportClient* View=nullptr;
        for(auto* V:GEditor->GetLevelViewportClients())
            if(V && V->GetWorld()==W && V->IsPerspective() && V->Viewport &&
               (!View || V->Viewport==GEditor->GetActiveViewport())) View=V;
        if(!View) return;
        Eye=View->GetViewLocation();
#else
        return;
#endif
    }
    if(!Started)
    {
        Started=true;
        for(const TCHAR* Variant:{TEXT("B"),TEXT("C"),TEXT("E")})
        {
            FString Path=FString::Printf(TEXT("/Game/Fab/Megascans/Plants/Wild_Grass_vlkhcbxia/High/vlkhcbxia_tier_1/StaticMeshes/SM_vlkhcbxia_Var%s.SM_vlkhcbxia_Var%s"),Variant,Variant);
            if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path)) Grass.Add(Mesh);
        }
    }
    if(Grass.IsEmpty()) return;
    if (GrassMaterials.IsEmpty())
    {
        for (const FStaticMaterial& Slot : Grass[0]->GetStaticMaterials())
        {
            auto* Mat = UMaterialInstanceDynamic::Create(Slot.MaterialInterface, this);
            GrassMaterials.Add(Mat);
            if (!Mat) continue;
            const FLinearColor Tint(.36f,.408f,.38f,1.f);
            Mat->SetVectorParameterValue(TEXT("Base Color Tint"),Tint);
            Mat->SetVectorParameterValue(TEXT("Base Color Tint Leaves"),Tint);
            Mat->SetVectorParameterValue(TEXT("Base Color Tint Leaf Backside"),FLinearColor(.51f,.53f,.48f,1.f));
            Mat->SetVectorParameterValue(TEXT("Translucency Tint Leaves"),Tint);
            const FLinearColor Controls(1.f,1.f,1.85f,0.f);
            Mat->SetVectorParameterValue(TEXT("Base Color Controls Leaves"),Controls);
            Mat->SetVectorParameterValue(TEXT("Translucency Controls Leaves"),Controls);
            Mat->SetVectorParameterValue(TEXT("Base Color Controls"),Controls);
            Mat->SetScalarParameterValue(TEXT("Specular Leaves"),.12f);
            Mat->SetScalarParameterValue(TEXT("Constant Specular"),.12f);
        }
    }
    // Overlap progressively sparser layers. Ground traces stay bounded at 16 per tile.
    struct FDetail { int Size, Radius, Cells; double NearStart, NearEnd, Start, End, Sink, Scale, Height; };
    static constexpr FDetail Detail[] = {
        {800,4,6,0.,0., 900.,2500.,18.,1.21,1.},
        {1600,5,4,0.,0., 2400.,6900.,23.,1.66,1.19},
        {2400,6,3,1800.,4600., 5500.,12300.,27.,1.93,1.42}
    };
    const int32 Limit=FMath::Clamp(CVarERGrassBands.GetValueOnGameThread(),1,3);
    for (int32 Layer=0; Layer<3; ++Layer)
    {
        auto& State=Bands[Layer];
        auto& Active=State.Active;
        auto& Retry=State.Retry;
        const auto& Band=Detail[Layer];
        const int Size=Band.Size, Radius=Band.Radius;
        FIntPoint Center(FMath::FloorToInt(Eye.X/Size),FMath::FloorToInt(Eye.Y/Size));
        if (Layer >= Limit || Eye.Z > 9000)
        {
            for (const auto& Pair : Active)
            {
                Tiles[Pair.Value]->ClearInstances();
                Free.Add(Pair.Value);
            }
            State = FGrassBand{};
            continue;
        }
        const double Now=FPlatformTime::Seconds();
        const bool Moved = FVector::DistSquared2D(Eye,State.LastEye) >= FMath::Square(Size*.042);
        if (Center!=State.LastCell) State.NextScan=0.;
        if (!Moved && Now<State.NextScan) continue;
        State.LastCell=Center;
        for(auto I=Active.CreateIterator();I;++I)
            if((I.Key()-Center).SizeSquared()>(Radius+1)*(Radius+1))
            {
                Tiles[I.Value()]->ClearInstances();
                Free.Add(I.Value());
                I.RemoveCurrent();
            }
        for(auto I=Retry.CreateIterator();I;++I)
            if(I.Value()<Now || (I.Key()-Center).SizeSquared()>(Radius+1)*(Radius+1)) I.RemoveCurrent();
        // Sink distant tufts below the terrain before their tile is recycled.
        auto Fade=[&](FVector Position)
        {
            const double D=FVector::Dist2D(Eye,Position);
            const double Outer=FMath::SmoothStep(Band.Start,Band.End,D);
            const double Inner=Layer<2?0.:1.-FMath::SmoothStep(Band.NearStart,Band.NearEnd,D);
            Position.Z=-Band.Sink*FMath::Max(Outer,Inner);
            return Position;
        };
        if (Moved) State.LastEye=Eye;
        for(const auto& Pair:Active)
        {
            auto* Component=Tiles[Pair.Value].Get();
            FVector Before=Component->GetComponentLocation();
            FVector After=Fade(Before);
            if(FMath::Abs(After.Z-Before.Z)>.15) Component->SetWorldLocation(After);
        }
        if (Now<State.NextScan) continue;
        TArray<FIntPoint> Pending;
        for(int X=-Radius;X<=Radius;++X)
            for(int Y=-Radius;Y<=Radius;++Y)
            {
                FIntPoint K=Center+FIntPoint(X,Y);
                if(X*X+Y*Y<=Radius*Radius && !Active.Contains(K) && !Retry.Contains(K)) Pending.Add(K);
            }
        Pending.Sort([Center](FIntPoint A,FIntPoint B){return (A-Center).SizeSquared()<(B-Center).SizeSquared();});
        int Budget=Layer==0?3:2;
        State.NextScan=Pending.Num()>Budget?Now:Now+.25;
        for(FIntPoint K:Pending)
        {
            if(--Budget<0) break;
            FRandomStream RNG(HashCombineFast(GetTypeHash(K.X),GetTypeHash(K.Y)));
            FVector Origin(K.X*Size+Size/2,K.Y*Size+Size/2,0);
            TArray<FTransform> Batch;
            const int Step=Size/4;
            const int Cells=Band.Cells;
            const double Spacing=double(Step)/Cells;
            Batch.Reserve(16*Cells*Cells);
            for(int A=-3*Step/2;A<=3*Step/2;A+=Step)
            for(int B=-3*Step/2;B<=3*Step/2;B+=Step)
            {
                FVector P=Origin+FVector(A,B,0);
                double Y=P.Y*.01;
                double Coast=-4300+180*sin(Y*.0017)+73*cos(Y*.004)+24*sin(Y*.011)+8*cos(Y*.023);
                if(P.X<100*(Coast+260) || FMath::Abs(P.X)>790000 || FMath::Abs(Y)>7900) continue;
                // Coast16 map coordinates in metres, with a soft transition at biome edges.
                const double X=P.X*.01;
                const double BX=X+147*sin(Y*.002)+64*cos(Y*.007);
                const double BY=Y+245*sin(X*.001)+63*sin(X*.005);
                const double Inland=FMath::SmoothStep(320.,1050.,X-Coast);
                const double Temperate=FMath::SmoothStep(-3700.,-2600.,BY)*(1.-FMath::SmoothStep(3100.,4000.,BX));
                const double City=1.-FMath::SmoothStep(1100.,1750.,FVector2D(BX-1600,BY-1850).Size());
                const double Jungle=FMath::SmoothStep(1800.,2600.,BY)*(1.-FMath::SmoothStep(0.,1300.,BX));
                const double Density=Inland*Temperate*(1.-.86*City)*(1.-.38*Jungle);
                if(Density<=0.) continue;
                FHitResult H;
                if(!W->LineTraceSingleByChannel(H,P+FVector(0,0,3500),P-FVector(0,0,3500),ECC_Visibility)
                    || !Cast<ALandscapeProxy>(H.GetActor()) || H.ImpactNormal.Z<.8) continue;
                const FVector N=H.ImpactNormal;
                for(int U=0;U<Cells;++U)
                for(int V=0;V<Cells;++V)
                {
                    if(RNG.FRand()>=Density) continue;
                    double DX=(U+.5-Cells*.5+RNG.FRandRange(-.47,.47))*Spacing;
                    double DY=(V+.5-Cells*.5+RNG.FRandRange(-.47,.47))*Spacing;
                    FVector Root=H.ImpactPoint-Origin+FVector(DX,DY,-.8-(DX*N.X+DY*N.Y)/N.Z);
                    double Width=Band.Scale*RNG.FRandRange(1.12,1.81);
                    Batch.Emplace(FRotator(0,RNG.FRand()*360,0),Root,FVector(Width,Width,RNG.FRandRange(.46,.93)*Band.Height));
                }
            }
            if(Batch.IsEmpty()){Retry.Add(K,Now+4);continue;}
            if(Free.IsEmpty())
            {
                auto* MeshComp=NewObject<UInstancedStaticMeshComponent>(this,NAME_None,RF_Transient|RF_DuplicateTransient|RF_TextExportTransient);
                MeshComp->SetCanEverAffectNavigation(false);
                MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                MeshComp->SetGenerateOverlapEvents(false);
                MeshComp->SetReceivesDecals(false);
                MeshComp->SetCastShadow(false);
    
    
                MeshComp->RegisterComponentWithWorld(W);
                Free.Add(Tiles.Add(MeshComp));
            }
            int Index=Free.Pop();
            auto* C=Tiles[Index].Get();
            C->SetStaticMesh(Grass[Layer % Grass.Num()]);
            for(int32 Slot=0;Slot<GrassMaterials.Num();++Slot)
                if(GrassMaterials[Slot]) C->SetMaterial(Slot,GrassMaterials[Slot]);
    
            C->SetForcedLodModel(2+Layer);
            C->SetCullDistances(int32(Band.End)+Size,int32(Band.End)+Size*2);
            C->SetWorldLocation(Fade(Origin));
            C->AddInstances(Batch,false,false,false);
            Active.Add(K,Index);
            if(Active.Num()==1 && FParse::Param(FCommandLine::Get(),TEXT("ERGrass28")))
                UE_LOG(LogTemp,Display,TEXT("GRASS28 game=%d count=%d at %s"),W->IsGameWorld(),C->GetInstanceCount(),*Origin.ToString());
        }
    }
}





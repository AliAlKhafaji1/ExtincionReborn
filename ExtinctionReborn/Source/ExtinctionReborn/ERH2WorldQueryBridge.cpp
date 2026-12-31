#include "ERH2WorldQueryBridge.h"

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

ERBuildingLayout::FBuildEvidence ERH2WorldQueryBridge::GatherPlacementEvidence(
    UWorld* World,const FTransform& GridToWorld,
    const ERBuildingLayout::FBuildRequest& Request,const AActor* IgnoreActor)
{
    using namespace ERBuildingLayout;
    FBuildEvidence Evidence;
    if(!IsInGameThread() || !IsValid(World) || GridToWorld.ContainsNaN() ||
        !GridToWorld.GetScale3D().Equals(FVector::OneVector,0.0001) ||
        !GridToWorld.GetRotation().IsNormalized() ||
        !GridToWorld.GetRotation().RotateVector(FVector::UpVector).Equals(FVector::UpVector,0.0001))
        return Evidence;

    FBuildQueryPlan Plan;
    if(!TryMakeWorldQueryPlan(Request,Plan)) return Evidence;
    Evidence.HasAnchor=true;
    Evidence.Part=Request.Part;
    Evidence.Anchor=Plan.Resolved.Anchor;

    FCollisionQueryParams Params(SCENE_QUERY_STAT(ERH2BuildChecks),false);
    if(IsValid(IgnoreActor)) Params.AddIgnoredActor(IgnoreActor);
    const auto WorldPoint=[&](FPoint3 P)
    {
        return GridToWorld.TransformPosition(FVector(P.X,P.Y,P.Z));
    };

    // Terrain samples must hit a static, sufficiently upward-facing surface.
    // Static meshes can also qualify; landscape-only filtering can be added later.
    FCollisionObjectQueryParams GroundObjects;
    GroundObjects.AddObjectTypesToQuery(ECC_WorldStatic);
    for(std::size_t Index=0;Index<Plan.GroundTraces.size();++Index)
    {
        const auto& Trace=Plan.GroundTraces[Index];
        FHitResult Hit;
        if(World->LineTraceSingleByObjectType(Hit,WorldPoint(Trace.Start),WorldPoint(Trace.End),
            GroundObjects,Params) && !Hit.bStartPenetrating && Hit.ImpactNormal.Z>=0.7)
        {
            const FVector Local=GridToWorld.InverseTransformPosition(Hit.ImpactPoint);
            Evidence.Ground[Index]={true,Local.Z};
        }
    }

    // Conservative object overlap: even query-only objects of these types can
    // obstruct. No global collision configuration is changed.
    FCollisionObjectQueryParams Obstacles;
    Obstacles.AddObjectTypesToQuery(ECC_WorldStatic);
    Obstacles.AddObjectTypesToQuery(ECC_WorldDynamic);
    Obstacles.AddObjectTypesToQuery(ECC_Pawn);
    Obstacles.AddObjectTypesToQuery(ECC_PhysicsBody);
    Obstacles.AddObjectTypesToQuery(ECC_Vehicle);
    Obstacles.AddObjectTypesToQuery(ECC_Destructible);
    for(const auto& Box:Plan.ClearanceBoxes)
    {
        const FVector Center=GridToWorld.TransformPosition(FVector(Box.X,Box.Y,Box.Z));
        const FCollisionShape Shape=FCollisionShape::MakeBox(FVector(Box.SizeX/2,Box.SizeY/2,Box.SizeZ/2));
        if(World->OverlapAnyTestByObjectType(Center,GridToWorld.GetRotation(),Obstacles,Shape,Params))
        {
            Evidence.Clearance=EClearance::Blocked;
            return Evidence;
        }
    }
    Evidence.Clearance=EClearance::Clear;
    return Evidence;
}

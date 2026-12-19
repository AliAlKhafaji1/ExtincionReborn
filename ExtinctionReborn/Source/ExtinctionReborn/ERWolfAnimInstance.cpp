#include "ERWolfAnimInstance.h"
#include "ERCreature.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TwoBoneIK.h"

namespace
{
struct FPawContact
{
    int32 Bone = INDEX_NONE;
    bool Grounded = false;
    bool Locked = false;
    FVector Anchor = FVector::ZeroVector;
    double GroundZ = 0;
    float Weight = 0;
};

struct FERWolfProxy final : FAnimInstanceProxy
{
    explicit FERWolfProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

    FPawContact Paws[4];
    FTransform Body = FTransform::Identity;
    UAnimSequence* Clips[3] = {};
    double Times[3] = {};
    double StridePhase = 0.;
    float MoveAlpha = 0;
    float RunAlpha = 0;
    float Step = 0;
    bool Ready = false;
    bool TraceEnabled = false;
    bool Measure = false;
    int32 Samples = 0;
    double RawDistance = 0;
    double CorrectedDistance = 0;

    // UObject access and collision queries stay on the game thread.
    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance, Dt);
        Ready = false;
        auto* Mesh = Instance->GetSkelMeshComponent();
        auto* Wolf = Mesh ? Cast<AERCreature>(Mesh->GetOwner()) : nullptr;
        if (!Wolf || !Wolf->IdleAnimation || !Wolf->WalkAnimation || !Wolf->RunAnimation) return;

        Clips[0] = Wolf->IdleAnimation;
        Clips[1] = Wolf->WalkAnimation;
        Clips[2] = Wolf->RunAnimation;
        const float Speed = Wolf->GetVelocity().Size2D();
        Step = FMath::Clamp(Dt, 0.f, .1f);
        MoveAlpha = FMath::FInterpConstantTo(MoveAlpha, FMath::Clamp((Speed-3.f)/35.f,0.f,1.f), Step, 7.f);
        RunAlpha = FMath::FInterpConstantTo(RunAlpha, FMath::Clamp((Speed-155.f)/120.f,0.f,1.f), Step, 6.f);
        const float Walk = FMath::Max(1.f, Wolf->WalkClipSpeed);
        const float Run = FMath::Max(1.f, Wolf->RunClipSpeed);
        const float Rates[] = {1.f, FMath::Clamp(Speed/Walk,0.f,2.1f), FMath::Clamp(Speed/Run,0.f,1.5f)};
        for (int32 I=0; I<3; ++I)
        {
            const double Length = Clips[I]->GetPlayLength();
            if (Length <= 0.) return;
            Times[I] = FMath::Fmod(Times[I] + Dt*Rates[I], Length);
        }
        // Original preview rigs share stance timing. Advance by distance, keeping
        // both gaits in phase while the lengths of their steps interpolate.
        if (Wolf->bPreviewAgent)
        {
            const float StartRun = Wolf->WalkSpeed * 1.04f;
            RunAlpha = FMath::Clamp((Speed - StartRun) / FMath::Max(30.f, StartRun * .45f), 0.f, 1.f);
            const double Stride = FMath::Lerp(double(Walk * Clips[1]->GetPlayLength()),
                double(Run * Clips[2]->GetPlayLength()), double(RunAlpha));
            StridePhase = FMath::Fmod(StridePhase + Speed * Dt / FMath::Max(1., Stride), 1.);
            Times[1] = StridePhase * Clips[1]->GetPlayLength();
            Times[2] = StridePhase * Clips[2]->GetPlayLength();
            TraceEnabled = false;
            Ready = true;
            return;
        }
        Body = Mesh->GetComponentTransform();
        static const bool TestPaws = FParse::Param(FCommandLine::Get(), TEXT("ERTestPaws"));
        Measure = TestPaws;
        TraceEnabled = Wolf->GetCharacterMovement()->IsMovingOnGround() &&
            (Mesh->WasRecentlyRendered(.3f) || TestPaws);
        static const FName Names[] = {TEXT("finger_L"), TEXT("finger_R"), TEXT("toe_L"), TEXT("toe_R")};
        FCollisionQueryParams Query(SCENE_QUERY_STAT(ERWolfPaws), false, Wolf);
        for (int32 I=0; I<4; ++I)
        {
            auto& Paw = Paws[I];
            Paw.Bone = Mesh->GetBoneIndex(Names[I]);
            Paw.Grounded = false;
            if (TraceEnabled && Paw.Bone != INDEX_NONE)
            {
                FVector P = Mesh->GetSocketLocation(Names[I]);
                P.Z = Body.GetLocation().Z;
                FHitResult Hit;
                const FVector Height(0,0,35);
                if (Wolf->GetWorld()->LineTraceSingleByChannel(Hit,P+Height,P-Height,ECC_Visibility,Query)
                    && Hit.ImpactNormal.Z > .7f)
                {
                    Paw.Grounded = true;
                    Paw.GroundZ = Hit.ImpactPoint.Z;
                }
            }
        }
        Ready = true;
    }

    void Sample(FPoseContext& Pose, int32 I)
    {
        Pose.ResetToRefPose();
        FAnimationPoseData Data(Pose);
        Clips[I]->GetAnimationPose(Data,FAnimExtractContext(Times[I],false,{},true));
    }

    static FTransform Component(const FCompactPose& Pose, FCompactPoseBoneIndex Bone)
    {
        FTransform T = Pose[Bone];
        for (auto Parent=Pose.GetParentBoneIndex(Bone); Parent.IsValid(); Parent=Pose.GetParentBoneIndex(Parent))
            T *= Pose[Parent];
        return T;
    }

    bool Plant(FCompactPose& Pose, FPawContact& Paw)
    {
        if (!Paw.Grounded)
        {
            Paw.Locked = false;
            Paw.Weight = 0;
            return false;
        }
        const auto Toe = Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Paw.Bone));
        if (!Toe.IsValid()) return false;
        const auto End = Pose.GetParentBoneIndex(Toe);
        if (!End.IsValid()) return false;
        const auto Joint = Pose.GetParentBoneIndex(End);
        if (!Joint.IsValid()) return false;
        const auto Root = Pose.GetParentBoneIndex(Joint);
        if (!Root.IsValid()) return false;
        const auto Parent = Pose.GetParentBoneIndex(Root);
        if (!Parent.IsValid()) return false;

        const FTransform Base = Component(Pose,Parent);
        FTransform A = Pose[Root]*Base, B = Pose[Joint]*A, C = Pose[End]*B;
        const FVector Tip = (Pose[Toe]*C).GetLocation();
        const FVector WorldTip = Body.TransformPosition(Tip);
        // The toe pivots are 3 cm above the sole in the unscaled Dire Wolf rig.
        if (Tip.Z > 7. || FVector::DistSquared2D(Paw.Anchor,WorldTip) > 144.)
            Paw.Locked = false;
        if (!Paw.Locked && Tip.Z < 4.5)
        {
            Paw.Anchor = WorldTip;
            Paw.Locked = true;
        }
        Paw.Weight = FMath::FInterpConstantTo(Paw.Weight,Paw.Locked ? 1.f : 0.f,Step,18.f);
        if (Paw.Weight <= 0.f) return false;
        Paw.Anchor.Z = Paw.GroundZ + 3.*Body.GetScale3D().Z;
        const FVector Delta = (Body.InverseTransformPosition(Paw.Anchor)-Tip).GetClampedToMaxSize(12.) * Paw.Weight;
        const FVector Pole = B.GetLocation() + (B.GetLocation() - (A.GetLocation()+C.GetLocation())*.5)*3.;
        const FQuat EndOrientation = C.GetRotation();
        AnimationCore::SolveTwoBoneIK(A,B,C,Pole,C.GetLocation()+Delta,false,1.,1.);
        C.SetRotation(EndOrientation);
        Pose[Root] = A.GetRelativeTransform(Base);
        Pose[Joint] = B.GetRelativeTransform(A);
        Pose[End] = C.GetRelativeTransform(B);
        if (Measure && Paw.Locked && Paw.Weight >= 1.f && MoveAlpha > .9f)
        {
            // Compare both poses against the same fixed world-space stance anchor.
            const FVector Solved = Body.TransformPosition((Pose[Toe]*C).GetLocation());
            RawDistance += FVector::Dist2D(WorldTip,Paw.Anchor);
            CorrectedDistance += FVector::Dist2D(Solved,Paw.Anchor);
            if (++Samples % 500 == 0)
                UE_LOG(LogTemp, Verbose, TEXT("ER Stance: samples=%d before=%.3f after=%.3f"),
                    Samples,RawDistance/Samples,CorrectedDistance/Samples);
        }
        return true;
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
        if (!Ready) { Output.ResetToRefPose(); return true; }
        Sample(Output,0);
        FPoseContext Next(Output);
        const float Weights[] = {1.f,MoveAlpha,RunAlpha};
        for (int32 I=1; I<=2; ++I)
        {
            if (Weights[I] <= 0.f) continue;
            Sample(Next,I);
            for (auto Bone : Output.Pose.ForEachBoneIndex())
                Output.Pose[Bone].BlendWith(Next.Pose[Bone],Weights[I]);
        }
        int32 Contacts = 0;
        for (auto& Paw : Paws) Contacts += Plant(Output.Pose,Paw);
        Output.Pose.NormalizeRotations();
        UE_LOG(LogTemp, VeryVerbose, TEXT("ER Paws: %d move=%.2f run=%.2f"),Contacts,MoveAlpha,RunAlpha);
        return true;
    }
};
}

FAnimInstanceProxy* UERWolfAnimInstance::CreateAnimInstanceProxy()
{
    return new FERWolfProxy(this);
}

void UERWolfAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy)
{
    delete static_cast<FERWolfProxy*>(Proxy);
}

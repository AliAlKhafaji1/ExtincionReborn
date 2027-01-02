#include "EREquipmentView.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Misc/AutomationTest.h"

namespace ERMotion
{
    bool IsStride(FName Clip)
    {
        static const TSet<FName> Cycles={"Sprint","Walk","WalkLeft","WalkRight","WalkBack",
            "Run","RunLeft","RunRight","RunBack","RunFrontLeft","RunFrontRight","RunBackLeft","RunBackRight",
            "WalkFrontLeft","WalkFrontRight","WalkBackLeft","WalkBackRight","CrouchWalk","CrouchWalkLeft","CrouchWalkRight","CrouchWalkBack"};
        return Cycles.Contains(Clip);
    }
    float TransferStride(FName From,FName To,float Time,float Length,float NextLength)
    {
        if (!IsStride(From) || !IsStride(To) || !FMath::IsFinite(Time) ||
            !FMath::IsFinite(Length) || !FMath::IsFinite(NextLength) ||
            Length<=KINDA_SMALL_NUMBER || NextLength<=0.f || Time<=0.f) return 0.f;
        return FMath::Fmod(Time,Length)/Length*NextLength;
    }
    FName Direction(FName State,const FVector& Local)
    {
        if (State!="Walk" && State!="Run" && State!="CrouchWalk") return State;
        const bool Side=FMath::Abs(Local.Y)>FMath::Abs(Local.X);
        if (!Side && Local.X>=0) return State;
        const TCHAR* Suffix=Side?(Local.Y>0?TEXT("Right"):TEXT("Left")):TEXT("Back");
        return FName(*(State.ToString()+Suffix));
    }
    FName Select(bool Swim,bool Air,bool Low,float Vertical,float Speed,FName Last)
    {
        const bool Moving=Speed>5.f;
        if (Swim) return Moving?TEXT("Swim"):TEXT("Float");
        if (Air) return Vertical>0?TEXT("Jump"):TEXT("Fall");
        if (Low) return Moving?TEXT("CrouchWalk"):TEXT("CrouchIdle");
        if (!Moving) return TEXT("Idle");
        return Speed>(Last==TEXT("Run")?540.f:570.f)?TEXT("Run"):TEXT("Walk");
    }
}
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERStridePhase,"ExtinctionReborn.H1.StridePhase",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERStridePhase::RunTest(const FString&)
{
    using ERMotion::TransferStride;
    TestEqual(TEXT("Turn during walk"),TransferStride("Walk","WalkLeft",.25f,1.f,2.f),.5f);
    TestEqual(TEXT("Run after crouch"),TransferStride("CrouchWalkRight","RunBack",1.5f,2.f,1.f),.75f);
    TestEqual(TEXT("Loop boundary"),TransferStride("Run","Walk",1.f,1.f,2.f),0.f);
    TestEqual(TEXT("Land"),TransferStride("Fall","Walk",.4f,1.f,1.f),0.f);
    TestEqual(TEXT("Gather ends"),TransferStride(NAME_None,"Walk",.5f,1.f,1.f),0.f);
    TestEqual(TEXT("No length"),TransferStride("Run","Walk",.5f,0.f,1.f),0.f);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERSurvivorMotion,"ExtinctionReborn.H1.SurvivorMotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERSurvivorMotion::RunTest(const FString&)
{
    using ERMotion::Select;
    TestTrue(TEXT("Forward"),ERMotion::Direction("Walk",{300,60,0})=="Walk");
    TestTrue(TEXT("Back"),ERMotion::Direction("Run",{-400,10,0})=="RunBack");
    TestTrue(TEXT("Right"),ERMotion::Direction("CrouchWalk",{10,150,0})=="CrouchWalkRight");
    TestTrue(TEXT("Left"),ERMotion::Direction("Walk",{0,-200,0})=="WalkLeft");
    TestTrue(TEXT("Air"),ERMotion::Direction("Fall",{0,-200,-100})=="Fall");
    TestTrue(TEXT("Idle jitter"),Select(false,false,false,0,3,NAME_None)=="Idle");
    TestTrue(TEXT("Walk"),Select(false,false,false,0,450,NAME_None)=="Walk");
    TestTrue(TEXT("Sprint"),Select(false,false,false,0,850,NAME_None)=="Run");
    TestTrue(TEXT("Hysteresis"),Select(false,false,false,0,550,"Run")=="Run" && Select(false,false,false,0,550,"Walk")=="Walk");
    TestTrue(TEXT("Jump"),Select(false,true,false,120,0,NAME_None)=="Jump");
    TestTrue(TEXT("Fall"),Select(false,true,false,-120,0,NAME_None)=="Fall");
    TestTrue(TEXT("Crouch"),Select(false,false,true,0,100,NAME_None)=="CrouchWalk" && Select(false,false,true,0,0,NAME_None)=="CrouchIdle");
    TestTrue(TEXT("Water"),Select(true,false,false,0,0,NAME_None)=="Float" && Select(true,false,false,-100,100,NAME_None)=="Swim");
    return true;
}
#endif
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "ERCharacter.h"
#include "ERInventoryComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Camera/CameraComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Misc/PackageName.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Animation/SkeletalMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "Animation/AnimData/IAnimationDataModel.h"
namespace ERFieldMotion
{
    static void Evaluate(USkeletalMeshComponent* Mesh)
    {
        Mesh->TickAnimation(0.f,false);
        Mesh->RefreshBoneTransforms();
        Mesh->UpdateComponentToWorld();
        Mesh->MarkRenderDynamicDataDirty();
    }
    static FAutoConsoleCommandWithWorld EvaluateStudio(
        TEXT("ER.Field.EvaluateStudio"),TEXT("Refresh transient ER studio actors only"),
        FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
        {
            if (!World || World->WorldType!=EWorldType::Editor) return;
            for (TActorIterator<ASkeletalMeshActor> It(World);It;++It)
                if (It->HasAnyFlags(RF_Transient) && It->ActorHasTag("ERFieldStudio"))
                    Evaluate(It->GetSkeletalMeshComponent());
        }));
    FName Gait(float Speed,FName Previous)
    {
        if (Speed < 5.f) return "Idle";
        if (Speed >= (Previous=="Sprint"?605.f:650.f)) return "Sprint";
        if (Speed >= (Previous=="Run" || Previous=="Sprint"?225.f:255.f)) return "Run";
        return "Walk";
    }
    float Reference(FName Name)
    {
        return Name=="Walk"?140.f:Name=="Run"?450.f:Name=="Sprint"?850.f:0.f;
    }
    USkeletalMesh* Load(TMap<FName,TObjectPtr<UAnimSequence>>& Clips)
    {
        const TCHAR* FabricPath=TEXT("/Game/Developers/ER_Field01/Fabric01/SK_FieldFabric.SK_FieldFabric");
        const TCHAR* FitPath=TEXT("/Game/Developers/ER_Field01/Fit05/SK_FieldFit05.SK_FieldFit05");
        auto* Skin=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Developers/ER_Field01/Pack12/SK_Pack12.SK_Pack12"));
        if (!Skin) Skin=LoadObject<USkeletalMesh>(nullptr,FitPath);
        if (!Skin) Skin=LoadObject<USkeletalMesh>(nullptr,FabricPath);
        if (!Skin) Skin=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Developers/ER_Field01/JacketBody/JacketFit.JacketFit"));
        if (!Skin || !Skin->GetSkeleton()) return nullptr;
        TMap<FName,TObjectPtr<UAnimSequence>> Verified;
        for (const FString& Name : {FString(TEXT("Idle")),FString(TEXT("Walk")),FString(TEXT("Run")),FString(TEXT("Sprint"))})
        {
            const FString Path=Name=="Idle"?TEXT("JacketBody/JacketFit_Anim.JacketFit_Anim"):
                FString::Printf(TEXT("%s/%s_Anim.%s_Anim"),*Name,*Name,*Name);
            auto* Clip=LoadObject<UAnimSequence>(nullptr,*(TEXT("/Game/Developers/ER_Field01/")+Path));
            if (!Clip || Clip->GetSkeleton()!=Skin->GetSkeleton() || Clip->GetPlayLength()<=0.f) return nullptr;
            Verified.Add(FName(*(TEXT("Field_")+Name)),Clip);
        }
        Clips.Append(Verified);
        return Skin;
    }
}
#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERFieldMotionTest,"ExtinctionReborn.H1.FieldMotion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERFieldMotionTest::RunTest(const FString&)
{
    using namespace ERFieldMotion;
    TMap<FName,TObjectPtr<UAnimSequence>> Clips;
    auto* Skin=Load(Clips);
    if (!TestNotNull(TEXT("Field mesh and four compatible sequences"),Skin)) return false;
    TestEqual(TEXT("Clip count"),Clips.Num(),4);
    auto* FP=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Developers/ER_Field01/FP06/FPReady.FPReady"));
    if (!TestNotNull(TEXT("First-person sleeves and hands"),FP)) return false;
    TestTrue(TEXT("Shared arm skeleton"),FP->GetSkeleton()==Skin->GetSkeleton());
    TestEqual(TEXT("Skin and jacket"),FP->GetMaterials().Num(),2);
    for (const auto& Surface : FP->GetMaterials())
        TestNotNull(TEXT("Arm material"),Surface.MaterialInterface.Get());
    for (const FString& Label : {FString(TEXT("FPReady_Anim")),FString(TEXT("FPGather_Anim")),FString(TEXT("FPHold_Anim")),FString(TEXT("FPWork_Anim")),FString(TEXT("FPBrace_Anim")),FString(TEXT("FPDig_Anim"))})
    {
        const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/%s/%s.%s"),Label.StartsWith(TEXT("FPBrace")) || Label.StartsWith(TEXT("FPDig")) ? TEXT("FP07"):TEXT("FP06"),*Label,*Label);
        auto* ArmClip=LoadObject<UAnimSequence>(nullptr,*Path);
        if (!TestNotNull(TEXT("First-person animation"),ArmClip)) return false;
        TestTrue(TEXT("Arm sequence compatibility"),ArmClip->GetSkeleton()==FP->GetSkeleton());
        Clips.Add(FName(*Label),ArmClip);
    }
    TestEqual(TEXT("Fitted harness and boot lining"),Skin->GetFName(),FName(TEXT("SK_Pack12")));
    const double Height=Skin->GetBounds().BoxExtent.Z*2.0;
    TestTrue(TEXT("Standing bounds in centimetres"),Height>175.0 && Height<195.0);
    TSet<FName> BoundFabrics;
    for (const auto& Slot : Skin->GetMaterials())
        if (Slot.MaterialInterface && Slot.MaterialInterface->GetPathName().StartsWith(TEXT("/Game/Developers/ER_Field01/Fabric01/")))
            BoundFabrics.Add(Slot.MaterialSlotName);
    for (const FName Slot : {FName("WaxedOlive"), FName("Anthracite"), FName("FieldCanvas"), FName("Saddle")})
        TestTrue(*FString::Printf(TEXT("Fabric binding %s"),*Slot.ToString()), BoundFabrics.Contains(Slot));
    const auto& Ref=Skin->GetRefSkeleton();
    const auto RootScale=Ref.GetRefBonePose()[0].GetScale3D();
    for (const auto& Entry : Clips)
    {
        const auto* Model=Entry.Value->GetDataModel();
        if (!TestNotNull(TEXT("Animation tracks"),Model)) return false;
        for (int32 Frame=0;Frame<Model->GetNumberOfKeys();++Frame)
        {
            const auto Key=Model->GetBoneTrackTransform(Ref.GetBoneName(0),FFrameNumber(Frame));
            if (!TestTrue(TEXT("Root matches mesh scale"),Key.GetScale3D().Equals(RootScale,.01))) return false;
        }
    }
    for (int32 Index=0;Index<Skin->GetMaterials().Num();++Index)
        TestNotNull(TEXT("Bound surface"),Skin->GetMaterials()[Index].MaterialInterface.Get());
    for (const FName Key : {FName("Idle"),FName("Walk"),FName("Run"),FName("Sprint")})
        TestEqual(TEXT("Authoring speed"),Gait(Reference(Key),NAME_None),Key);
    TestTrue(TEXT("Stable near run"),Gait(240,"Run")=="Run" && Gait(240,"Walk")=="Walk");
    TestTrue(TEXT("Stable near sprint"),Gait(620,"Sprint")=="Sprint" && Gait(620,"Run")=="Run");
    TestEqual(TEXT("Sprint phase"),ERMotion::TransferStride("Run","Sprint",.25f,1.f,.5f),.125f);
    return true;
}
#endif
#endif

namespace ERVisuals
{
    template<class T> T* Asset(const FString& Name)
    {
        const FString Package=TEXT("/Game/ExtinctionReborn/Equipment/")+Name;
        if (!FPackageName::IsValidLongPackageName(Package) || !FPackageName::DoesPackageExist(Package)) return nullptr;
        return LoadObject<T>(nullptr,*(Package+TEXT(".")+Name));
    }
    template<class T> T* Part(AActor* Owner,USceneComponent* Parent)
    {
        auto* C=NewObject<T>(Owner);
        C->SetupAttachment(Parent);
        C->SetReceivesDecals(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        return C;
    }
}

namespace ERAppearance
{
    const TCHAR* SlotName(int32 Slot)
    {
        switch (Slot)
        {
        case 0: return TEXT("Hair");
        case 1: return TEXT("Beard");
        case 2: return TEXT("Brows");
        default: return nullptr;
        }
    }

    FName Variant(int32 Slot,int32 Number)
    {
        const TCHAR* Name=SlotName(Slot);
        if (!Name || Number<1 || Number>8) return NAME_None;
        return FName(*FString::Printf(TEXT("%s_%02d"),Name,Number));
    }

    int32 Next(int32 Choice,int32 Count)
    {
        return Count>1 && Choice>=0 && Choice<Count ? (Choice+1)%Count : 0;
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERAppearanceChoices,"ExtinctionReborn.H1.AppearanceChoices",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERAppearanceChoices::RunTest(const FString&)
{
    TestTrue(TEXT("Hair name"),ERAppearance::Variant(0,1)==FName(TEXT("Hair_01")));
    TestTrue(TEXT("Beard name"),ERAppearance::Variant(1,8)==FName(TEXT("Beard_08")));
    TestTrue(TEXT("Brows name"),ERAppearance::Variant(2,2)==FName(TEXT("Brows_02")));
    TestTrue(TEXT("Invalid slot"),ERAppearance::Variant(3,1).IsNone());
    TestTrue(TEXT("Invalid style"),ERAppearance::Variant(1,9).IsNone());
    TestEqual(TEXT("Empty"),ERAppearance::Next(0,0),0);
    TestEqual(TEXT("Advance"),ERAppearance::Next(0,3),1);
    TestEqual(TEXT("Wrap"),ERAppearance::Next(2,3),0);
    TestEqual(TEXT("Invalid previous"),ERAppearance::Next(-1,3),0);
    return true;
}
#endif

FString UEREquipmentView::AppearanceLabel(int32 Slot) const
{
    const TCHAR* Name=ERAppearance::SlotName(Slot);
    if (!Name || AppearanceOptions[Slot].Num()<2 ||
        !AppearanceOptions[Slot].IsValidIndex(AppearanceChoice[Slot])) return FString();
    const FName Choice=AppearanceOptions[Slot][AppearanceChoice[Slot]];
    return FString::Printf(TEXT("%s: %s"),Name,
        Choice.IsNone()?TEXT("Base"):*Choice.ToString().Right(2));
}

bool UEREquipmentView::CycleAppearance(int32 Slot)
{
    if (!ERAppearance::SlotName(Slot) || AppearanceOptions[Slot].Num()<2) return false;
    AppearanceChoice[Slot]=ERAppearance::Next(AppearanceChoice[Slot],AppearanceOptions[Slot].Num());
    return true;
}

void UEREquipmentView::Sync(UERInventoryComponent* Bag,bool First)
{
    using namespace ERVisuals;
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P || !Bag) return;
    auto* Body=P->GetMesh();
    const FName Id=Bag->GetHotbarItemID(Bag->ActiveHotbarIndex);
    if (!bReady)
    {
#if WITH_EDITOR
        // Strip the PIE instance prefix so normal Play uses the same character as the editor game.
        const bool bMainWorld=UGameplayStatics::GetCurrentLevelName(P,true)==TEXT("ER_MainWorld");
        if (bMainWorld || FParse::Param(FCommandLine::Get(),TEXT("ERFieldPreview")))
        {
            if (auto* Field=ERFieldMotion::Load(Motions))
            {
                Body->SetSkeletalMesh(Field);
                Body->SetRelativeLocation(FVector(0,0,-96));
                Body->SetRelativeRotation(FRotator(0,-90,0));
            }
        }
#endif
        if (!Body->GetSkeletalMeshAsset())
            if (auto* Skin=Asset<USkeletalMesh>(TEXT("SK_Survivor")))
            {
                Body->SetSkeletalMesh(Skin);
                Body->SetRelativeLocation(FVector(0,0,-96));
                Body->SetRelativeRotation(FRotator(0,-90,0));
            }
#if WITH_EDITOR
        if (Motions.Contains("Field_Idle"))
        {
            auto* Hands=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Developers/ER_Field01/FP06/FPReady.FPReady"));
            auto* Ready=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Developers/ER_Field01/FP06/FPReady_Anim.FPReady_Anim"));
            auto* Gather=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Developers/ER_Field01/FP06/FPGather_Anim.FPGather_Anim"));
            if (Hands && Ready && Gather && Hands->GetSkeleton()==Body->GetSkeletalMeshAsset()->GetSkeleton()
                && Ready->GetSkeleton()==Hands->GetSkeleton() && Gather->GetSkeleton()==Hands->GetSkeleton())
            {
                Arms=Part<USkeletalMeshComponent>(P,P->FirstPersonCamera);
                Arms->SetSkeletalMesh(Hands);
                Arms->SetOnlyOwnerSee(true);
                Arms->SetCastShadow(false);
                Arms->SetRelativeRotation(FRotator(0,-90,0));
                Arms->SetRelativeLocation(FVector(-4,0,-147));
                Motions.Add("A_FP_Idle",Ready);
                Motions.Add("FieldGather",Gather);
                for (const FString& SpeedName : {FString("Run"),FString("Walk")})
                    for (const TCHAR* Dir : {TEXT("Left"),TEXT("Right"),TEXT("Back"),TEXT("FrontLeft"),TEXT("FrontRight"),TEXT("BackLeft"),TEXT("BackRight")})
                    {
                        const FString Pose=SpeedName+Dir;
                        const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/Break14/%s_Anim.%s_Anim"),*Pose,*Pose);
                        auto* Seq=LoadObject<UAnimSequence>(nullptr,*Path);
                        if (Seq && Seq->GetSkeleton()==Hands->GetSkeleton()) Motions.Add(FName(*(TEXT("Field_")+Pose)),Seq);
                    }
                for (const TCHAR* Pose : {TEXT("SteelSet"),TEXT("SteelArc"),TEXT("SteelPower"),TEXT("SteelChop"),TEXT("SteelCarry"),TEXT("SteelCut"),TEXT("SteelSide")})
                {
                    const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/Grip13/%s_Anim.%s_Anim"),Pose,Pose);
                    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Path);
                    if (Sequence && Sequence->GetSkeleton()==Hands->GetSkeleton()) Motions.Add(FName(Pose),Sequence);
                }
                for (const TCHAR* Pose : {TEXT("LowIdle"),TEXT("LowWalk"),TEXT("Lower"),TEXT("Rise"),TEXT("Pickup"),TEXT("MineSet"),TEXT("MineChop"),TEXT("MinePower"),TEXT("MineArc"),TEXT("GlassReach"),TEXT("GlassCross")})
                {
                    const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/Pack12/%s_Anim.%s_Anim"),Pose,Pose);
                    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Path);
                    if (Sequence && Sequence->GetSkeleton()==Hands->GetSkeleton())
                        Motions.Add(FName(Pose),Sequence);
                }
                for (const TCHAR* Pose : {TEXT("AxeSide"),TEXT("PickSide"),TEXT("SpadeSide"),TEXT("HammerSide"),TEXT("RodSide"),TEXT("RodPush"),TEXT("LampSide"),TEXT("LampPush")})
                {
                    const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/Strike10/%s_Anim.%s_Anim"),Pose,Pose);
                    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Path);
                    if (Sequence && Sequence->GetSkeleton()==Hands->GetSkeleton()) Motions.Add(FName(Pose),Sequence);
                }
                for (const TCHAR* Pose : {TEXT("AxeCarry"),TEXT("Chop"),TEXT("LongGrip"),TEXT("LongStrike"),TEXT("HammerGrip"),TEXT("Tap"),TEXT("LampGrip"),TEXT("GlassGrip"),TEXT("RodGrip")})
                {
                    const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/Pose09/%s_Anim.%s_Anim"),Pose,Pose);
                    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Path);
                    if (Sequence && Sequence->GetSkeleton()==Hands->GetSkeleton()) Motions.Add(FName(Pose),Sequence);
                }
                for (const FString& Label : {FString(TEXT("FPHold")),FString(TEXT("FPWork")),FString(TEXT("FPBrace")),FString(TEXT("FPDig"))})
                {
                    const FString Path=FString::Printf(TEXT("/Game/Developers/ER_Field01/%s/%s_Anim.%s_Anim"),Label=="FPBrace" || Label=="FPDig" ? TEXT("FP07"):TEXT("FP06"),*Label,*Label);
                    auto* Sequence=LoadObject<UAnimSequence>(nullptr,*Path);
                    if (Sequence && Sequence->GetSkeleton()==Hands->GetSkeleton()) Motions.Add(FName(*Label),Sequence);
                }
            }
        }
#endif
        if (!Arms)
        if (auto* Skin=Asset<USkeletalMesh>(TEXT("SK_Arms")))
        {
            Arms=Part<USkeletalMeshComponent>(P,P->FirstPersonCamera);
            Arms->SetSkeletalMesh(Skin);
            Arms->SetOnlyOwnerSee(true);
        }
    }
    if (!bReady || Id!=Current || First!=bFirst)
    {
        if (Current!=Id || First!=bFirst)
        {
            if (Current!=Id) EquippedAt=P->GetWorld()->GetTimeSeconds();
            ArmBusy=BodyBusy=SideStrike=false;
            ArmMotion=BodyMotion=NAME_None;
        }
        bFirst=First;
        Current=Id;
        if (Arms) Arms->SetVisibility(First);
        if (Body->GetSkeletalMeshAsset()) Body->SetOwnerNoSee(First);
        if (Held) Held->SetVisibility(false);
        auto* Parent=First ? Arms.Get() : Body;
        if (Parent && FERInventoryItem::IsTool(Id))
        {
            const FName Socket(*FString::Printf(TEXT("Grip_%s"),*Id.ToString()));
#if WITH_EDITOR
            if (Motions.Contains("FPHold") && !Parent->DoesSocketExist(Socket) && Parent->DoesSocketExist("hand_r"))
            {
                if (auto* Tool=Asset<UStaticMesh>(TEXT("SM_")+Id.ToString()))
                {
                    if (!Held) Held=Part<UStaticMeshComponent>(P,Parent);
                    Held->AttachToComponent(Parent,FAttachmentTransformRules::SnapToTargetNotIncludingScale,"hand_r");
                    Held->SetWorldScale3D(FVector::OneVector);
                    Held->SetStaticMesh(Tool);
                    Held->SetVisibility(true);
                }
            }
            else
#endif
            if (Parent->DoesSocketExist(Socket))
            {
                if (auto* Tool=Asset<UStaticMesh>(TEXT("SM_")+Id.ToString()))
                {
                    if (!Held) Held=Part<UStaticMeshComponent>(P,Parent);
                    Held->AttachToComponent(Parent,FAttachmentTransformRules::SnapToTargetNotIncludingScale,Socket);
                    Held->SetStaticMesh(Tool);
                    Held->SetVisibility(true);
                }
            }
        }
    }
#if WITH_EDITOR
    if (First && Arms && Motions.Contains("FPHold"))
    {
        const bool Mining=Id=="StonePickaxe" || Id=="MetalPickaxe";
        const float Raise=ArmBusy && Arms->IsPlaying()?FMath::SmoothStep(0.f,.18f,Arms->GetPosition())-
            FMath::SmoothStep(.56f,.86f,Arms->GetPosition()):0.f;
        const double Lower=Mining?49.:Id=="FishingRod"?37.:Id=="Shovel"?44.:Id=="Flashlight"?26.:
            Id=="BuildingHammer"?29.:Id=="MetalAxe"?32.:Id=="StoneAxe"?36.:0.;
        // Start at the carrying side. Heavy handles need a longer arc, lamps lift straight ahead.
        const double Duration=Id=="MetalPickaxe"?.53:Id=="StonePickaxe"?.45:Id=="MetalAxe"?.42:
            Id=="StoneAxe"?.33:Id=="Shovel"?.49:Id=="FishingRod"?.39:Id=="BuildingHammer"?.26:.22;
        const double Draw=FERInventoryItem::IsTool(Id)?(1.-Raise)*
            (1.-FMath::SmoothStep(0.,Duration,P->GetWorld()->GetTimeSeconds()-EquippedAt)):0.;
        const double Carry=Mining?-12.:Id=="Shovel"?-17.:Id=="FishingRod"?16.:
            Id=="Flashlight"?5.:Id=="BuildingHammer"?9.:Id=="Binoculars"?0.:14.;
        const FVector ArmOrigin((Mining?4.:-4.)-7.*Draw,Carry*Draw,
            (Mining?-157.:-147.)-Lower*(1.-Raise)-Draw*(Mining?37.:29.));
        if (!Arms->GetRelativeLocation().Equals(ArmOrigin)) Arms->SetRelativeLocation(ArmOrigin);
        const bool ShowHands=(FERInventoryItem::IsTool(Id) || (ArmBusy && Arms->IsPlaying())) &&
            (Id!="Binoculars" || P->FirstPersonCamera->FieldOfView>65.f);
        if (Arms->IsVisible()!=ShowHands) Arms->SetVisibility(ShowHands);
        if (Held && Held->GetAttachParent()==Arms.Get() && Id=="Binoculars" && Held->IsVisible()!=ShowHands)
            Held->SetVisibility(ShowHands);
    }
#endif
    const auto* Move=P->GetCharacterMovement();
    const FVector Velocity=P->GetVelocity();
    const float Speed=Move->IsSwimming()?Velocity.Size():Velocity.Size2D();
    const FName State=ERMotion::Select(Move->IsSwimming(),Move->IsFalling(),P->bIsCrouched,Velocity.Z,Speed,PreviousGait);
    PreviousGait=State;
    const FName Directional=ERMotion::Direction(State,P->GetActorQuat().UnrotateVector(Velocity));
#if WITH_EDITOR
    if (WasLow!=P->bIsCrouched)
    {
        WasLow=P->bIsCrouched;
        if (auto* Transition=Motions.FindRef(WasLow?"Lower":"Rise").Get())
        {
            Body->PlayAnimation(Transition,false);
            Body->SetPlayRate(1.f);
            BodyMotion=NAME_None;
            BodyBusy=true;
        }
    }
#endif
    auto Update=[&](USkeletalMeshComponent* Mesh,const FString& Prefix,FName& Last,bool& Busy)
    {
        if (!Mesh || !Mesh->GetSkeletalMeshAsset() || Mesh->GetAnimClass()) return;
        if (Busy && Mesh->IsPlaying()) return;
        Busy=false;
#if WITH_EDITOR
        if (Mesh==Body && P->bIsCrouched)
        {
            const FName Low=Speed>5.f?"LowWalk":"LowIdle";
            if (auto* LowClip=Motions.FindRef(Low).Get())
            {
                if (Last!=Low) Mesh->PlayAnimation(LowClip,true);
                Last=Low;
                Mesh->SetPlayRate(Low=="LowWalk"?FMath::Clamp(Speed/90.f,.45f,2.5f):1.f);
                return;
            }
        }
#endif
#if WITH_EDITOR
        if ((Mesh==Arms.Get() || (Mesh==Body && State=="Idle" && !First)) && Motions.Contains("FPHold") && FERInventoryItem::IsTool(Id))
        {
            FName Grip=Id=="Shovel" ? "LongGrip" : Id=="BuildingHammer" ? "HammerGrip" :
                Id=="FishingRod" ? "RodGrip" : Id=="Flashlight" ? "LampGrip" : Id=="Binoculars" ? "GlassGrip" :
                Id=="StonePickaxe" || Id=="MetalPickaxe" ? "MineSet" : "AxeCarry";
            if (Id=="MetalPickaxe" && Motions.Contains("SteelSet")) Grip="SteelSet";
            if (Id=="MetalAxe" && Motions.Contains("SteelCarry")) Grip="SteelCarry";
            if (!Motions.Contains(Grip)) Grip="FPHold";
            if (Last!=Grip)
            {
                Mesh->PlayAnimation(Motions.FindRef(Grip).Get(),true);
                Mesh->SetPlayRate(1.f);
                Last=Grip;
            }
            return;
        }
#endif
        auto Find=[&](FName Name)->UAnimSequence*
        {
#if WITH_EDITOR
            if (Mesh==Body && Motions.Contains("Field_Idle"))
                return Motions.FindRef(FName(*(TEXT("Field_")+Name.ToString()))).Get();
#endif
            const FName Key(*(Prefix+Name.ToString()));
            if (!Motions.Contains(Key))
            {
                auto* Clip=Asset<UAnimSequence>(Key.ToString());
                Motions.Add(Key,Clip && Clip->GetSkeleton()==Mesh->GetSkeletalMeshAsset()->GetSkeleton()?Clip:nullptr);
            }
            return Motions.FindRef(Key).Get();
        };
#if WITH_EDITOR
        const bool Field=Mesh==Body && Motions.Contains("Field_Idle");
        FName Wanted=Field ? ERFieldMotion::Gait(Speed,Last) : Directional;
#else
        FName Wanted=Directional;
#endif
        #if WITH_EDITOR
        const bool FieldRunPose=Field && Wanted=="Run";
        const bool FieldWalk=Field && Wanted=="Walk";
        bool Strafing=false;
        if (Field && Move->IsMovingOnGround() && Wanted!="Idle")
        {
            const FVector Local=P->GetActorQuat().UnrotateVector(Velocity);
            const int32 Sector=(FMath::RoundToInt(FMath::Atan2(Local.Y,Local.X)*4./PI)+8)%8;
            static const TCHAR* Dirs[]={TEXT(""),TEXT("FrontRight"),TEXT("Right"),TEXT("BackRight"),
                TEXT("Back"),TEXT("BackLeft"),TEXT("Left"),TEXT("FrontLeft")};
            const FName Step(*(FString(FieldWalk?TEXT("Walk"):TEXT("Run"))+Dirs[Sector]));
            if (Sector!=0 && Find(Step)) { Wanted=Step; Strafing=true; }
        }
        if (!Strafing && FieldRunPose && Find("Sprint")) Wanted="Sprint";
#endif
        auto* Clip=Find(Wanted);
        if (!Clip && Wanted!=State) { Wanted=State; Clip=Find(State); }
        if (!Clip) { Wanted=TEXT("Idle"); Clip=Find(Wanted); }
        if (!Clip) return;
        if (Last!=Wanted)
        {
            // Only transfer between aligned in-place locomotion cycles, never actions or jumps.
            const auto* PreviousClip=Last.IsNone()?nullptr:Find(Last);
            const float Start=PreviousClip ? ERMotion::TransferStride(Last,Wanted,Mesh->GetPosition(),
                PreviousClip->GetPlayLength(),Clip->GetPlayLength()) : 0.f;
            Mesh->PlayAnimation(Clip,Wanted!="Jump");
            if (Start>0.f) Mesh->SetPosition(Start,false);
            Last=Wanted;
        }
        float Base=Wanted=="Idle"?0.f:State=="Walk"?450.f:State=="Run"?850.f:State=="Swim"||State=="CrouchWalk"?220.f:0.f;
#if WITH_EDITOR
        if (Field) Base=Strafing?(FieldWalk?140.f:450.f):FieldRunPose?590.f:ERFieldMotion::Reference(Wanted);
#endif
        if (Base>0) Mesh->SetPlayRate(FMath::Clamp(Speed/Base,0.5f,1.35f));
        else Mesh->SetPlayRate(1.f);
    };
    Update(Body,TEXT("A_TP_"),BodyMotion,BodyBusy);
    if (First) Update(Arms,TEXT("A_FP_"),ArmMotion,ArmBusy);
#if WITH_EDITOR
    if (Held && Held->IsVisible() && Held->GetAttachSocketName()=="hand_r" && Motions.Contains("FPHold"))
    {
        auto* Hand=First?Arms.Get():Body;
        if (Hand && Hand->GetBoneIndex("middle_01_r")!=INDEX_NONE)
        {
            const FVector Wrist=Hand->GetSocketLocation("hand_r");
            const FVector Knuckle=Hand->GetSocketLocation("middle_01_r");
            const FVector Forward=First?P->FirstPersonCamera->GetForwardVector():P->GetActorForwardVector();
            const FVector Right=First?P->FirstPersonCamera->GetRightVector():P->GetActorRightVector();
            const FVector Up=FVector::CrossProduct(Forward,Right);
            const FVector Center=FMath::Lerp(Wrist,Knuckle,.82)-Right*3.1;
            const bool Horizontal=Id=="Flashlight" || Id=="Binoculars";
            const float Tilt=Id=="FishingRod"?2.9f:Id=="Shovel" || Id=="MetalPickaxe" || Id=="StonePickaxe"?1.68f:Id=="BuildingHammer"?.26f:1.04f;
            const bool Working=First?ArmBusy:BodyBusy;
            const float Phase=Working ? FMath::Clamp(Hand->GetPosition()/.866667f,0.f,1.f):0.f;
            const float Wind=FMath::SmoothStep(0.f,.24f,Phase)-FMath::SmoothStep(.24f,.48f,Phase);
            const float Cut=FMath::SmoothStep(.25f,.51f,Phase)-FMath::SmoothStep(.56f,1.f,Phase);
            const FVector Axis=Working && SideStrike ?
                (Up*.55+Forward*(Tilt+.45*Cut)+Right*(.86*Wind-.85*Cut)).GetSafeNormal() :
                (Up*(1.f-.86f*Cut)+Forward*(Tilt-1.42f*Wind+.46f*Cut)-Right*.10).GetSafeNormal();
            const FQuat Angle=Horizontal?FRotationMatrix::MakeFromYZ(Forward,Up).ToQuat():
                (Id=="MetalAxe"?FRotationMatrix::MakeFromZY(Axis,Forward).ToQuat():FRotationMatrix::MakeFromZX(Axis,Id=="BuildingHammer"?-Forward:Forward).ToQuat());
            if ((First || State=="Idle" || BodyBusy) && (Id=="Shovel" || Id=="FishingRod" || Id=="StonePickaxe" || Id=="MetalPickaxe" || Id=="Binoculars") && Motions.Contains("FPBrace") && Hand->DoesSocketExist("middle_01_l"))
            {
                const FVector Support=FMath::Lerp(Hand->GetSocketLocation("hand_l"),Hand->GetSocketLocation("middle_01_l"),.82)+Right*3.1;
                const FVector Shaft=(Center-Support).GetSafeNormal(UE_SMALL_NUMBER,Right);
                if ((Id=="StonePickaxe" || Id=="MetalPickaxe") && Held->GetStaticMesh() && !P->bIsCrouched)
                {
                    // Fit the handle through both closed hands; preserve a short exposed butt.
                    const FVector Rear=(Hand->GetSocketLocation("middle_01_r")+Hand->GetSocketLocation("middle_03_r")+
                        Hand->GetSocketLocation("ring_01_r")+Hand->GetSocketLocation("ring_03_r"))*.25;
                    const FVector Front=(Hand->GetSocketLocation("middle_01_l")+Hand->GetSocketLocation("middle_03_l")+
                        Hand->GetSocketLocation("ring_01_l")+Hand->GetSocketLocation("ring_03_l"))*.25;
                    const FVector Along=(Front-Rear).GetSafeNormal(UE_SMALL_NUMBER,Forward);
                    const float Butt=Held->GetStaticMesh()->GetBoundingBox().Min.Z+12.f;
                    Held->SetWorldLocationAndRotation(Rear-Along*Butt,FRotationMatrix::MakeFromZX(Along,Up).ToQuat());
                }
                else if (Id=="Binoculars") Held->SetWorldLocationAndRotation((Center+Support)*.5,Angle);
                else if (Id!="Shovel") Held->SetWorldLocationAndRotation(Center-Shaft*(Id=="FishingRod"?14.f:7.f),FRotationMatrix::MakeFromZX(-Shaft,Id=="FishingRod"?-Up:Up).ToQuat());
                else Held->SetWorldLocationAndRotation(Center-Shaft*48.f,FRotationMatrix::MakeFromZY(Shaft,Up).ToQuat());
            }
            else Held->SetWorldLocationAndRotation(Center+(Id=="Flashlight"?-Up*10.f:FVector::ZeroVector),Angle);
        }
    }
#endif
    bReady=true;
    if (!Body->GetSkeletalMeshAsset()) return;
    if (!bAppearanceScanned)
    {
        bAppearanceScanned=true;
        for (int32 Slot=0;Slot<3;++Slot)
        {
            AppearanceOptions[Slot].Add(NAME_None);
            for (int32 Number=1;Number<=8;++Number)
            {
                const FName Name=ERAppearance::Variant(Slot,Number);
                auto* Mesh=Asset<USkeletalMesh>(TEXT("SK_")+Name.ToString());
                if (Mesh && Mesh->GetSkeleton()==Body->GetSkeletalMeshAsset()->GetSkeleton())
                    AppearanceOptions[Slot].Add(Name);
            }
        }
    }
    TArray<FName> Gear;
    Bag->Clothing.GenerateValueArray(Gear);
    for (int32 Slot=0;Slot<3;++Slot)
        if (AppearanceOptions[Slot].IsValidIndex(AppearanceChoice[Slot]))
        {
            const FName Name=AppearanceOptions[Slot][AppearanceChoice[Slot]];
            if (!Name.IsNone()) Gear.AddUnique(Name);
        }
    if (Bag->HasBackpack()) Gear.Add(Bag->bLargePack?TEXT("ExpeditionPack"):TEXT("WovenPack"));
    if (Bag->HasBoots()) Gear.Add(TEXT("TrailBoots"));
    if (Gear!=Previous)
    {
        Previous=Gear;
        for (auto& PartMesh : Outfit) PartMesh->DestroyComponent();
        Outfit.Reset();
        for (FName Name:Gear)
        {
            auto* Skin=Asset<USkeletalMesh>(TEXT("SK_")+Name.ToString());
            if (!Skin || Body->GetSkeletalMeshAsset()->GetSkeleton()!=Skin->GetSkeleton()) continue;
            auto* C=Part<USkeletalMeshComponent>(P,Body);
            C->SetSkeletalMesh(Skin);
            C->SetLeaderPoseComponent(Body);
            Outfit.Add(C);
        }
    }
    for (auto& C:Outfit) if (C->bOwnerNoSee!=First) C->SetOwnerNoSee(First);
}

void UEREquipmentView::PlayPickup(bool First)
{
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P) return;
    auto* Mesh=First?Arms.Get():P->GetMesh();
    auto* Clip=Motions.FindRef(First?"FieldGather":"Pickup").Get();
    if (!Mesh || !Clip || !Mesh->GetSkeletalMeshAsset() ||
        Mesh->GetSkeletalMeshAsset()->GetSkeleton()!=Clip->GetSkeleton()) return;
    Mesh->PlayAnimation(Clip,false);
    Mesh->SetPlayRate(1.f);
    (First?ArmBusy:BodyBusy)=true;
    (First?ArmMotion:BodyMotion)=NAME_None;
}

void UEREquipmentView::PlayGather(bool First,bool Side)
{
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P) return;
    auto* Parent=First ? Arms.Get():P->GetMesh();
    if (!Parent || !Parent->GetSkeletalMeshAsset()) return;
    const FString Suffix=FERInventoryItem::IsTool(Current)?Current.ToString():TEXT("Hands");
    auto* Clip=ERVisuals::Asset<UAnimSequence>((First?TEXT("A_FP_"):TEXT("A_TP_"))+Suffix);
#if WITH_EDITOR
    if (Side)
    {
        const FName Variant=Current=="BuildingHammer"?"HammerSide":Current=="Shovel"?"SpadeSide":
            Current=="FishingRod"?"RodSide":Current=="Flashlight"?"LampSide":Current=="Binoculars"?"GlassCross":
            Current=="MetalPickaxe" || Current=="StonePickaxe"?"MineArc":"AxeSide";
        Clip=Motions.FindRef(Variant).Get();
    }
    else if (!Clip && (Current=="FishingRod" || Current=="Flashlight" || Current=="Binoculars"))
        Clip=Motions.FindRef(Current=="FishingRod"?"RodPush":Current=="Flashlight"?"LampPush":"GlassReach").Get();
    if (!Clip && (Current=="StoneAxe" || Current=="MetalAxe")) Clip=Motions.FindRef("Chop").Get();
    if (!Clip && (Current=="StonePickaxe" || Current=="MetalPickaxe")) Clip=Motions.FindRef(First?"MineChop":"MinePower").Get();
    if (!Clip && Current=="BuildingHammer") Clip=Motions.FindRef("Tap").Get();
    if (!Clip && Current=="Shovel") Clip=Motions.FindRef("FPDig").Get();
    if (!Clip && First && FERInventoryItem::IsTool(Current) && Current!="Flashlight" && Current!="Binoculars" && Current!="FishingRod")
        Clip=Motions.FindRef(Current=="Shovel" && Motions.Contains("FPDig") ? FName("FPDig"):FName("FPWork")).Get();
    if (!Clip && !First && (Current=="StoneAxe" || Current=="MetalAxe")) Clip=Motions.FindRef("FPWork").Get();
    if (Current=="MetalPickaxe" || Current=="MetalAxe")
    {
        const FName Steel=Current=="MetalAxe"?(Side?"SteelSide":"SteelCut"):(Side?"SteelArc":First?"SteelChop":"SteelPower");
        if (auto* Special=Motions.FindRef(Steel).Get()) Clip=Special;
    }
    if (!Clip && First && Suffix==TEXT("Hands")) Clip=Motions.FindRef("FieldGather").Get();
#endif
    if (Clip && Clip->GetSkeleton()==Parent->GetSkeletalMeshAsset()->GetSkeleton())
    {
        if (Parent->GetAnimClass()) return;
        SideStrike=Side;
        Parent->PlayAnimation(Clip,false);
        Parent->SetPlayRate(1.f);
        (First?ArmBusy:BodyBusy)=true;
        (First?ArmMotion:BodyMotion)=NAME_None;
    }
}

namespace ERInspection
{
    UPointLightComponent* MakeLight(AActor* Owner,bool Character)
    {
        auto* Light=NewObject<UPointLightComponent>(Owner);
        Light->SetupAttachment(Owner->GetRootComponent());
        Light->SetMobility(EComponentMobility::Movable);
        // Channels one and two are reserved for these inspection components.
        Light->SetLightingChannels(false,Character,!Character);
        Light->SetCastShadows(false);
        Light->SetIndirectLightingIntensity(0.f);
        Light->SetVisibility(false);
        Light->RegisterComponent();
        return Light;
    }

    USkeletalMeshComponent* CopyPose(AActor* Owner,USkeletalMeshComponent* Source,USkeletalMeshComponent* Leader)
    {
        auto* Copy=ERVisuals::Part<USkeletalMeshComponent>(Owner,Source);
        Copy->SetSkeletalMesh(Source->GetSkeletalMeshAsset());
        for (int32 I=0;I<Source->GetNumMaterials();++I)
            Copy->SetMaterial(I,Source->GetMaterial(I));
        Copy->SetLeaderPoseComponent(Leader);
        Copy->SetOwnerNoSee(false);
        Copy->SetOnlyOwnerSee(false);
        Copy->SetVisibleInSceneCaptureOnly(true);
        Copy->SetCastShadow(false);
        Copy->SetLightingChannels(true,true,false);
        Copy->PrestreamTextures(8.f,true);
        return Copy;
    }

    double FitDistance(const FVector& Extent,const FVector& View,const FVector& Right,const FVector& Up,double HalfWidth)
    {
        // A camera must contain each of the eight corners, including the depth of the closest corner.
        double Distance=15.;
        for (int32 X : {-1,1}) for (int32 Y : {-1,1}) for (int32 Z : {-1,1})
        {
            const FVector Corner=Extent*FVector(X,Y,Z);
            const double Width=FMath::Max(FMath::Abs(Corner|Right),FMath::Abs(Corner|Up));
            Distance=FMath::Max(Distance,(Corner|View)+FMath::Max(12.,Width/HalfWidth));
        }
        return Distance;
    }
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FERInspectionFit,"ExtinctionReborn.H1.InspectionFit",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FERInspectionFit::RunTest(const FString&)
{
    const FVector Extent(16,60,100);
    const double HalfWidth=.28;
    for (const float Yaw : {0.f,45.f,90.f,180.f,270.f})
    {
        const FVector View=FRotator(10,Yaw,0).Vector();
        const FRotationMatrix Axes((-View).Rotation());
        const FVector Right=Axes.GetUnitAxis(EAxis::Y),Up=Axes.GetUnitAxis(EAxis::Z);
        const double Distance=ERInspection::FitDistance(Extent,View,Right,Up,HalfWidth);
        for (int32 X : {-1,1}) for (int32 Y : {-1,1}) for (int32 Z : {-1,1})
        {
            const FVector Corner=Extent*FVector(X,Y,Z);
            const double Depth=Distance-(Corner|View);
            TestTrue(TEXT("Corner in front of camera"),Depth>=11.99);
            TestTrue(TEXT("Corner fits horizontally"),FMath::Abs(Corner|Right)<=Depth*HalfWidth+.01);
            TestTrue(TEXT("Corner fits vertically"),FMath::Abs(Corner|Up)<=Depth*HalfWidth+.01);
        }
    }
    return true;
}
#endif

void UEREquipmentView::HideItemInspection()
{
    if (Display) Display->SetVisibility(false);
    if (Fill) Fill->SetVisibility(false);
    if (Rim) Rim->SetVisibility(false);
}

void UEREquipmentView::HideInspection()
{
    HideItemInspection();
    if (PersonDisplay) PersonDisplay->SetVisibility(false);
    for (auto& C:PersonOutfit) if (C) C->SetVisibility(false);
    if (PersonFill) PersonFill->SetVisibility(false);
}

UTextureRenderTarget2D* UEREquipmentView::Inspect(FName Id,bool Character,float Step)
{
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P || !P->IsLocallyControlled()) return nullptr;
    auto* Body=P->GetMesh();
    UPrimitiveComponent* Focus=nullptr;
    if (Character)
    {
        // Never invent a character mesh: only display the loaded, compatible survivor.
        if (!Body || !Body->GetSkeletalMeshAsset())
        {
            if (PersonDisplay) PersonDisplay->SetVisibility(false);
            for (auto& C:PersonOutfit) if (C) C->SetVisibility(false);
            if (PersonFill) PersonFill->SetVisibility(false);
            return nullptr;
        }
        const bool NewBody=!PersonDisplay || PersonDisplay->GetSkeletalMeshAsset()!=Body->GetSkeletalMeshAsset();
        if (NewBody)
        {
            if (PersonDisplay) PersonDisplay->DestroyComponent();
            PersonDisplay=ERInspection::CopyPose(P,Body,Body);
            if (!PersonFill) PersonFill=ERInspection::MakeLight(P,true);
        }
        bool Rebuild=NewBody || PersonOutfit.Num()!=Outfit.Num();
        if (!Rebuild)
            for (int32 I=0;I<Outfit.Num();++I)
                if (!PersonOutfit[I] || !Outfit[I] || PersonOutfit[I]->GetAttachParent()!=Outfit[I].Get() ||
                    PersonOutfit[I]->GetSkeletalMeshAsset()!=Outfit[I]->GetSkeletalMeshAsset()) { Rebuild=true; break; }
        if (Rebuild)
        {
            for (auto& C:PersonOutfit) if (C) C->DestroyComponent();
            PersonOutfit.Reset();
            for (auto& C:Outfit) if (C && C->GetSkeletalMeshAsset())
                PersonOutfit.Add(ERInspection::CopyPose(P,C.Get(),Body));
        }
        PersonDisplay->SetVisibility(true);
        for (auto& C:PersonOutfit) C->SetVisibility(true);
        Focus=PersonDisplay.Get();
    }
    else
    {
        if (Id.IsNone()) {HideItemInspection();return nullptr;}
        if (Id!=DisplayId || !Display)
        {
            auto* Model=ERVisuals::Asset<UStaticMesh>(TEXT("SM_")+Id.ToString());
            if (!Model) {HideItemInspection();return nullptr;}
            if (!Display)
            {
                Display=ERVisuals::Part<UStaticMeshComponent>(P,P->GetRootComponent());
                Display->SetVisibleInSceneCaptureOnly(true);
                Display->SetCastShadow(false);
                Display->SetLightingChannels(true,false,true);
                Fill=ERInspection::MakeLight(P,false);
                Rim=ERInspection::MakeLight(P,false);
            }
            Display->SetStaticMesh(Model);
            Display->PrestreamTextures(8.f,true);
            Display->SetRelativeLocation(FVector(0,0,500));
            DisplayId=Id;
            ItemAngle=Id==TEXT("BuildingHammer") || Id==TEXT("Shovel") ? 90.f :
                Id==TEXT("MetalAxe") ? 15.f : 48.f;
        }
        Display->SetVisibility(true);
        Focus=Display.Get();
    }
    auto& Capture=Character?PersonCamera:Camera;
    if (!Capture)
    {
        Capture=NewObject<USceneCaptureComponent2D>(P);
        Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Capture->PostProcessSettings.bOverride_AutoExposureBias=true;
        Capture->PostProcessSettings.AutoExposureBias=1.5f;
        Capture->ShowFlags.SetAtmosphere(false);
        Capture->ShowFlags.SetFog(false);
        Capture->bCaptureEveryFrame=false;
        Capture->bCaptureOnMovement=false;
        Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Capture->FOVAngle=36.f;
        Capture->RegisterComponent();
    }
    auto& Target=Character?PersonTarget:ItemTarget;
    if (!Target)
    {
        Target=NewObject<UTextureRenderTarget2D>(this);
        Target->InitAutoFormat(768,768);
    }
    auto& Angle=Character?PersonAngle:ItemAngle;
    Angle=FMath::UnwindDegrees(Angle+Step);
    Capture->TextureTarget=Target;
    Capture->ClearShowOnlyComponents();
    Capture->ShowOnlyComponent(Focus);
    auto Bounds=Focus->Bounds;
    if (Character)
        for (auto& C:PersonOutfit)
        {
            Capture->ShowOnlyComponent(C);
            Bounds=Bounds+C->Bounds;
        }
    const FVector View=FRotator(!Character && Id==TEXT("Binoculars")?42.f:10.f,Angle+P->GetActorRotation().Yaw,0).Vector();
    const FRotationMatrix Axes((-View).Rotation());
    const FVector Right=Axes.GetUnitAxis(EAxis::Y),Up=Axes.GetUnitAxis(EAxis::Z);
    const double HalfWidth=FMath::Tan(FMath::DegreesToRadians(Capture->FOVAngle*.5))*0.89;
    const double Distance=ERInspection::FitDistance(Bounds.BoxExtent,View,Right,Up,HalfWidth);
    const FVector Offset=View*Distance;
    Capture->SetWorldLocationAndRotation(Bounds.Origin+Offset,(-Offset).Rotation());

    const float Radius=FMath::Max(5.f,float(Bounds.SphereRadius));
    auto Light=[&](UPointLightComponent* L,const FVector& Position,float Power)
    {
        if (!L) return;
        L->SetWorldLocation(Position);
        L->SetAttenuationRadius(Radius*6.f);
        L->SetIntensity(Power*Radius*Radius);
        L->SetVisibility(true);
    };
    if (Character)
        Light(PersonFill.Get(),Bounds.Origin+Offset*.58-Right*Radius+Up*Radius*.55,3.5f);
    else
    {
        const float Power=(Id==TEXT("Binoculars") || Id==TEXT("TrailBoots")) ? 6.f : 2.5f;
        Light(Fill.Get(),Bounds.Origin+Offset*.58-Right*Radius+Up*Radius*.55,Power);
        Light(Rim.Get(),Bounds.Origin-View*Radius*.9+Right*Radius*.8+Up*Radius*.65,2.0f);
    }
    Capture->CaptureScene();
    if (!Character && Step==0.f && GetWorld())
    {
        for (const float Delay : { .12f, .65f, 2.f })
        {
            FTimerHandle Handle;
            GetWorld()->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Id]()
            {
                if (Camera && Display && Display->IsVisible() && DisplayId==Id && Camera->TextureTarget==ItemTarget)
                    Camera->CaptureScene();
            }),Delay,false);
        }
    }
    return Target;
}















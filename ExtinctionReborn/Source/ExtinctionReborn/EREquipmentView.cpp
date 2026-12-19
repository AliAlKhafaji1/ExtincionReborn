#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Misc/AutomationTest.h"
#include "EREquipmentView.h"

namespace ERMotion
{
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
#include "EREquipmentView.h"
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
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        return C;
    }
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
        if (!Body->GetSkeletalMeshAsset())
            if (auto* Skin=Asset<USkeletalMesh>(TEXT("SK_Survivor")))
            {
                Body->SetSkeletalMesh(Skin);
                Body->SetRelativeLocation(FVector(0,0,-96));
                Body->SetRelativeRotation(FRotator(0,-90,0));
            }
        if (auto* Skin=Asset<USkeletalMesh>(TEXT("SK_Arms")))
        {
            Arms=Part<USkeletalMeshComponent>(P,P->FirstPersonCamera);
            Arms->SetSkeletalMesh(Skin);
            Arms->SetOnlyOwnerSee(true);
        }
    }
    if (!bReady || Id!=Current || First!=bFirst)
    {
        bFirst=First;
        Current=Id;
        if (Arms) Arms->SetVisibility(First);
        if (Body->GetSkeletalMeshAsset()) Body->SetOwnerNoSee(First);
        if (Held) Held->SetVisibility(false);
        auto* Parent=First ? Arms.Get() : Body;
        if (Parent && FERInventoryItem::IsTool(Id))
        {
            const FName Socket(*FString::Printf(TEXT("Grip_%s"),*Id.ToString()));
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
    const auto* Move=P->GetCharacterMovement();
    const FVector Velocity=P->GetVelocity();
    const float Speed=Move->IsSwimming()?Velocity.Size():Velocity.Size2D();
    const FName State=ERMotion::Select(Move->IsSwimming(),Move->IsFalling(),P->bIsCrouched,Velocity.Z,Speed,PreviousGait);
    PreviousGait=State;
    const FName Directional=ERMotion::Direction(State,P->GetActorQuat().UnrotateVector(Velocity));
    auto Update=[&](USkeletalMeshComponent* Mesh,const FString& Prefix,FName& Last,bool& Busy)
    {
        if (!Mesh || !Mesh->GetSkeletalMeshAsset() || Mesh->GetAnimClass()) return;
        if (Busy && Mesh->IsPlaying()) return;
        Busy=false;
        auto Find=[&](FName Name)->UAnimSequence*
        {
            const FName Key(*(Prefix+Name.ToString()));
            if (!Motions.Contains(Key))
            {
                auto* Clip=Asset<UAnimSequence>(Key.ToString());
                Motions.Add(Key,Clip && Clip->GetSkeleton()==Mesh->GetSkeletalMeshAsset()->GetSkeleton()?Clip:nullptr);
            }
            return Motions.FindRef(Key).Get();
        };
        FName Wanted=Directional;
        auto* Clip=Find(Wanted);
        if (!Clip && Wanted!=State) { Wanted=State; Clip=Find(State); }
        if (!Clip) { Wanted=TEXT("Idle"); Clip=Find(Wanted); }
        if (!Clip) return;
        if (Last!=Wanted)
        {
            Mesh->PlayAnimation(Clip,Wanted!="Jump");
            Last=Wanted;
        }
        const float Base=Wanted=="Idle"?0.f:State=="Walk"?450.f:State=="Run"?850.f:State=="Swim"||State=="CrouchWalk"?220.f:0.f;
        if (Base>0) Mesh->SetPlayRate(FMath::Clamp(Speed/Base,0.5f,1.35f));
        else Mesh->SetPlayRate(1.f);
    };
    Update(Body,TEXT("A_TP_"),BodyMotion,BodyBusy);
    if (First) Update(Arms,TEXT("A_FP_"),ArmMotion,ArmBusy);
    bReady=true;
    if (!Body->GetSkeletalMeshAsset()) return;
    TArray<FName> Gear;
    Bag->Clothing.GenerateValueArray(Gear);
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

void UEREquipmentView::PlayGather(bool First)
{
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P) return;
    auto* Parent=First ? Arms.Get():P->GetMesh();
    if (!Parent || !Parent->GetSkeletalMeshAsset()) return;
    const FString Suffix=FERInventoryItem::IsTool(Current)?Current.ToString():TEXT("Hands");
    auto* Clip=ERVisuals::Asset<UAnimSequence>((First?TEXT("A_FP_"):TEXT("A_TP_"))+Suffix);
    if (Clip && Clip->GetSkeleton()==Parent->GetSkeletalMeshAsset()->GetSkeleton())
    {
        if (Parent->GetAnimClass()) return;
        Parent->PlayAnimation(Clip,false);
        Parent->SetPlayRate(1.f);
        (First?ArmBusy:BodyBusy)=true;
        (First?ArmMotion:BodyMotion)=NAME_None;
    }
}

void UEREquipmentView::HideInspection()
{
    if (Display) Display->SetVisibility(false);
    if (Fill) Fill->SetVisibility(false);
}

UTextureRenderTarget2D* UEREquipmentView::Inspect(FName Id,bool Character,float Step)
{
    auto* P=Cast<AERCharacter>(GetOwner());
    if (!P || !P->IsLocallyControlled()) return nullptr;
    auto* Body=P->GetMesh();
    if (Character && !Body->GetSkeletalMeshAsset()) return nullptr;
    if (!Character)
    {
        if (Id.IsNone()) return nullptr;
        if (Id!=DisplayId || !Display)
        {
            auto* Model=ERVisuals::Asset<UStaticMesh>(TEXT("SM_")+Id.ToString());
            if (!Model) {HideInspection();return nullptr;}
            if (!Display)
            {
                Display=ERVisuals::Part<UStaticMeshComponent>(P,P->GetRootComponent());
                Display->SetVisibleInSceneCaptureOnly(true);
                Display->SetCastShadow(false);
                // Keep the inspection light off normal world geometry.
                Display->SetLightingChannels(true,false,true);
                Fill=NewObject<UPointLightComponent>(P);
                Fill->SetupAttachment(P->GetRootComponent());
                Fill->SetMobility(EComponentMobility::Movable);
                Fill->SetLightingChannels(false,false,true);
                Fill->SetCastShadows(false);
                Fill->SetIndirectLightingIntensity(0.f);
                Fill->SetVisibility(false);
                Fill->RegisterComponent();
            }
            Display->SetStaticMesh(Model);

            Display->PrestreamTextures(8.f,true);
            Display->SetRelativeLocation(FVector(0,0,500));
            DisplayId=Id;
            ItemAngle=Id==TEXT("BuildingHammer") || Id==TEXT("Shovel") ? 90.f :
                Id==TEXT("MetalAxe") ? 15.f : 48.f;
        }
        Display->SetVisibility(true);
    }
    if (!Camera)
    {
        Camera=NewObject<USceneCaptureComponent2D>(P);
        Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        Camera->PostProcessSettings.bOverride_AutoExposureBias=true;
        Camera->PostProcessSettings.AutoExposureBias=1.5f;
        Camera->ShowFlags.SetAtmosphere(false);
        Camera->ShowFlags.SetFog(false);
        Camera->bCaptureEveryFrame=false;
        Camera->bCaptureOnMovement=false;
        Camera->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
        Camera->FOVAngle=36.f;
        Camera->RegisterComponent();
    }
    auto& Target=Character?PersonTarget:ItemTarget;
    if (!Target)
    {
        Target=NewObject<UTextureRenderTarget2D>(this);
        Target->InitAutoFormat(512,512);
    }
    auto& Angle=Character?PersonAngle:ItemAngle;
    Angle+=Step;
    Camera->TextureTarget=Target;
    Camera->ClearShowOnlyComponents();
    UPrimitiveComponent* Focus=Character?static_cast<UPrimitiveComponent*>(Body):Display.Get();
    Camera->ShowOnlyComponent(Focus);
    if (Character) for (auto& C:Outfit) Camera->ShowOnlyComponent(C);
    const auto Bounds=Focus->Bounds;
    const FVector View=FRotator(!Character && Id==TEXT("Binoculars")?42.f:10.f,Angle+P->GetActorRotation().Yaw,0).Vector();
    double Distance=FMath::Max(15.,Bounds.SphereRadius*3.6);
    if (!Character)
    {
        // Fit all eight corners in the square capture, including depth towards the camera.
        const FRotationMatrix Axes((-View).Rotation());
        const FVector Right=Axes.GetUnitAxis(EAxis::Y), Up=Axes.GetUnitAxis(EAxis::Z);
        const double HalfWidth=FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle*.5))*0.89;
        Distance=15.;
        const FBox Local=Display->GetStaticMesh()->GetBoundingBox();
        for (int32 X : {-1,1}) for (int32 Y : {-1,1}) for (int32 Z : {-1,1})
        {
            const FVector Corner=Display->GetComponentTransform().TransformVector(Local.GetExtent()*FVector(X,Y,Z));
            const double Width=FMath::Max(FMath::Abs(Corner|Right),FMath::Abs(Corner|Up));
            Distance=FMath::Max(Distance,(Corner|View)+FMath::Max(12.,Width/HalfWidth));
        }
    }
    const FVector Offset=View*Distance;
    Camera->SetWorldLocationAndRotation(Bounds.Origin+Offset,(-Offset).Rotation());
    if (!Character && Fill)
    {
        const float Radius=FMath::Max(5.f,float(Bounds.SphereRadius));
        const FVector Side=Camera->GetRightVector();
        Fill->SetWorldLocation(Bounds.Origin+Offset*.58-Side*Radius+FVector::UpVector*Radius*.55);
        Fill->SetAttenuationRadius(Radius*6.f);
        const float Power=(Id==TEXT("Binoculars") || Id==TEXT("TrailBoots")) ? 6.f : 2.5f;
        Fill->SetIntensity(Power*Radius*Radius);
        Fill->SetVisibility(true);
    }
    Camera->CaptureScene();
    if (!Character && Step==0.f && GetWorld())
    {
        // Scene proxies and streamed textures can finish after the first capture.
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
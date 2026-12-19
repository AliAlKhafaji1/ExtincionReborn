#include "EREquipmentView.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Misc/AutomationTest.h"

namespace ERMotion
{
    bool IsStride(FName Clip)
    {
        static const TSet<FName> Cycles={"Walk","WalkLeft","WalkRight","WalkBack",
            "Run","RunLeft","RunRight","RunBack","CrouchWalk","CrouchWalkLeft","CrouchWalkRight","CrouchWalkBack"};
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
            // Only transfer between aligned in-place locomotion cycles, never actions or jumps.
            const auto* PreviousClip=Last.IsNone()?nullptr:Find(Last);
            const float Start=PreviousClip ? ERMotion::TransferStride(Last,Wanted,Mesh->GetPosition(),
                PreviousClip->GetPlayLength(),Clip->GetPlayLength()) : 0.f;
            Mesh->PlayAnimation(Clip,Wanted!="Jump");
            if (Start>0.f) Mesh->SetPosition(Start,false);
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

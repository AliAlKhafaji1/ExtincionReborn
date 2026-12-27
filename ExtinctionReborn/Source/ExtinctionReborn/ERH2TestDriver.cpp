#include "ERH2TestDriver.h"
#include "ERH2BuildRuntime.h"
#include "ERBuildingWorldQueries.h"
#include "DrawDebugHelpers.h"
#include "CollisionQueryParams.h"
#include "ERInventoryComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

#include <vector>

AERH2TestDriver::AERH2TestDriver()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 0.1f;
    SetActorEnableCollision(false);
}

void AERH2TestDriver::BeginPlay()
{
    Super::BeginPlay();

    if (!bEnableTestInput ||
        !IsValid(Runtime) ||
        GetNetMode() != NM_Standalone ||
        !UGameplayStatics::GetCurrentLevelName(this, true)
        .StartsWith(TEXT("ER_H2Test_")))
    {
        return;
    }

    auto* PC = UGameplayStatics::GetPlayerController(this, 0);

    if (!IsValid(PC))
    {
        return;
    }

    Controller = PC;
    EnableInput(PC);

    if (!InputComponent)
    {
        return;
    }

    InputComponent->BindKey(EKeys::NumPadOne, IE_Pressed, this, &AERH2TestDriver::SelectFoundation);
    InputComponent->BindKey(EKeys::NumPadTwo, IE_Pressed, this, &AERH2TestDriver::SelectWall);
    InputComponent->BindKey(EKeys::NumPadThree, IE_Pressed, this, &AERH2TestDriver::SelectDoor);
    InputComponent->BindKey(EKeys::NumPadFour, IE_Pressed, this, &AERH2TestDriver::SelectWindow);
    InputComponent->BindKey(EKeys::NumPadFive, IE_Pressed, this, &AERH2TestDriver::SelectRoof);
    InputComponent->BindKey(EKeys::NumPadSix, IE_Pressed, this, &AERH2TestDriver::Place);
    InputComponent->BindKey(EKeys::NumPadSeven, IE_Pressed, this, &AERH2TestDriver::Remove);
    InputComponent->BindKey(EKeys::NumPadEight, IE_Pressed, this, &AERH2TestDriver::Save);
    InputComponent->BindKey(EKeys::NumPadNine, IE_Pressed, this, &AERH2TestDriver::Load);
    InputComponent->BindKey(EKeys::NumPadZero, IE_Pressed, this, &AERH2TestDriver::ToggleDoor);
    InputComponent->BindKey(EKeys::Decimal, IE_Pressed, this, &AERH2TestDriver::ShowSettlement);
    InputComponent->BindKey(EKeys::Add, IE_Pressed, this, &AERH2TestDriver::Upgrade);
    InputComponent->BindKey(EKeys::Subtract, IE_Pressed, this, &AERH2TestDriver::SelectFence);
    InputComponent->BindKey(EKeys::Multiply, IE_Pressed, this, &AERH2TestDriver::SelectGate);
    InputComponent->BindKey(EKeys::F2, IE_Pressed, this, &AERH2TestDriver::SelectChest);
    InputComponent->BindKey(EKeys::F3, IE_Pressed, this, &AERH2TestDriver::SelectTable);
    InputComponent->BindKey(EKeys::F4, IE_Pressed, this, &AERH2TestDriver::SelectBed);
    InputComponent->BindKey(EKeys::F5, IE_Pressed, this, &AERH2TestDriver::CycleStoredResource);
    InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &AERH2TestDriver::Deposit);
    InputComponent->BindKey(EKeys::F7, IE_Pressed, this, &AERH2TestDriver::Withdraw);
    InputComponent->BindKey(EKeys::Divide, IE_Pressed, this, &AERH2TestDriver::CycleUtility);
    InputComponent->BindKey(EKeys::F8, IE_Pressed, this, &AERH2TestDriver::ToggleSunlight);
    InputComponent->BindKey(EKeys::F9, IE_Pressed, this, &AERH2TestDriver::CycleStair);
    InputComponent->BindKey(EKeys::F10, IE_Pressed, this, &AERH2TestDriver::CycleBridge);
    InputComponent->BindKey(EKeys::F11, IE_Pressed, this, &AERH2TestDriver::RainPulse);
    InputComponent->BindKey(EKeys::F12, IE_Pressed, this, &AERH2TestDriver::HarvestPlanter);
    InputComponent->BindKey(EKeys::PageUp, IE_Pressed, this, &AERH2TestDriver::SelectUpperLevel);
    InputComponent->BindKey(EKeys::PageDown, IE_Pressed, this, &AERH2TestDriver::SelectGroundLevel);
    InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &AERH2TestDriver::ToggleHud);
    InputComponent->BindKey(EKeys::Home, IE_Pressed, this, &AERH2TestDriver::ChargeGenerator);
    InputComponent->BindKey(EKeys::End, IE_Pressed, this, &AERH2TestDriver::PowerPulse);
    InputComponent->BindKey(EKeys::U, IE_Pressed, this, &AERH2TestDriver::CycleUtilityChannel);
    InputComponent->BindKey(EKeys::Insert, IE_Pressed, this, &AERH2TestDriver::AddUtilityLink);
    InputComponent->BindKey(EKeys::Delete, IE_Pressed, this, &AERH2TestDriver::RemoveUtilityLink);
    InputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &AERH2TestDriver::ClaimSettlement);
    InputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &AERH2TestDriver::ReleaseSettlement);
    InputComponent->BindKey(EKeys::Backslash, IE_Pressed, this, &AERH2TestDriver::SwitchTestOwner);

    if (bShowTestHud)
    {
        CreateHud();
    }

    SetActorTickEnabled(true);

    Message(TEXT("H2 TEST: numpad 1-5 select; 6 place; 7 remove; 8/9 save/load; 0 door; decimal settlement; + upgrade; - fence; * gate; F2-F4 furniture; F5-F7 storage; / utilities; F8 sunlight; F9 stairs; F10 bridge/dock; F11 rain; F12 test harvest; Home charge; End power pulse"));
}

void AERH2TestDriver::EndPlay(const EEndPlayReason::Type Reason)
{
    RemoveHud();

    if (Controller.IsValid())
    {
        DisableInput(Controller.Get());
    }

    Super::EndPlay(Reason);
}

void AERH2TestDriver::Message(const FString& Text) const
{
    LastMessage = Text;

    if (GEngine && !HudRoot.IsValid())
    {
        GEngine->AddOnScreenDebugMessage(
            -1, 4.0f, FColor::Cyan, Text);
    }
}

void AERH2TestDriver::SelectFoundation()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::Foundation;
    Message(TEXT("Foundation: 8 Wood"));
}

void AERH2TestDriver::SelectWall()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::Wall;
    Message(TEXT("Wall: 5 Wood"));
}

void AERH2TestDriver::SelectDoor()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::DoorFrame;
    Message(TEXT("Door frame: 6 Wood"));
}

void AERH2TestDriver::SelectWindow()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::WindowFrame;
    Message(TEXT("Window frame: 6 Wood"));
}

void AERH2TestDriver::SelectRoof()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::Roof;
    Message(TEXT("Roof: 6 Wood"));
}

void AERH2TestDriver::Place()
{
    Apply(false);
}

void AERH2TestDriver::Remove()
{
    Apply(true);
}

void AERH2TestDriver::Save()
{
    if (IsValid(Runtime))
    {
        Message(Runtime->SaveIsolatedTest()
            ? TEXT("H2 isolated layout saved")
            : TEXT("H2 save rejected"));
    }
}

void AERH2TestDriver::Load()
{
    if (IsValid(Runtime))
    {
        Message(Runtime->LoadIsolatedTest()
            ? TEXT("H2 isolated layout restored")
            : TEXT("H2 load rejected"));
    }
}

bool AERH2TestDriver::MakeRequest(
    bool bRemove,
    ERBuildingLayout::FBuildRequest& Out,
    UERInventoryComponent*& Inventory) const
{
    using namespace ERBuildingLayout;

    if (bFurnishing ||
        !IsValid(Runtime) ||
        !Controller.IsValid())
    {
        return false;
    }

    APawn* Pawn = Controller->GetPawn();

    if (!IsValid(Pawn))
    {
        return false;
    }

    Inventory = Pawn->FindComponentByClass<UERInventoryComponent>();

    if (!IsValid(Inventory) || Inventory->IsInventoryOpen())
    {
        return false;
    }

    FVector Camera;
    FRotator Rotation;

    Controller->GetPlayerViewPoint(Camera, Rotation);

    const auto Grid = bUpperLevel
        ? Runtime->GetUpperGrid()
        : Runtime->GetFixedGrid();

    const FVector LocalCamera =
        Grid.InverseTransformPosition(Camera);

    const FVector LocalDirection =
        Grid.InverseTransformVectorNoScale(Rotation.Vector());

    const FVector Source =
        Grid.InverseTransformPosition(Pawn->GetActorLocation());

    FPoint3 Target;

    if (!TryAimAtBuildPlane(
        Selected,
        { LocalCamera.X, LocalCamera.Y, LocalCamera.Z },
        { LocalDirection.X, LocalDirection.Y, LocalDirection.Z },
        Target))
    {
        return false;
    }

    Out = {
        Selected,
        bRemove ? EBuildAction::Remove : EBuildAction::Place,
        { Source.X, Source.Y, Source.Z },
        Target
    };

    FResolvedPlacement Resolved;

    if (ResolvePlacement(Out, Resolved) != EBuildStatus::Success)
    {
        return false;
    }

    const FVector End = Grid.TransformPosition(
        FVector(
            Resolved.Anchor.X,
            Resolved.Anchor.Y,
            Resolved.Anchor.Z));

    FCollisionQueryParams Params(
        SCENE_QUERY_STAT(ERH2Aim), false);

    Params.AddIgnoredActor(Pawn);

    FHitResult Hit;

    if (GetWorld()->LineTraceSingleByChannel(
        Hit, Camera, End, ECC_Visibility, Params) &&
        (Hit.bStartPenetrating ||
            FVector::Dist(Hit.ImpactPoint, End) > 15.0))
    {
        return false;
    }

    return true;
}

void AERH2TestDriver::ToggleDoor()
{
    using namespace ERBuildingLayout;

    if (bFurnishing ||
        (Selected != EBuildPart::DoorFrame &&
            (bUpperLevel || Selected != EBuildPart::GateFrame)))
    {
        Message(TEXT("Select door/gate frame first"));
        return;
    }

    FBuildRequest R;
    UERInventoryComponent* Inventory = nullptr;

    if (!MakeRequest(false, R, Inventory) ||
        !Runtime->TryToggleDoor(R, bUpperLevel))
    {
        Message(TEXT("H2 door blocked or unavailable"));
    }
    else
    {
        Message(TEXT("H2 door toggled"));
    }
}

void AERH2TestDriver::ShowSettlement()
{
    using namespace ERBuildingLayout;

    if (!IsValid(Runtime))
    {
        return;
    }

    std::vector<FSettlementGroup> Groups;

    if (!Runtime->GetSettlementGroups(Groups))
    {
        return;
    }

    int32 Tiles = 0;
    int32 Covered = 0;

    for (const auto& Group : Groups)
    {
        Tiles += static_cast<int32>(Group.FoundationTiles);

        if (Group.IsCovered())
        {
            ++Covered;
        }
    }

    std::vector<FUtilityGroup> Utility;

    int32 Power = 0;
    int32 Demand = 0;
    int32 Lamps = 0;
    int32 Charge = 0;
    int32 Water = 0;
    int32 StoredWater = 0;
    int32 Planters = 0;
    int32 Mature = 0;
    int32 Greenhouses = 0;
    int32 MatureGreenhouses = 0;

    if (Runtime->GetUtilityGroups(Utility))
    {
        for (const auto& Group : Utility)
        {
            Power += Group.PowerAvailable;
            Demand += Group.PowerDemand;
            Charge += Group.GeneratorCharge;

            Lamps += static_cast<int32>(
                Group.PoweredLamps.size());

            Water += Group.WaterCapacity;
            StoredWater += Group.WaterStored;
            Planters += Group.Planters;
            Mature += Group.MaturePlanters;
            Greenhouses += Group.Greenhouses;
            MatureGreenhouses += Group.MatureGreenhouses;
        }
    }

    std::vector<FShelterZone> Zones;

    int32 Enclosed = 0;
    int32 EnclosedTiles = 0;
    int32 Beds = 0;

    if (Runtime->GetShelterZones(Zones))
    {
        for (const auto& Zone : Zones)
        {
            if (Zone.IsEnclosed())
            {
                ++Enclosed;

                EnclosedTiles += static_cast<int32>(
                    Zone.Tiles.size());

                Beds += static_cast<int32>(Zone.Beds);
            }

            const auto Grid = Zone.Level == 1
                ? Runtime->GetUpperGrid()
                : Runtime->GetFixedGrid();

            for (const auto& C : Zone.Tiles)
            {
                DrawDebugBox(
                    GetWorld(),
                    Grid.TransformPosition(
                        FVector(
                            C.X * CellSizeCm,
                            C.Y * CellSizeCm,
                            8)),
                    FVector(
                        CellSizeCm / 2 - 8,
                        CellSizeCm / 2 - 8,
                        2),
                    Grid.GetRotation(),
                    Zone.IsEnclosed()
                    ? FColor::Green
                    : FColor::Orange,
                    false,
                    4.0f,
                    0,
                    3.0f);
            }
        }
    }

    const auto& Network = Runtime->GetUtilityNetwork();
    const auto Grid = Runtime->GetFixedGrid();

    std::vector<FAnimalPen> Pens;

    int32 ReadyPens = 0;
    int32 FreePenTiles = 0;

    if (Runtime->GetAnimalPens(Pens))
    {
        for (const auto& Pen : Pens)
        {
            if (Pen.IsReady())
            {
                ++ReadyPens;

                FreePenTiles += static_cast<int32>(
                    Pen.FreeTiles);
            }

            for (const auto& C : Pen.Tiles)
            {
                DrawDebugBox(
                    GetWorld(),
                    Grid.TransformPosition(
                        FVector(
                            C.X * CellSizeCm,
                            C.Y * CellSizeCm,
                            14)),
                    FVector(
                        CellSizeCm / 2 - 13,
                        CellSizeCm / 2 - 13,
                        2),
                    Grid.GetRotation(),
                    Pen.IsReady()
                    ? FColor(128, 255, 140)
                    : FColor::Orange,
                    false,
                    4.0f,
                    0,
                    3.0f);
            }
        }
    }

    for (const auto* Links :
        { &Network.Links, &Network.WaterLinks })
    {
        for (const auto& Key : *Links)
        {
            FCell A;
            FCell B;

            if (!TryUtilityBanks(Key, A, B))
            {
                continue;
            }

            const double Height =
                Network.Separate &&
                Links == &Network.WaterLinks
                ? 35.0
                : 20.0;

            DrawDebugLine(
                GetWorld(),
                Grid.TransformPosition(
                    FVector(
                        A.X * CellSizeCm,
                        A.Y * CellSizeCm,
                        Height)),
                Grid.TransformPosition(
                    FVector(
                        B.X * CellSizeCm,
                        B.Y * CellSizeCm,
                        Height)),
                Network.Separate &&
                Links == &Network.Links
                ? FColor::Yellow
                : FColor::Cyan,
                false,
                4.0f,
                0,
                6.0f);
        }
    }

    const auto& Claims = Runtime->GetClaims();

    for (const auto& C : Claims.Owners)
    {
        DrawDebugBox(
            GetWorld(),
            Grid.TransformPosition(
                FVector(
                    C.first.X * CellSizeCm,
                    C.first.Y * CellSizeCm,
                    28)),
            FVector(
                CellSizeCm / 2 - 18,
                CellSizeCm / 2 - 18,
                2),
            Grid.GetRotation(),
            C.second == Runtime->GetTestOwner()
            ? FColor::Blue
            : FColor::Red,
            false,
            4.0f,
            0,
            4.0f);
    }

    Message(FString::Printf(
        TEXT("H2: %d groups, %d m2, %d roofed; links %d + %d water (%s); claims %d (owner %d); shelter %d/%d zones, %d m2 enclosed, %d beds; power %d/%d, %d lit, %d charge; water %d/%d, crops %d/%d mature; greenhouses %d/%d; pens %d/%d ready, %d free tiles; docks %d"),
        static_cast<int32>(Groups.size()),
        Tiles * 9,
        Covered,
        static_cast<int32>(Network.Links.size()),
        static_cast<int32>(Network.WaterLinks.size()),
        Network.Separate
        ? TEXT("separate")
        : Network.Explicit
        ? TEXT("shared")
        : TEXT("auto"),
        static_cast<int32>(Claims.Owners.size()),
        Claims.Enabled ? Runtime->GetTestOwner() : 0,
        Enclosed,
        static_cast<int32>(Zones.size()),
        EnclosedTiles * 9,
        Beds,
        Power,
        Demand,
        Lamps,
        Charge,
        StoredWater,
        Water,
        Mature,
        Planters,
        MatureGreenhouses,
        Greenhouses,
        ReadyPens,
        static_cast<int32>(Pens.size()),
        FreePenTiles,
        Runtime->GetDockCount()));
}

void AERH2TestDriver::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    using namespace ERBuildingLayout;

    if (bFurnishing)
    {
        FFurnishRequest R;
        UERInventoryComponent* Inventory = nullptr;

        FCell Cell;
        std::vector<ERBuildingLayout::FBox> Boxes;

        if (!MakeFurnitureRequest(false, R, Inventory) ||
            !TryResolveFurniture(R, Cell) ||
            !TryFurnitureGeometry(Cell, R.Kind, Boxes))
        {
            return;
        }

        const auto Color =
            Runtime->PreviewFurnish(
                R, Inventory, bUpperLevel).Status
            == EFurnishStatus::Success
            ? FColor::Green
            : FColor::Red;

        const auto Grid = bUpperLevel
            ? Runtime->GetUpperGrid()
            : Runtime->GetFixedGrid();

        for (const auto& Box : Boxes)
        {
            DrawDebugBox(
                GetWorld(),
                Grid.TransformPosition(
                    FVector(Box.X, Box.Y, Box.Z)),
                FVector(
                    Box.SizeX / 2,
                    Box.SizeY / 2,
                    Box.SizeZ / 2),
                Grid.GetRotation(),
                Color,
                false,
                0.12f,
                0,
                2.0f);
        }

        return;
    }

    FBuildRequest R;
    UERInventoryComponent* Inventory = nullptr;

    if (!MakeRequest(false, R, Inventory))
    {
        return;
    }

    FBuildQueryPlan Plan;

    if (!TryMakeWorldQueryPlan(R, Plan))
    {
        return;
    }

    const auto Outcome = bUpperLevel
        ? Runtime->PreviewUpperApply(R, Inventory)
        : Runtime->PreviewApply(R, Inventory);

    const auto Color =
        Outcome.Status == ETransactionStatus::Success
        ? FColor::Green
        : FColor::Red;

    const auto Grid = bUpperLevel
        ? Runtime->GetUpperGrid()
        : Runtime->GetFixedGrid();

    for (const auto& Box : Plan.ClearanceBoxes)
    {
        DrawDebugBox(
            GetWorld(),
            Grid.TransformPosition(
                FVector(Box.X, Box.Y, Box.Z)),
            FVector(
                Box.SizeX / 2,
                Box.SizeY / 2,
                Box.SizeZ / 2),
            Grid.GetRotation(),
            Color,
            false,
            0.12f,
            0,
            2.0f);
    }
}

void AERH2TestDriver::Apply(bool bRemove)
{
    using namespace ERBuildingLayout;

    if (bFurnishing)
    {
        FFurnishRequest R;
        UERInventoryComponent* Inv = nullptr;

        if (!MakeFurnitureRequest(bRemove, R, Inv))
        {
            Message(TEXT("Aim at furniture tile"));
            return;
        }

        const auto Result =
            Runtime->TryFurnish(R, Inv, bUpperLevel);

        if (Result.Status == EFurnishStatus::Success)
        {
            Message(FString::Printf(
                TEXT("H2 furniture applied; %d Wood"),
                Result.Cost));
        }
        else
        {
            Message(FString::Printf(
                TEXT("H2 furniture rejected (%d)"),
                static_cast<int32>(Result.Status)));
        }

        return;
    }

    FBuildRequest R;
    UERInventoryComponent* Inventory = nullptr;

    if (!MakeRequest(bRemove, R, Inventory))
    {
        Message(TEXT("Aim at selected build plane; close inventory"));
        return;
    }

    const auto Result = bUpperLevel
        ? Runtime->TryUpperApply(R, Inventory)
        : Runtime->TryApply(R, Inventory);

    if (Result.Status == ETransactionStatus::Success)
    {
        Message(FString::Printf(
            TEXT("H2 applied; %d Wood cost"),
            Result.RequiredWood));
    }
    else
    {
        Message(FString::Printf(
            TEXT("H2 rejected: transaction %d placement %d"),
            static_cast<int32>(Result.Status),
            static_cast<int32>(Result.Placement)));
    }
}

void AERH2TestDriver::Upgrade()
{
    using namespace ERBuildingLayout;

    FBuildRequest R;
    UERInventoryComponent* Inventory = nullptr;

    if (!MakeRequest(false, R, Inventory))
    {
        Message(TEXT("H2 upgrade: select and aim at existing piece"));
        return;
    }

    const auto Result =
        Runtime->TryUpgrade(R, Inventory, bUpperLevel);

    if (Result.Status == EUpgradeStatus::Success)
    {
        Message(FString::Printf(
            TEXT("H2 upgraded: %d %s"),
            Result.Cost,
            Result.Resource == EBuildTier::Stone
            ? TEXT("Stone")
            : TEXT("Metal")));
    }
    else
    {
        Message(FString::Printf(
            TEXT("H2 upgrade rejected (%d); required %d"),
            static_cast<int32>(Result.Status),
            Result.Cost));
    }
}

void AERH2TestDriver::SelectFence()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::Fence;
    Message(TEXT("Fence: 4 Wood"));
}

void AERH2TestDriver::SelectGate()
{
    bFurnishing = false;
    Selected = ERBuildingLayout::EBuildPart::GateFrame;
    Message(TEXT("Gate frame: 6 Wood"));
}

void AERH2TestDriver::SelectChest()
{
    bFurnishing = true;
    SelectedFurniture = ERBuildingLayout::EFurniture::Chest;
    Message(TEXT("Chest: 12 Wood; F5 resource, F6 deposit, F7 withdraw"));
}

void AERH2TestDriver::SelectTable()
{
    bFurnishing = true;
    SelectedFurniture = ERBuildingLayout::EFurniture::Table;
    Message(TEXT("Table: 8 Wood"));
}

void AERH2TestDriver::SelectBed()
{
    bFurnishing = true;
    SelectedFurniture = ERBuildingLayout::EFurniture::Bed;
    Message(TEXT("Bed: 10 Wood (prototype furniture)"));
}

namespace
{
    const TCHAR* StorageName(
        ERBuildingLayout::EStoredResource Resource)
    {
        using namespace ERBuildingLayout;

        return Resource == EStoredResource::Wood
            ? TEXT("Wood")
            : Resource == EStoredResource::Stone
            ? TEXT("Stone")
            : TEXT("Metal");
    }
}

void AERH2TestDriver::CycleStoredResource()
{
    using namespace ERBuildingLayout;

    StoredResource = static_cast<EStoredResource>(
        (static_cast<uint8>(StoredResource) + 1) % 3);

    Message(FString::Printf(
        TEXT("H2 storage selected: %s"),
        StorageName(StoredResource)));
}

void AERH2TestDriver::Deposit()
{
    Transfer(true);
}

void AERH2TestDriver::Withdraw()
{
    Transfer(false);
}

void AERH2TestDriver::Transfer(bool bDeposit)
{
    using namespace ERBuildingLayout;

    if (!bFurnishing ||
        SelectedFurniture != EFurniture::Chest)
    {
        Message(TEXT("Select chest first (F2)"));
        return;
    }

    FFurnishRequest R;
    UERInventoryComponent* Inv = nullptr;

    if (!MakeFurnitureRequest(true, R, Inv))
    {
        Message(TEXT("Aim at chest; close inventory"));
        return;
    }

    const auto Result = Runtime->TryStorage(
        R, StoredResource, 5, bDeposit, Inv, bUpperLevel);

    if (Result == EStorageStatus::Success)
    {
        Message(FString::Printf(
            TEXT("Chest: %d %s after transfer"),
            Runtime->GetChestStock(
                R, StoredResource, bUpperLevel),
            StorageName(StoredResource)));
    }
    else
    {
        Message(FString::Printf(
            TEXT("H2 storage rejected (%d)"),
            static_cast<int32>(Result)));
    }
}

bool AERH2TestDriver::MakeFurnitureRequest(
    bool bExisting,
    ERBuildingLayout::FFurnishRequest& Out,
    UERInventoryComponent*& Inventory) const
{
    using namespace ERBuildingLayout;

    if (!bFurnishing ||
        !IsValid(Runtime) ||
        !Controller.IsValid())
    {
        return false;
    }

    APawn* Pawn = Controller->GetPawn();

    if (!IsValid(Pawn))
    {
        return false;
    }

    Inventory =
        Pawn->FindComponentByClass<UERInventoryComponent>();

    if (!IsValid(Inventory) || Inventory->IsInventoryOpen())
    {
        return false;
    }

    FVector Camera;
    FRotator Rotation;

    Controller->GetPlayerViewPoint(Camera, Rotation);

    const auto Grid = bUpperLevel
        ? Runtime->GetUpperGrid()
        : Runtime->GetFixedGrid();

    const FVector Local =
        Grid.InverseTransformPosition(Camera);

    const FVector Dir =
        Grid.InverseTransformVectorNoScale(Rotation.Vector());

    const FVector Source =
        Grid.InverseTransformPosition(Pawn->GetActorLocation());

    FPoint3 Target;

    if (!TryAimAtPlane(
        FurnitureAnchorZ,
        { Local.X, Local.Y, Local.Z },
        { Dir.X, Dir.Y, Dir.Z },
        Target))
    {
        return false;
    }

    FFurnishRequest Candidate{
        SelectedFurniture,
        bExisting ? EBuildAction::Remove : EBuildAction::Place,
        { Source.X, Source.Y, Source.Z },
        Target
    };

    FCell Cell;

    if (!TryResolveFurniture(Candidate, Cell))
    {
        return false;
    }

    const FVector End = Grid.TransformPosition(
        FVector(
            Cell.X * CellSizeCm,
            Cell.Y * CellSizeCm,
            FurnitureAnchorZ));

    FCollisionQueryParams Params(
        SCENE_QUERY_STAT(ERH2FurnishingAim), false);

    Params.AddIgnoredActor(Pawn);

    FHitResult Hit;

    if (GetWorld()->LineTraceSingleByChannel(
        Hit, Camera, End, ECC_Visibility, Params))
    {
        if (Hit.bStartPenetrating)
        {
            return false;
        }

        if (FVector::Dist(Hit.ImpactPoint, End) > 10.0)
        {
            if (!bExisting ||
                !Runtime->OwnsStructure(Hit.GetActor()))
            {
                return false;
            }

            const FVector P =
                Grid.InverseTransformPosition(Hit.ImpactPoint);

            std::vector<ERBuildingLayout::FBox> Boxes;

            if (!TryFurnitureGeometry(
                Cell, Candidate.Kind, Boxes))
            {
                return false;
            }

            bool bOnTarget = false;

            for (const auto& B : Boxes)
            {
                if (FMath::Abs(P.X - B.X) <= B.SizeX / 2 + 2 &&
                    FMath::Abs(P.Y - B.Y) <= B.SizeY / 2 + 2 &&
                    FMath::Abs(P.Z - B.Z) <= B.SizeZ / 2 + 2)
                {
                    bOnTarget = true;
                }
            }

            if (!bOnTarget)
            {
                return false;
            }
        }
    }

    Out = Candidate;
    return true;
}

void AERH2TestDriver::CycleUtility()
{
    using namespace ERBuildingLayout;

    if (!bFurnishing)
    {
        SelectedFurniture = EFurniture::SolarPanel;
    }
    else
    {
        switch (SelectedFurniture)
        {
        case EFurniture::SolarPanel:
            SelectedFurniture = EFurniture::Lamp;
            break;

        case EFurniture::Lamp:
            SelectedFurniture = EFurniture::WaterTank;
            break;

        case EFurniture::WaterTank:
            SelectedFurniture = EFurniture::Planter;
            break;

        case EFurniture::Planter:
            SelectedFurniture = EFurniture::Greenhouse;
            break;

        case EFurniture::Greenhouse:
            SelectedFurniture = EFurniture::Generator;
            break;

        default:
            SelectedFurniture = EFurniture::SolarPanel;
            break;
        }
    }

    bFurnishing = true;
    bUpperLevel = false;

    const TCHAR* Name =
        SelectedFurniture == EFurniture::SolarPanel
        ? TEXT("Solar panel")
        : SelectedFurniture == EFurniture::Lamp
        ? TEXT("Lamp")
        : SelectedFurniture == EFurniture::WaterTank
        ? TEXT("Water tank")
        : SelectedFurniture == EFurniture::Planter
        ? TEXT("Planter")
        : SelectedFurniture == EFurniture::Greenhouse
        ? TEXT("Greenhouse (sunlight, 6 water per pulse)")
        : TEXT("Generator (Home: charge, End: pulse)");

    Message(FString::Printf(
        TEXT("%s: %d Wood (test)"),
        Name,
        FurnishCost(SelectedFurniture)));
}

void AERH2TestDriver::ClaimSettlement()
{
    EditClaim(false);
}

void AERH2TestDriver::ReleaseSettlement()
{
    EditClaim(true);
}

void AERH2TestDriver::SwitchTestOwner()
{
    if (IsValid(Runtime) && Runtime->CycleTestOwner())
    {
        Message(FString::Printf(
            TEXT("Test identity %d"),
            Runtime->GetTestOwner()));
    }
    else
    {
        Message(TEXT("Test claims disabled"));
    }
}

void AERH2TestDriver::EditClaim(bool bRelease)
{
    using namespace ERBuildingLayout;

    if (!IsValid(Runtime) ||
        !Runtime->GetClaims().Enabled ||
        bUpperLevel ||
        bFurnishing ||
        Selected != EBuildPart::Foundation)
    {
        Message(TEXT("Claim mode: select ground foundation first"));
        return;
    }

    FBuildRequest R;
    UERInventoryComponent* Inv = nullptr;

    if (!MakeRequest(true, R, Inv))
    {
        Message(TEXT("Aim at existing ground foundation"));
        return;
    }

    if (Runtime->TrySettlementClaim(R, bRelease))
    {
        Message(FString::Printf(
            TEXT("Test identity %d: settlement %s"),
            Runtime->GetTestOwner(),
            bRelease ? TEXT("released") : TEXT("claimed")));
    }
    else
    {
        Message(TEXT("Claim rejected (missing, unchanged or foreign tile)"));
    }
}

void AERH2TestDriver::CycleUtilityChannel()
{
    using namespace ERBuildingLayout;

    if (!IsValid(Runtime) ||
        !Runtime->GetUtilityNetwork().Separate)
    {
        return;
    }

    UtilityChannel = UtilityChannel == EUtilityChannel::Power
        ? EUtilityChannel::Water
        : EUtilityChannel::Power;

    Message(UtilityChannel == EUtilityChannel::Power
        ? TEXT("Selected power connection")
        : TEXT("Selected water connection"));
}

void AERH2TestDriver::AddUtilityLink()
{
    EditUtilityLink(false);
}

void AERH2TestDriver::RemoveUtilityLink()
{
    EditUtilityLink(true);
}

void AERH2TestDriver::EditUtilityLink(bool bRemove)
{
    using namespace ERBuildingLayout;

    if (!IsValid(Runtime) ||
        !Runtime->GetUtilityNetwork().Explicit ||
        bUpperLevel ||
        bFurnishing ||
        Selected != EBuildPart::Wall)
    {
        Message(TEXT("Explicit utility mode: ground wall selection required"));
        return;
    }

    FBuildRequest R;
    UERInventoryComponent* Inv = nullptr;

    if (!MakeRequest(bRemove, R, Inv))
    {
        Message(TEXT("Aim at shared foundation edge"));
        return;
    }

    const bool bSeparate =
        Runtime->GetUtilityNetwork().Separate;

    const auto Channel = bSeparate
        ? UtilityChannel
        : EUtilityChannel::Power;

    const TCHAR* Name = bSeparate
        ? (Channel == EUtilityChannel::Power
            ? TEXT("Power")
            : TEXT("Water"))
        : TEXT("Shared conduit");

    const auto Result =
        Runtime->TryUtilityLink(R, Inv, Channel);

    if (Result == EUtilityLinkStatus::Success)
    {
        Message(FString::Printf(
            TEXT("%s %s"),
            Name,
            bRemove ? TEXT("removed") : TEXT("linked: 2 Wood")));
    }
    else
    {
        Message(FString::Printf(
            TEXT("Conduit rejected (%d)"),
            static_cast<int32>(Result)));
    }
}

void AERH2TestDriver::ChargeGenerator()
{
    using namespace ERBuildingLayout;

    if (!bFurnishing ||
        SelectedFurniture != EFurniture::Generator ||
        bUpperLevel)
    {
        Message(TEXT("Select and aim at generator first"));
        return;
    }

    FFurnishRequest R;
    UERInventoryComponent* Inv = nullptr;

    if (!MakeFurnitureRequest(true, R, Inv))
    {
        Message(TEXT("Aim at generator; close inventory"));
        return;
    }

    const auto Result =
        Runtime->ChargeTestGenerator(R, Inv);

    if (Result == EGeneratorStatus::Success)
    {
        Message(TEXT("Generator: +1 charge; 3 Wood"));
    }
    else
    {
        Message(FString::Printf(
            TEXT("Generator charge rejected (%d)"),
            static_cast<int32>(Result)));
    }
}

void AERH2TestDriver::PowerPulse()
{
    ERBuildingLayout::FPowerStep Step;

    if (IsValid(Runtime) && Runtime->AdvanceTestPower(Step))
    {
        Message(FString::Printf(
            TEXT("Power pulse: %d charge used, %d lamps lit for next pulse"),
            Step.ChargeUsed,
            Step.PoweredAfter));
    }
    else
    {
        Message(TEXT("Power pulse rejected"));
    }
}

void AERH2TestDriver::ToggleSunlight()
{
    if (IsValid(Runtime))
    {
        Message(Runtime->ToggleTestSunlight()
            ? TEXT("H2 solar test mode toggled")
            : TEXT("H2 solar mode rejected"));
    }
}

void AERH2TestDriver::CycleStair()
{
    using namespace ERBuildingLayout;

    if (!bFurnishing ||
        !IsStair(SelectedFurniture) ||
        SelectedFurniture == EFurniture::StairWest)
    {
        SelectedFurniture = EFurniture::StairNorth;
    }
    else
    {
        SelectedFurniture = static_cast<EFurniture>(
            static_cast<uint8>(SelectedFurniture) + 1);
    }

    bFurnishing = true;
    bUpperLevel = false;

    const auto Side = StairSide(SelectedFurniture);

    const TCHAR* Direction =
        Side == ESide::North ? TEXT("North")
        : Side == ESide::East ? TEXT("East")
        : Side == ESide::South ? TEXT("South")
        : TEXT("West");

    Message(FString::Printf(
        TEXT("Stairs %s: 18 Wood, uncovered foundation toward adjacent roof"),
        Direction));
}

void AERH2TestDriver::CycleBridge()
{
    using namespace ERBuildingLayout;

    if (!bFurnishing)
    {
        SelectedFurniture = EFurniture::BridgeNorthSouth;
    }
    else
    {
        switch (SelectedFurniture)
        {
        case EFurniture::BridgeNorthSouth: SelectedFurniture = EFurniture::BridgeEastWest; break;
        case EFurniture::BridgeEastWest: SelectedFurniture = EFurniture::DockNorth; break;
        case EFurniture::DockNorth: SelectedFurniture = EFurniture::DockEast; break;
        case EFurniture::DockEast: SelectedFurniture = EFurniture::DockSouth; break;
        case EFurniture::DockSouth: SelectedFurniture = EFurniture::DockWest; break;
        default: SelectedFurniture = EFurniture::BridgeNorthSouth; break;
        }
    }

    bFurnishing = true;
    bUpperLevel = false;

    if (IsDock(SelectedFurniture))
    {
        const auto Side = DockBankSide(SelectedFurniture);
        const TCHAR* Direction =
            Side == ESide::North ? TEXT("North")
            : Side == ESide::East ? TEXT("East")
            : Side == ESide::South ? TEXT("South")
            : TEXT("West");
        Message(FString::Printf(
            TEXT("Dock: bank %s, 16 Wood, configured test-water tile only"),
            Direction));
    }
    else
    {
        Message(SelectedFurniture == EFurniture::BridgeNorthSouth
            ? TEXT("Bridge N-S: 20 Wood")
            : TEXT("Bridge E-W: 20 Wood"));
    }
}

void AERH2TestDriver::RainPulse()
{
    ERBuildingLayout::FWaterStep Step;

    if (IsValid(Runtime) &&
        Runtime->AdvanceTestWater(true, Step))
    {
        Message(FString::Printf(
            TEXT("H2 test rain: +%d water, %d consumed, %d grew (%d greenhouse)"),
            Step.Collected,
            Step.Consumed,
            Step.Grown,
            Step.GreenhousesGrown));
    }
    else
    {
        Message(TEXT("H2 water step rejected"));
    }
}

void AERH2TestDriver::HarvestPlanter()
{
    using namespace ERBuildingLayout;

    if (!bFurnishing ||
        !IsGrowingFurniture(SelectedFurniture))
    {
        Message(TEXT("Select planter or greenhouse first"));
        return;
    }

    FFurnishRequest R;
    UERInventoryComponent* Inv = nullptr;

    if (MakeFurnitureRequest(true, R, Inv) &&
        Runtime->HarvestTestPlanter(R))
    {
        Message(TEXT("H2 virtual test harvest: 3 units; no inventory credit"));
    }
    else
    {
        Message(TEXT("H2 planter not ready or unavailable"));
    }
}

void AERH2TestDriver::SelectGroundLevel()
{
    bUpperLevel = false;
    bFurnishing = false;

    Message(TEXT("H2 ground level"));
}

void AERH2TestDriver::SelectUpperLevel()
{
    bUpperLevel = true;
    bFurnishing = false;

    Selected = ERBuildingLayout::EBuildPart::Wall;

    Message(TEXT("H2 upper level: walls, frames, roof, chest, table and bed on supported floor"));
}

namespace
{
    const TCHAR* BuildName(ERBuildingLayout::EBuildPart Part)
    {
        using namespace ERBuildingLayout;

        switch (Part)
        {
        case EBuildPart::Foundation:
            return TEXT("Foundation");

        case EBuildPart::Wall:
            return TEXT("Wall");

        case EBuildPart::DoorFrame:
            return TEXT("Door frame");

        case EBuildPart::WindowFrame:
            return TEXT("Window frame");

        case EBuildPart::Roof:
            return TEXT("Roof");

        case EBuildPart::Fence:
            return TEXT("Fence");

        case EBuildPart::GateFrame:
            return TEXT("Gate");
        }

        return TEXT("Unknown");
    }

    const TCHAR* FurnitureName(
        ERBuildingLayout::EFurniture Part)
    {
        using namespace ERBuildingLayout;

        switch (Part)
        {
        case EFurniture::Chest:
            return TEXT("Chest");

        case EFurniture::Table:
            return TEXT("Table");

        case EFurniture::Bed:
            return TEXT("Bed");

        case EFurniture::SolarPanel:
            return TEXT("Solar panel");

        case EFurniture::Lamp:
            return TEXT("Lamp");

        case EFurniture::WaterTank:
            return TEXT("Water tank");

        case EFurniture::Planter:
            return TEXT("Planter");

        case EFurniture::Greenhouse:
            return TEXT("Greenhouse");

        case EFurniture::Generator:
            return TEXT("Generator");

        case EFurniture::StairNorth:
            return TEXT("Stairs north");

        case EFurniture::StairEast:
            return TEXT("Stairs east");

        case EFurniture::StairSouth:
            return TEXT("Stairs south");

        case EFurniture::StairWest:
            return TEXT("Stairs west");

        case EFurniture::BridgeNorthSouth:
            return TEXT("Bridge north/south");

        case EFurniture::BridgeEastWest:
            return TEXT("Bridge east/west");

        case EFurniture::DockNorth:
            return TEXT("Dock north bank");

        case EFurniture::DockEast:
            return TEXT("Dock east bank");

        case EFurniture::DockSouth:
            return TEXT("Dock south bank");

        case EFurniture::DockWest:
            return TEXT("Dock west bank");
        }

        return TEXT("Unknown");
    }
}

FText AERH2TestDriver::HudSelection() const
{
    using namespace ERBuildingLayout;

    return FText::FromString(FString::Printf(
        TEXT("%s  |  %d Wood  |  %s%s"),
        bFurnishing
        ? FurnitureName(SelectedFurniture)
        : BuildName(Selected),
        bFurnishing
        ? FurnishCost(SelectedFurniture)
        : WoodCost(Selected),
        bUpperLevel
        ? TEXT("Upper level")
        : TEXT("Ground level"),
        IsValid(Runtime) &&
        Runtime->GetUtilityNetwork().Separate
        ? (UtilityChannel == EUtilityChannel::Power
            ? TEXT(" | Link: power")
            : TEXT(" | Link: water"))
        : TEXT("")));
}

FText AERH2TestDriver::HudResources() const
{
    using namespace ERBuildingLayout;

    if (!IsValid(Runtime) || !Controller.IsValid())
    {
        return FText::FromString(TEXT("Runtime unavailable"));
    }

    APawn* Pawn = Controller->GetPawn();

    auto* Inv = IsValid(Pawn)
        ? Pawn->FindComponentByClass<UERInventoryComponent>()
        : nullptr;

    return FText::FromString(FString::Printf(
        TEXT("%s | Wood %d   Stone %d   Metal %d"),
        Runtime->HasIsolatedEconomy()
        ? TEXT("TEST WALLET")
        : TEXT("H1 inventory"),
        Runtime->GetBuildResource(EStoredResource::Wood, Inv),
        Runtime->GetBuildResource(EStoredResource::Stone, Inv),
        Runtime->GetBuildResource(EStoredResource::Metal, Inv)));
}

FText AERH2TestDriver::HudFeedback() const
{
    return LastMessage.IsEmpty()
        ? FText::FromString(
            TEXT("Aim at the build grid to preview."))
        : FText::FromString(LastMessage);
}

void AERH2TestDriver::CreateHud()
{
    if (HudRoot.IsValid() ||
        !GEngine ||
        !GEngine->GameViewport)
    {
        return;
    }

    TSharedRef<SWidget> Widget =
        SNew(SOverlay)

        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(24.0f))
        [
            SNew(SBorder)
                .Padding(FMargin(14.0f))
                .BorderBackgroundColor(
                    FLinearColor(0.025f, 0.045f, 0.055f, 0.94f))
                [
                    SNew(SBox)
                        .WidthOverride(360.0f)
                        [
                            SNew(SVerticalBox)

                                + SVerticalBox::Slot()
                                .AutoHeight()
                                .Padding(0, 0, 0, 8)
                                [
                                    SNew(STextBlock)
                                        .Text(FText::FromString(
                                            TEXT("BUILD MODE  |  H2 TEST")))
                                        .ColorAndOpacity(
                                            FLinearColor(0.48f, 0.83f, 0.69f))
                                ]

                            + SVerticalBox::Slot()
                                .AutoHeight()
                                .Padding(0, 0, 0, 6)
                                [
                                    SNew(STextBlock)
                                        .Text_UObject(
                                            this,
                                            &AERH2TestDriver::HudSelection)
                                        .AutoWrapText(true)
                                ]

                            + SVerticalBox::Slot()
                                .AutoHeight()
                                .Padding(0, 0, 0, 10)
                                [
                                    SNew(STextBlock)
                                        .Text_UObject(
                                            this,
                                            &AERH2TestDriver::HudResources)
                                        .AutoWrapText(true)
                                ]

                            + SVerticalBox::Slot()
                                .AutoHeight()
                                .Padding(0, 0, 0, 8)
                                [
                                    SNew(STextBlock)
                                        .Text(FText::FromString(
                                            TEXT("NUMPAD 1-5  Structures\n- / *  Fence / Gate\nPgUp / PgDn  Upper / Ground\nF2-F4  Chest / Table / Bed (both levels)\n/  Utilities   F9 / F10  Stair / Bridge-Dock")))
                                        .AutoWrapText(true)
                                ]

                                + SVerticalBox::Slot()
                                .AutoHeight()
                                .Padding(0, 0, 0, 8)
                                [
                                    SNew(STextBlock)
                                        .Text(FText::FromString(
                                            TEXT("NUMPAD 6 Place  |  7 Remove\n0 Door  |  + Upgrade  |  . Overview\n8 Save  |  9 Load\nF5-F7 Chest  |  F8 Sun  |  F11-F12 Water\nHome Charge generator | End Power pulse\nU Select power/water (separate mode)\nInsert/Delete Link (explicit mode)\n[ / ] Claim / release  | Backslash Test owner\nF1 Hide / Show panel")))
                                        .AutoWrapText(true)
                                ]

                                + SVerticalBox::Slot()
                                .AutoHeight()
                                [
                                    SNew(STextBlock)
                                        .Text_UObject(
                                            this,
                                            &AERH2TestDriver::HudFeedback)
                                        .AutoWrapText(true)
                                        .ColorAndOpacity(
                                            FLinearColor(0.64f, 0.87f, 1.0f))
                                ]
                        ]
                ]
        ];

    Widget->SetVisibility(EVisibility::HitTestInvisible);

    HudRoot = Widget;

    GEngine->GameViewport->AddViewportWidgetContent(
        Widget, 50);
}

void AERH2TestDriver::RemoveHud()
{
    if (HudRoot.IsValid() &&
        GEngine &&
        GEngine->GameViewport)
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(
            HudRoot.ToSharedRef());
    }

    HudRoot.Reset();
}

void AERH2TestDriver::ToggleHud()
{
    if (HudRoot.IsValid())
    {
        RemoveHud();
    }
    else
    {
        CreateHud();
    }
}

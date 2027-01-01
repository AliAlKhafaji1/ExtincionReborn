
#include "ERItemIconLibrary.h"
#include "Engine/Texture2D.h"
#include "UObject/UObjectGlobals.h"

TArray<FName>
UERItemIconLibrary::GetResourceItemIDs()
{
    return
    {
        FName(TEXT("Wood")),
        FName(TEXT("Stone")),
        FName(TEXT("Fiber")),
        FName(TEXT("Berries")),
        FName(TEXT("Water")),
        FName(TEXT("Metal"))
    };
}

TArray<FName>
UERItemIconLibrary::GetCraftedItemIDs()
{
    return
    {
        FName(TEXT("StoneAxe")),
        FName(TEXT("StonePickaxe")),
        FName(TEXT("Rope")),
        FName(TEXT("WoodenPlank")),
        FName(TEXT("Campfire")),
        FName(TEXT("StorageChest")),
        FName(TEXT("Binoculars")),
        FName(TEXT("Shovel")),
        FName(TEXT("BuildingHammer")),
        FName(TEXT("Flashlight")),
        FName(TEXT("MetalAxe")),
        FName(TEXT("TrailBoots")), FName(TEXT("MetalPickaxe")), FName(TEXT("FishingRod")),
        FName(TEXT("RepairStation")), FName(TEXT("CookStation")), FName(TEXT("Workbench"))
    };
}

TArray<FName>
UERItemIconLibrary::GetAllItemIDs()
{
    TArray<FName> AllItems = GetResourceItemIDs();

    AllItems.Append(GetCraftedItemIDs());

    return AllItems;
}

bool UERItemIconLibrary::IsResourceItem(
    FName ItemID)
{
    return GetResourceItemIDs().Contains(ItemID);
}

bool UERItemIconLibrary::IsCraftedItem(
    FName ItemID)
{
    return GetCraftedItemIDs().Contains(ItemID);
}

FString UERItemIconLibrary::GetItemIconPath(
    FName ItemID)
{
    if (ItemID.IsNone())
    {
        return FString();
    }

    FString FolderPath;

    if (IsResourceItem(ItemID))
    {
        FolderPath =
            TEXT("/Game/ExtinctionReborn/UI/Icons/Resources/");
    }
    else if (IsCraftedItem(ItemID))
    {
        FolderPath =
            TEXT("/Game/ExtinctionReborn/UI/Icons/crafted/");
    }
    else
    {
        return FString();
    }

    FString ItemName = ItemID.ToString();

    // Preserve the correct asset name.

    for (const FName& KnownID : GetAllItemIDs())
    {
        if (KnownID == ItemID)
        {
            ItemName = KnownID.ToString();
            break;
        }
    }

    if (ItemID!="Rope" && ItemID!="WoodenPlank" && ItemID!="Metal" && ItemID!="Berries" && ItemID!="Water")
        return FString::Printf(TEXT("/Game/ExtinctionReborn/UI/Product14Clear/T_%s.T_%s"),*ItemName,*ItemName);
    const FString AssetName =
        TEXT("T_Icon_") + ItemName;

    return FolderPath +
        AssetName +
        TEXT(".") +
        AssetName;
}

UTexture2D* UERItemIconLibrary::GetItemIcon(
    FName ItemID)
{
    const FString AssetPath =
        GetItemIconPath(ItemID);

    if (AssetPath.IsEmpty())
    {
        return nullptr;
    }

    UTexture2D* Icon =
        LoadObject<UTexture2D>(
            nullptr,
            *AssetPath
        );

    if (IsValid(Icon))
    {
        return Icon;
    }

    // Support older imported asset names
    // ending with "_png".

    FString PackagePath;
    FString ObjectName;

    if (AssetPath.Split(
        TEXT("."),
        &PackagePath,
        &ObjectName,
        ESearchCase::CaseSensitive,
        ESearchDir::FromEnd))
    {
        const FString AlternatePath =
            PackagePath +
            TEXT("_png.") +
            ObjectName +
            TEXT("_png");

        Icon = LoadObject<UTexture2D>(
            nullptr,
            *AlternatePath
        );
    }

    if (!IsValid(Icon))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("ER Item Icons: Missing icon for %s"),
            *ItemID.ToString()
        );

        return nullptr;
    }

    return Icon;
}

void UERItemIconLibrary::LoadAllIcons(
    TMap<FName, TObjectPtr<UTexture2D>>& OutIcons)
{
    const TArray<FName> AllItems =
        GetAllItemIDs();

    int32 LoadedCount = 0;

    for (const FName& ItemID : AllItems)
    {
        if (OutIcons.Contains(ItemID) &&
            IsValid(OutIcons.FindRef(ItemID).Get()))
        {
            ++LoadedCount;
            continue;
        }

        UTexture2D* Icon =
            GetItemIcon(ItemID);

        if (IsValid(Icon))
        {
            OutIcons.Add(ItemID, Icon);

            ++LoadedCount;
        }
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("ER Item Icons: %d / %d icons loaded"),
        LoadedCount,
        AllItems.Num()
    );
}


#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ERItemIconLibrary.generated.h"

class UTexture2D;

UCLASS()
class EXTINCTIONREBORN_API UERItemIconLibrary
    : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:

    static UTexture2D* GetItemIcon(FName ItemID);

    static FString GetItemIconPath(FName ItemID);

    static bool IsResourceItem(FName ItemID);

    static bool IsCraftedItem(FName ItemID);

    static TArray<FName> GetResourceItemIDs();

    static TArray<FName> GetCraftedItemIDs();

    static TArray<FName> GetAllItemIDs();

    static void LoadAllIcons(
        TMap<FName, TObjectPtr<UTexture2D>>& OutIcons
    );
};

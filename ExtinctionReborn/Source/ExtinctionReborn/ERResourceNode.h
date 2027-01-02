
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ERResourceNode.generated.h"

class UStaticMeshComponent;
class UERInventoryComponent;

UENUM(BlueprintType)
enum class ERResourceType : uint8
{
    Wood,
    Stone,
    Fiber,
    Berries,
    Water,
    Metal,
    Clay,
    Sand,
    Coal,
    Iron,
    Copper,
    Gold,
    Silver,
    Crystal,
    RareMineral,
    Leather,
    Wool,
    Bone,
    Fish,
    Diamond
};

UCLASS()
class EXTINCTIONREBORN_API AERResourceNode
    : public AActor
{
    GENERATED_BODY()

public:

    AERResourceNode();
    double NextSalvageTime = 0.;

    UPROPERTY(VisibleAnywhere, Category = "ER|Resource")
    TObjectPtr<UStaticMeshComponent> ResourceMesh;

    UPROPERTY(EditAnywhere, Category = "ER|Resource")
    ERResourceType ResourceType =
        ERResourceType::Wood;

    UPROPERTY(EditAnywhere, Category = "ER|Resource",
        meta = (ClampMin = "1"))
    int32 MaxResources = 100;
    UPROPERTY(EditAnywhere, Category = "ER|Resource")
    bool LooseWood=false;
    UPROPERTY(EditAnywhere, Category = "ER|Resource")
    bool LooseStone=false;
    bool IsLoose() const { return LooseWood || LooseStone; }
    bool NeedsPickaxe() const { return (ResourceType==ERResourceType::Stone && !LooseStone) || (ResourceType>=ERResourceType::Coal && ResourceType<=ERResourceType::RareMineral) || ResourceType==ERResourceType::Diamond; }
    bool NeedsAxe() const { return ResourceType==ERResourceType::Wood && !LooseWood; }

    UPROPERTY(VisibleAnywhere, Category = "ER|Resource")
    int32 RemainingResources = 100;

    UPROPERTY(EditAnywhere, Category = "ER|Resource",
        meta = (ClampMin = "1"))
    int32 AmountPerGather = 5;

    UPROPERTY(EditAnywhere, Category = "ER|Resource")
    bool bCanRespawn = true;

    UPROPERTY(EditAnywhere, Category = "ER|Resource",
        meta = (ClampMin = "0.1"))
    float RespawnTime = 60.0f;

    UPROPERTY(VisibleAnywhere, Category = "ER|Resource")
    bool bDepleted = false;

    bool GatherResource(
        UERInventoryComponent* Inventory
    );

    FName GetResourceID() const;

    FString GetResourceName() const;

    FString GetInteractionText() const;

    int32 GetMaxStack() const;

    bool IsAvailable() const;

protected:

    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

private:

    UPROPERTY(Transient) TObjectPtr<class UStaticMesh> FullMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Falling;
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Pieces;
    FTimerHandle FallTimer;
    void ShowDamage(FVector Away);
    void ResetDamage();
    friend class USWSession;
    FTimerHandle RespawnTimer;

    void DepleteResource();

    void RespawnResource();
};


#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EREquipmentWidget.generated.h"

class UVerticalBox;
class UTextBlock;
class UBorder;

UCLASS()
class EXTINCTIONREBORN_API UEREquipmentWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void RefreshEquipment();

    void SetEquipmentItem(
        FName EquipmentSlot,
        const FString& ItemName);

    void ClearEquipmentItem(
        FName EquipmentSlot);

    void ClearAllEquipment();

protected:

    virtual void NativeConstruct() override;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UVerticalBox> EquipmentContainer;

    UPROPERTY()
    TMap<FName, TObjectPtr<UTextBlock>>
        EquipmentLabels;

    UPROPERTY()
    TMap<FName, FString> EquipmentItems;

    void BuildInterface();

    void CreateEquipmentSlot(
        FName SlotID,
        const FString& DisplayName);

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);
};

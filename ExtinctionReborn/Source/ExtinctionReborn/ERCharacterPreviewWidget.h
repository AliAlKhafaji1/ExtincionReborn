
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ERCharacterPreviewWidget.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class UButton;
class UTextureRenderTarget2D;
class UMaterialInterface;

UCLASS()
class EXTINCTIONREBORN_API UERCharacterPreviewWidget
    : public UUserWidget
{
    GENERATED_BODY()

public:

    void SetCharacterName(
        const FString& NewName);

    void SetCharacterLevel(
        int32 NewLevel);

    void SetPreviewRenderTarget(
        UTextureRenderTarget2D* NewRenderTarget);

    void SetPreviewMaterial(
        UMaterialInterface* NewMaterial);

    void ClearPreview();

    void RefreshCharacterPreview();

protected:
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event) override;

    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaSeconds) override;
    float StatusDelay=0.f;

    virtual TSharedRef<SWidget>
        RebuildWidget() override;

private:

    UPROPERTY()
    TObjectPtr<UTextBlock> CharacterNameText;

    UPROPERTY()
    TObjectPtr<UTextBlock> CharacterLevelText;

    UPROPERTY()
    TObjectPtr<UTextBlock> PreviewPlaceholder;

    UPROPERTY()
    TObjectPtr<UTextBlock> PreviewVitalsText;

    UPROPERTY()
    TObjectPtr<UImage> PreviewImage;

    UPROPERTY()
    TObjectPtr<UTextureRenderTarget2D> PreviewRenderTarget;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> PreviewMaterial;

    FString CharacterName = TEXT("SURVIVOR");

    int32 CharacterLevel = 1;

    UPROPERTY() TArray<TObjectPtr<UButton>> AppearanceButtons;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> AppearanceLabels;
    UFUNCTION() void CycleHair();
    UFUNCTION() void CycleBeard();
    UFUNCTION() void CycleBrows();
    void CycleAppearance(int32 AppearanceIndex);
    void UpdateAppearanceControls();
    void BuildInterface();

    UTextBlock* CreateText(
        const FString& Text,
        int32 FontSize,
        const FLinearColor& Color);

    UBorder* CreatePanel(
        const FLinearColor& Color,
        float PanelPadding);
};

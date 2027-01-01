#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SWMenu.generated.h"
UCLASS()
class USWMenu : public UUserWidget
{
 GENERATED_BODY()
public:
 UPROPERTY() TObjectPtr<class ACameraActor> Camera;
 UPROPERTY() TArray<TObjectPtr<UTexture2D>> Photos;
 TArray<TSharedPtr<FSlateBrush>> Brushes;
 TSharedPtr<class SOverlay> Root;
 TSharedPtr<class SEditableTextBox> Edit;
 TSharedPtr<class IInputProcessor> Keys;
 FString Page,Chosen,Draft,Info,Next;
 bool Paused=false,ExitAfter=false;
 double At=0,Fade=0;
 virtual TSharedRef<SWidget> RebuildWidget() override;
 virtual void ReleaseSlateResources(bool b) override;
 virtual void NativeDestruct() override;
 virtual void NativeTick(const FGeometry& G,float Dt) override;
 UFUNCTION() void Show(FString Name);
 UFUNCTION() void Act(FString Id);
 bool Escape();
 void SaveNow(bool Leave);
 void Layout();
};

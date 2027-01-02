#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SWSession.generated.h"
class UERPlayerSave;
class AERCharacter;
UCLASS()
class USWSession : public UGameInstance
{
 GENERATED_BODY()
public:
 FString Key,Title;
 int64 Created=0;
 int32 Minutes=5;
 double Played=0;
 bool LiveScene=false;
 bool Cycle=true,Climate=true,Restore=false,Active=false;
 float Sensitivity=1,Volume=1;
 FString Notice;
 TMap<FString,FVector2D> Pending;
 UPROPERTY() TObjectPtr<class USWMenu> Menu;
 virtual void Init() override;
 void Start(UWorld* W);
 void Travel(FString Id,FString Label);
 void Capture(UERPlayerSave* S);
 void Apply(UERPlayerSave* S);
 void SyncNodes(bool Writing);
 void Settings();
 void SaveSettings();
 static FString Path(FString Id);
 static UERPlayerSave* Read(FString Id,bool Fallback=true);
 static bool Write(FString Id,UERPlayerSave* S);
 static TArray<FString> List();
 static bool Erase(FString Id);
 static FString NewId(){return FGuid::NewGuid().ToString();}
};

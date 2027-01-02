#if WITH_EDITOR
#include "CoreMinimal.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionHelpers.h"
#include "WorldPartition/WorldPartitionActorDescInstance.h"
#include "Landscape.h"
#include "LandscapeHeightfieldCollisionComponent.h"
#include "FileHelpers.h"
#include "LandscapeComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "ERWorldGenerator.h"
#include "Misc/FileHelper.h"
#include "HAL/IConsoleManager.h"

static void ERBiomeMask()
{
    const auto* Gen=GetDefault<AERWorldGenerator>();
    constexpr int32 N=1024;
    TArray<uint8> Bytes;
    Bytes.SetNumZeroed(18+4*N*N);
    Bytes[2]=2; Bytes[13]=Bytes[15]=N/256; Bytes[16]=32; Bytes[17]=40;
    // R soil, G cliff, B sand, A snow. Order matches ERWorldBiome.
    const FColor Weights[]={FColor(85,0,0,0),FColor(15,35,0,245),FColor(20,240,0,0),
        FColor(155,76,0,0),FColor(32,90,176,0),FColor(188,0,0,0),FColor(25,0,160,0)};
    for(int32 Y=0;Y<N;++Y) for(int32 X=0;X<N;++X)
    {
        int32 R=0,G=0,B=0,A=0;
        for(int32 J=-2;J<=2;++J) for(int32 I=-2;I<=2;++I)
        {
            const int32 Index=int32(Gen->GetBiome((X+.5f+I)/N,(Y+.5f+J)/N));
            if(!ensure(Index>=0 && Index<UE_ARRAY_COUNT(Weights))) return;
            const auto C=Weights[Index];
            R+=C.R; G+=C.G; B+=C.B; A+=C.A;
        }
        const int32 P=18+(Y*N+X)*4;
        Bytes[P]=B/25; Bytes[P+1]=G/25; Bytes[P+2]=R/25; Bytes[P+3]=A/25;
    }
    FFileHelper::SaveArrayToFile(Bytes,*(FPaths::ProjectSavedDir()/TEXT("Terrain6/BiomeWeights.tga")));
}
static FAutoConsoleCommand ERMaskCmd(TEXT("ER.BiomeMask"),TEXT("Export terrain weights"),FConsoleCommandDelegate::CreateStatic(&ERBiomeMask));

static void MeasureER(UWorld* W)
{
 if(!W || !W->GetWorldPartition() || W->WorldType!=EWorldType::Editor) return;
 auto* WP=W->GetWorldPartition();
 TArray<FWorldPartitionReference> Keep;
 FWorldPartitionHelpers::ForEachActorDescInstance(WP,ALandscapeProxy::StaticClass(),[&](const FWorldPartitionActorDescInstance* D){Keep.Emplace(WP,D->GetGuid());return true;});
 FString Report=FString::Printf(TEXT("Descriptors %d\n"),Keep.Num());
 for(TActorIterator<APlayerStart> It(W);It;++It) Report+=TEXT("Start ")+It->GetActorLocation().ToString()+TEXT("\n");
 for(TActorIterator<AERWorldGenerator> It(W);It;++It)
 {
  int32 Counts[7]={};
  for(int Y=0;Y<=100;++Y) for(int X=0;X<=100;++X) ++Counts[int(It->GetBiome(X*.01f,Y*.01f))];
  Report+=FString::Printf(TEXT("Generator z=%f size=%f samples=%d biomes"),It->LandscapeZScale,It->WorldSizeKM,It->HeightmapResolution);
  for(auto Count:Counts) Report+=FString::Printf(TEXT(" %d"),Count);
  Report+=TEXT("\n");
 }
 const FString Base=FPaths::ProjectSavedDir();
 TUniquePtr<FArchive> File(IFileManager::Get().CreateFileWriter(*(Base/TEXT("Grid.bin"))));
 if(!File) return;
 FString Rows;
 int64 Samples=0,Errors=0;int32 Absent=0;

 for(TActorIterator<ALandscapeProxy> It(W);It;++It)
 {
  auto* P=*It;
  Report+=FString::Printf(TEXT("%s %s %s %s %s %d\n"),*P->GetActorLabel(),*P->GetLandscapeGuid().ToString(),*P->GetActorLocation().ToString(),*P->GetActorScale3D().ToString(),*P->GetActorRotation().ToString(),P->LandscapeComponents.Num());
  TArray<ULandscapeComponent*> Tiles;P->GetComponents(Tiles);for(auto* C:Tiles)
  {
   auto* H=C->GetHeightmap(false);
   TArray64<uint8> Data;
   if(!H || H->Source.GetFormat()!=TSF_BGRA8 || !H->Source.GetMipData(Data,0)){Report+=TEXT("BAD HEIGHT\n");continue;}
   int S=H->Source.GetSizeX(),T=H->Source.GetSizeY(),Q=C->ComponentSizeQuads,N=C->SubsectionSizeQuads;
   int I=FMath::RoundToInt(S*C->HeightmapScaleBias.Z),J=FMath::RoundToInt(T*C->HeightmapScaleBias.W);
   auto B=C->GetSectionBase();auto L=C->GetComponentLocation();auto A=C->GetComponentScale();
   Rows+=FString::Printf(TEXT("%d,%d,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%s,%s\n"),B.X,B.Y,Q,L.X,L.Y,L.Z,A.X,A.Y,A.Z,*P->GetLandscapeGuid().ToString(),*P->GetActorLabel());
   auto* Col=C->GetCollisionComponent();
   const uint16* CB=nullptr;
   if(Col && Col->CollisionHeightData.GetElementCount()>=(Q+1)*(Q+1))
        CB=(const uint16*)Col->CollisionHeightData.LockReadOnly();
   if(!CB)++Absent;
   for(int Y=0;Y<=Q;Y++)for(int X=0;X<=Q;X++){
    const int K=4*((J+Y+FMath::Max(Y-1,0)/N)*S+I+X+FMath::Max(X-1,0)/N);
    if(!Data.IsValidIndex(K+2)) return;
    uint16 V=Data[K+2]*256+Data[K+1];*File<<V;
    if(CB){++Samples;Errors+=int(CB[Y*(Q+1)+X]!=V);}
   }
   if(CB)Col->CollisionHeightData.Unlock();
  }
 }
 Report+=FString::Printf(TEXT("Collision %lld different %lld absent %d\n"),Samples,Errors,Absent);
 File->Close();
 FFileHelper::SaveStringToFile(Rows,*(Base/TEXT("Grid.csv")));
 FFileHelper::SaveStringToFile(Report,*(Base/TEXT("WorldReport.txt")));
 UE_LOG(LogTemp,Display,TEXT("WORLD measured %d"),Keep.Num());
}
static FAutoConsoleCommandWithWorld MeasureCmd(TEXT("ER.Measure"),TEXT("Read landscape tiles"),FConsoleCommandWithWorldDelegate::CreateStatic(&MeasureER));
#endif
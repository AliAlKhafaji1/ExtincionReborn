#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ERAquatic.generated.h"

namespace Aqua45
{
enum class Zone : uint8 { Fresh, Brackish, Marine };
enum Food : uint32
{
 Phyto=1, Zoo=2, Algae=4, Grass=8, Plants=16, Larva=32, Worm=64, Snail=128,
 Mussel=256, Oyster=512, Shrimp=1024, Crab=2048, Lobster=4096, Squid=8192,
 Octopus=16384, Detritus=32768, Microbe=65536, Fish=131072, Ray=262144,
 Turtle=524288, Mammal=1048576
};
enum Guild { Herbivore, Predator, Omni, Planktivore, Filter, Recycler };
enum Habitat { River, Lake, Estuary, Coast, Offshore, Reef, Sand, Mud, Rocks, Cave, Meadow };
struct Species
{
 const char* Id;
 const char* Latin;
 const char* Range;
 Habitat Home;
 Guild Feeding;
 uint32 Diet;
 // Approximate game tuning, not measured physiological limits.
 int Cm, Years, MinC, MaxC, Metres, Group, SpawnMonth;
 float Cruise; // metres/s
 int MinSalt, MaxSalt;
 bool Night=false;
 float Oxygen() const { return FMath::Clamp(2.f+Cruise*1.6f+(MaxC<22?1.f:0.f),2.f,6.f); }
 float Burst() const { return Cruise*(Feeding==Predator?3.6f:2.6f); }
};
struct Water
{
 double Salt, Temp, Oxygen, Depth, Light, Turbidity, Bar, Tide;
 FVector Flow;
 Zone Type() const {return Salt<=.5?Zone::Fresh:Salt<30?Zone::Brackish:Zone::Marine;}
};
TConstArrayView<Species> Catalog();
Water Sample(FVector LocationCm,double DepthM,double Days,bool Ocean,double BaseTemp);
struct Stock
{
 double Young=3, Adult=6, Condition=.7, Age=1, Size=.5;
 int LastSpawn=-1;
 double Number() const { return Young+Adult; }
};
struct Cell
{
 Habitat Place=River;
 double Climate=16;
 FVector Centre=FVector::ZeroVector;
 double Depth=3;
 TArray<Stock> Population;
 double FoodMass[17]={};
 void Seed(Habitat H,double C,FVector Pos,double D);
 void Step(double Day);
 double Take(uint32 Diet,double Amount);
};
}
UCLASS()
class UERAquaticSubsystem : public UTickableWorldSubsystem
{
 GENERATED_BODY()
public:
 virtual void Initialize(FSubsystemCollectionBase& Collection) override;
 virtual TStatId GetStatId() const override;
 virtual void Tick(float Dt) override;
 FVector Guide(class AERCreature* Agent,FVector Home,float Dt);
 int FishingLimit(FVector Pos) const;
 void LandCatch(FVector Pos,int Count);
 void Snapshot(TArray<double>& Out) const;
 static bool ValidSnapshot(const TArray<double>& In);
 void Restore(const TArray<double>& In);
private:
 void RefreshSchool();
 float SchoolTimer=0;
 TArray<TWeakObjectPtr<AERCreature>> Pool;
 TArray<Aqua45::Cell> Cells;
 double Accumulator=0, Days=0;
 struct Member
 {
  TWeakObjectPtr<AERCreature> Actor;
  FVector Target=FVector::ZeroVector;
  float Delay=0, Hunger=.35f, Energy=1;
 };
 TArray<Member> School;
};

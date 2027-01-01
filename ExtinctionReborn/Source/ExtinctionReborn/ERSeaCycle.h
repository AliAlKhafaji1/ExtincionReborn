#pragma once
#include "CoreMinimal.h"

// Game units are metres and seconds. State belongs to one offshore vent per world.
struct FERSeaCycle
{
    double Phase=0, Power=0, Depth=0, Lift=0, Heat=0, Gas=0, Acid=0;
    double Minerals=0, Reef=0, Shoal=100, Pumice=0, WaveAge=-1;
    int32 Cycle=-1;
    bool Collapse=false;
    void Advance(double Time,double Dt,bool East)
    {
        const int32 Index=FMath::FloorToInt(Time/120.);
        Phase=Time-Index*120.;
        if(Index!=Cycle)
        {
            Cycle=Index;
            FRandomStream R(5231+Index*151+(East?177:0));
            Power=Index==0 && !East ? .84 : R.FRandRange(.29f,1.f);
            Depth=R.FRandRange(8.f,45.f);
            Collapse=Lift>18 && (R.FRand()<.32f || Lift>50);
            WaveAge=-1;
        }
        WaveAge=(Phase>=1.6 && Phase<115.)?Phase-1.6:-1.;
        const double Burst=FMath::SmoothStep(0.,5.,Phase)*(1.-FMath::SmoothStep(13.,24.,Phase));
        const double Flux=Power*Burst;
        Lift=FMath::Clamp(Lift+Dt*(1.9*Flux-.048-(Collapse && Phase<12?4.:0.)),0.,68.);
        Heat=FMath::Clamp(Heat+Dt*(Flux*3.-Heat/31.),0.,55.);
        Gas=FMath::Clamp(Gas+Dt*(Flux*.09-Gas/19.),0.,1.);
        Acid=FMath::Clamp(Acid+Dt*(.037*Gas-Acid/60.),0.,1.5);
        Pumice=FMath::Clamp(Pumice+Dt*(Flux*.09-Pumice/58.),0.,1.);
        Minerals=FMath::Min(1.,Minerals+Dt*(.00085*Heat+.0004));
        Reef=FMath::Clamp(Reef+Dt*(Heat<6?.009*Minerals:-.012*Flux),0.,1.);
        Shoal=FMath::Clamp(Shoal+Dt*(.5*Reef-(FMath::Max(0.,Heat-19.)*.036+Acid*.12)*Shoal*.01),0.,100.);
    }
    double WaveX(double SourceX) const {return WaveAge<0?-15000.:SourceX+116.*WaveAge;}
    double Hazard(double Metres) const {return (Heat/55.+Acid+Pumice)*(1.-FMath::SmoothStep(60.,650.,Metres));}
};


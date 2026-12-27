#pragma once
#include "ERBuildingVisualDetails.h"
#include "ERBuildingUpperStorey.h"
#include "ERBuildingUtilities.h"

namespace ERBuildingLayout
{
    // Accent indices reuse the architectural detail material slots. Wood =
    // timber, Metal = trim, Stone = neutral surface (placeholder fabric/soil).
    // These are purely decorative, non-colliding game geometry. No changes
    // to placement, costs, stock, power/water simulation or saved records.
    inline bool TryAppendFurnishingDetails(const FOccupancySnapshot& Base,
        const FFurnishings& Furniture,const FUpperStorey& Upper,const FUtilityNetwork& Network,
        std::vector<FTierBox>& InOut)
    {
        FOccupancy Virtual;
        if(InOut.size()>MaxVisualDetailBoxes || !TryMakeUpperLayout(Base,Furniture,Upper,Virtual) ||
            !ValidateUtilityNetwork(Base,Network)) return false;
        std::vector<FTierBox> Details=InOut;
        const auto Furnish=[&](FCell Cell,EFurniture Kind,double Z)
        {
            const double X=Cell.X*CellSizeCm,Y=Cell.Y*CellSizeCm;
            const auto Add=[&](double A,double B,double C,double SX,double SY,double SZ,EBuildTier Tier)
            {
                const FBox Part{X+A,Y+B,Z+C,SX,SY,SZ};
                if(Details.size()>=MaxVisualDetailBoxes || !ValidVisualBox(Part)) return false;
                Details.push_back({Part,Tier});return true;
            };
            constexpr auto Wood=EBuildTier::Wood,Trim=EBuildTier::Metal,Neutral=EBuildTier::Stone;
            switch(Kind)
            {
            case EFurniture::Chest:
                for(double DX:{-39.0,39.0})
                    if(!Add(DX,0,71,7,64,3,Trim) || !Add(DX,-32.8,35,7,2,68,Trim) ||
                        !Add(DX,32.8,35,7,2,68,Trim)) return false;
                return Add(0,-33.5,58,14,3,12,Trim) && Add(0,0,70.5,65,57,1.5,Wood);
            case EFurniture::Table:
                for(int I=0;I<5;++I)
                    if(!Add(-52+26*I,0,85.6,24,78,2,Wood)) return false;
                return true;
            case EFurniture::Bed:
                return Add(0,-12,45.5,99,166,4,Neutral) &&
                    Add(0,64,47.5,76,30,8,Neutral) &&
                    Add(0,-70,48,100,47,3,Wood) &&
                    Add(0,94,88.6,103,15,2,Wood);
            case EFurniture::SolarPanel:
                for(int I=0;I<5;++I) for(int J=0;J<3;++J)
                    if(!Add(-58+29*I,-28+28*J,60.6,26,25,2,Trim)) return false;
                return true;
            case EFurniture::Lamp:
                return Add(0,0,81.6,31,31,2,Trim) &&
                    Add(0,-15.4,75,28,2,8,Neutral) &&
                    Add(0,15.4,75,28,2,8,Neutral);
            case EFurniture::WaterTank:
                for(double H:{18.0,91.0})
                    if(!Add(0,-50.5,H,100,2,5,Trim) || !Add(0,50.5,H,100,2,5,Trim) ||
                        !Add(-50.5,0,H,2,100,5,Trim) || !Add(50.5,0,H,2,100,5,Trim)) return false;
                return Add(0,0,111,40,40,3,Trim);
            case EFurniture::Planter:
                return Add(0,0,40.5,132,92,2,Neutral) &&
                    Add(0,-48,42,140,4,5,Wood) && Add(0,48,42,140,4,5,Wood) &&
                    Add(-68,0,42,4,92,5,Wood) && Add(68,0,42,4,92,5,Wood);
            case EFurniture::Greenhouse:
                return Add(0,-71,24,180,2,7,Trim) && Add(0,71,24,180,2,7,Trim) &&
                    Add(-96,0,24,2,130,7,Trim) && Add(96,0,24,2,130,7,Trim);
            case EFurniture::Generator:
                for(int I=0;I<6;++I)
                    if(!Add(-35+14*I,-38,30,5,2,36,Trim)) return false;
                return Add(0,0,70.5,72,42,2,Trim);
            default:
                break;
            }
            if(IsStair(Kind))
            {
                const auto Side=StairSide(Kind);
                const bool AlongX=Side==ESide::East || Side==ESide::West;
                const double Sign=(Side==ESide::North || Side==ESide::East)?1:-1;
                for(int I=0;I<15;++I)
                {
                    const double O=Sign*(-150+(I+0.5)*20);
                    if(!Add(AlongX?O:0,AlongX?0:O,(I+1)*(UpperStoreyZ/15)+0.4,
                        AlongX?17:108,AlongX?108:17,1.2,Wood)) return false;
                }
                return true;
            }
            if(IsBridge(Kind) || IsDock(Kind))
            {
                const bool AlongX=Kind==EFurniture::BridgeEastWest ||
                    (IsDock(Kind) && (DockBankSide(Kind)==ESide::East || DockBankSide(Kind)==ESide::West));
                for(int I=0;I<12;++I)
                {
                    const double O=-150+(I+0.5)*25;
                    if(!Add(AlongX?O:0,AlongX?0:O,0.5,AlongX?23:146,AlongX?146:23,1.5,Wood)) return false;
                }
                for(double Side:{-1.0,1.0})
                    if(!Add(AlongX?0:Side*70,AlongX?Side*70:0,90.5,AlongX?298:10,AlongX?10:298,2,Trim)) return false;
                return true;
            }
            return false;
        };
        for(const auto& P:Furniture) if(!Furnish(P.first,P.second.Kind,0)) return false;
        for(const auto& P:Upper.Furniture) if(!Furnish(P.first,P.second.Kind,UpperStoreyZ)) return false;
        // Legacy edges show two strips; split-mode edges show one strip per independent channel.
        for(const auto* Links:{&Network.Links,&Network.WaterLinks}) for(const auto& Key:*Links)
        {
            FCell A,B;
            if(!TryUtilityBanks(Key,A,B)) return false;
            const bool AlongX=A.X!=B.X;
            const double X=(A.X+B.X)*CellSizeCm/2,Y=(A.Y+B.Y)*CellSizeCm/2;
            for(double Side:{-1.0,1.0})
            {
                if(Network.Separate && ((Side<0)!=(Links==&Network.Links))) continue;
                if(Details.size()>=MaxVisualDetailBoxes) return false;
                const FBox Part{X+(AlongX?0:Side*9),Y+(AlongX?Side*9:0),1.65,
                    AlongX?CellSizeCm:6,AlongX?6:CellSizeCm,1.5};
                if(!ValidVisualBox(Part)) return false;
                Details.push_back({Part,Side<0?EBuildTier::Metal:EBuildTier::Stone});
            }
        }
        InOut.swap(Details);return true;
    }
}

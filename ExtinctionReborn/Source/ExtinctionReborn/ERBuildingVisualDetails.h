#pragma once
#include "ERBuildingTierGeometry.h"
#include <algorithm>
#include <cmath>

namespace ERBuildingLayout
{
    // Original, non-colliding relief on the structural boxes. The gameplay
    // envelope stays unchanged; no detail part ever spans an existing opening.
    constexpr std::size_t MaxVisualDetailBoxes=16000;
    constexpr double DetailReliefCm=1.2;
    inline bool ValidVisualBox(const FBox& B)
    {
        return std::isfinite(B.X) && std::isfinite(B.Y) && std::isfinite(B.Z) &&
            std::isfinite(B.SizeX) && std::isfinite(B.SizeY) && std::isfinite(B.SizeZ) &&
            B.SizeX>0 && B.SizeY>0 && B.SizeZ>0 &&
            B.SizeX<=CellSizeCm && B.SizeY<=CellSizeCm && B.SizeZ<=WallHeightCm;
    }
    inline bool TryMakeStructuralDetails(const std::vector<FTierBox>& Cores,std::vector<FTierBox>& Out)
    {
        std::vector<FTierBox> Details;
        for(const auto& Core:Cores)
        {
            const auto& B=Core.Box;
            if(!ValidVisualBox(B) || (Core.Tier!=EBuildTier::Wood && Core.Tier!=EBuildTier::Stone && Core.Tier!=EBuildTier::Metal)) return false;
            const auto Add=[&](FBox Part)
            {
                if(Details.size()>=MaxVisualDetailBoxes) return false;
                Details.push_back({Part,Core.Tier});return true;
            };
            // Roof/floor: inset deck panels, never extend the walking footprint.
            if(B.SizeX>=CellSizeCm-1 && B.SizeY>=CellSizeCm-1 && B.SizeZ<=FoundationDepthCm)
            {
                const int Columns=Core.Tier==EBuildTier::Wood?10:Core.Tier==EBuildTier::Stone?3:5;
                const int Rows=Core.Tier==EBuildTier::Stone?3:1;
                const double Width=B.SizeX/Columns,Length=B.SizeY/Rows;
                for(int X=0;X<Columns;++X) for(int Y=0;Y<Rows;++Y)
                    if(!Add({B.X-B.SizeX/2+(X+0.5)*Width,B.Y-B.SizeY/2+(Y+0.5)*Length,
                        B.Z+B.SizeZ/2+DetailReliefCm/4,Width-2,Length-2,DetailReliefCm})) return false;
                continue;
            }
            const bool AlongX=B.SizeX>B.SizeY;
            const double Width=AlongX?B.SizeX:B.SizeY;
            const double Thickness=AlongX?B.SizeY:B.SizeX;
            if(Thickness>WallThicknessCm || Width<12 || B.SizeZ<12) continue;
            // Each panel stays inset from the existing strip edges. Two
            // exposed faces receive horizontal timber boards, staggered
            // masonry blocks or narrow vertical metal reinforcement ribs.
            const auto Face=[&](double Side,double U,double Z,double W,double H)
            {
                const double D=Side*(Thickness/2+DetailReliefCm/4);
                return Add({B.X+(AlongX?U:D),B.Y+(AlongX?D:U),B.Z+Z,
                    AlongX?W:DetailReliefCm,AlongX?DetailReliefCm:W,H});
            };
            for(double Side:{-1.0,1.0})
            {
                if(Core.Tier==EBuildTier::Metal)
                {
                    const int Columns=std::max(1,static_cast<int>(std::ceil(Width/55.0)));
                    const double Step=(Width-4)/Columns;
                    for(int I=0;I<Columns;++I)
                        if(!Face(Side,-Width/2+2+(I+0.5)*Step,0,std::min(5.0,Step-1),B.SizeZ-4)) return false;
                    continue;
                }
                const int Rows=std::max(1,static_cast<int>(std::ceil(B.SizeZ/(Core.Tier==EBuildTier::Wood?28.0:42.0))));
                const double Height=(B.SizeZ-4)/Rows;
                for(int R=0;R<Rows;++R)
                {
                    const double Z=-B.SizeZ/2+2+(R+0.5)*Height;
                    if(Core.Tier==EBuildTier::Wood)
                    {if(!Face(Side,0,Z,Width-4,Height-1.5)) return false;continue;}
                    // Stone row intervals clipped at the strip boundaries.
                    const double Left=-Width/2+2,Right=Width/2-2,Block=85.0;
                    for(double X=Left-(R%2?Block/2:0);X<Right;X+=Block)
                    {
                        const double L=std::max(X,Left),H=std::min(X+Block,Right);
                        if(H-L>3 && !Face(Side,(L+H)/2,Z,H-L-2,Height-2)) return false;
                    }
                }
            }
        }
        Out.swap(Details);return true;
    }
}

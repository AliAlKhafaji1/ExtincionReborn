#pragma once

#include "ERBuildingPlacement.h"

namespace ERBuildingLayout
{
    // Intersect camera ray with the selected piece's anchor plane. Camera and
    // direction are in local grid coordinates. Reject parallel/behind rays.
    inline bool TryAimAtPlane(double Z,FPoint3 Camera,FPoint3 Direction,FPoint3& Out)
    {
        if(!Finite(Camera) || !Finite(Direction) || !std::isfinite(Z)) return false;
        const double Length=std::hypot(Direction.X,Direction.Y,Direction.Z);
        if(!std::isfinite(Length) || Length<1e-8) return false;
        Direction.X/=Length;Direction.Y/=Length;Direction.Z/=Length;
        if(std::abs(Direction.Z)<1e-6) return false;
        const double T=(Z-Camera.Z)/Direction.Z;
        if(!std::isfinite(T) || T<0 || T>BuildReachCm*3) return false;
        const FPoint3 Target{Camera.X+T*Direction.X,Camera.Y+T*Direction.Y,Z};
        if(!Finite(Target)) return false;
        Out=Target;
        return true;
    }

    inline bool TryAimAtBuildPlane(EBuildPart Part,FPoint3 Camera,FPoint3 Direction,FPoint3& Out)
    {
        if(Part!=EBuildPart::Foundation && Part!=EBuildPart::Roof && !IsEdgePart(Part)) return false;
        return TryAimAtPlane(Part==EBuildPart::Foundation?0:Part==EBuildPart::Roof?WallHeightCm:WallHeightCm/2,
            Camera,Direction,Out);
    }
}

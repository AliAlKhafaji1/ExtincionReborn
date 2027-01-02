#pragma once
#include "CoreMinimal.h"

namespace EROcean
{
    // Map view has +Y on the left. Metres, shared with M_ER16_Ocean.
    inline double FrontY(double X)
    {
        const double U = X + 6100.0;
        return 13.25 + 18.0*FMath::Sin(.006*U) + 3.2*FMath::Sin(.043*U)
            + .45*FMath::Sin(.39*U);
    }
    inline bool IsFreshwater(const FVector& LocationCm)
    {
        return LocationCm.Y*.01 >= FrontY(LocationCm.X*.01);
    }
}

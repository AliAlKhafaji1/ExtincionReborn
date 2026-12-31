#pragma once
#include <cstdint>
#include <limits>
namespace ERBuildingLayout
{
    enum class ECheckpoint : std::uint8_t { None, A, B };
    struct FCheckpointPlan
    {
        ECheckpoint Read=ECheckpoint::None,Write=ECheckpoint::A;
        std::int32_t NextGeneration=1;
    };
    // Invalid/missing records are passed as generation 0. Keep latest valid
    // slot intact while writing the other. Never wrap or reuse a generation.
    inline FCheckpointPlan PlanCheckpoint(std::int32_t A,std::int32_t B)
    {
        if(A<=0 && B<=0) return {};
        const bool UseA=A>0 && A>=B;
        const auto Latest=UseA?A:B;
        return {UseA?ECheckpoint::A:ECheckpoint::B,
            UseA?ECheckpoint::B:ECheckpoint::A,
            Latest==std::numeric_limits<std::int32_t>::max()?0:Latest+1};
    }
}

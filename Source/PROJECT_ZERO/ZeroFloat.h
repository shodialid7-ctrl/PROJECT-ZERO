#pragma once
#include <cstdint>
#include <cstring>

namespace Zero
{
// Fast-math builds may optimise std::isfinite away. Inspect IEEE-754 exponent.
inline bool Finite(float value)
{
    std::uint32_t bits;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}
}

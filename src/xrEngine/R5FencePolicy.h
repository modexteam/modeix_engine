#pragma once

#include <cstdint>

namespace R5
{
// D3D12 reports UINT64_MAX when the device has been removed, not when
// every submission has finished successfully.
constexpr bool FenceReached(std::uint64_t completed, std::uint64_t submitted)
{
    return completed != ~std::uint64_t{0} && completed >= submitted;
}
}

#pragma once
#include <cstdint>

// 2D OpenSimplex-style gradient noise (patent-free, smooth)
// Returns values roughly in [-1, 1].
namespace OpenSimplex {

void seed(int64_t s);
float noise2(float x, float y);

} // namespace OpenSimplex

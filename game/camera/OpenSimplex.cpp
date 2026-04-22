#include "OpenSimplex.h"
#include <cmath>
#include <cstring>

// ---------------------------------------------------------------------------
// 2D Simplex Noise – Stefan Gustavson / Peter Eastman (public domain)
// The original Simplex patent by Ken Perlin expired in 2021; this
// implementation is free to use.
// ---------------------------------------------------------------------------

namespace OpenSimplex {

static uint8_t perm[512];
static uint8_t perm12[512];

static const int GRAD_X[] = { 1,-1, 1,-1, 0, 0, 0, 0, 1,-1, 1,-1 };
static const int GRAD_Y[] = { 1, 1,-1,-1, 1,-1, 1,-1, 0, 0, 0, 0 };

static inline float dot2(int gx, int gy, float x, float y) {
    return gx * x + gy * y;
}

void seed(int64_t s) {
    // LCG shuffle of [0..255] seeded with s
    uint8_t p[256];
    for (int i = 0; i < 256; i++) p[i] = (uint8_t)i;
    for (int i = 255; i > 0; i--) {
        s = s * 6364136223846793005LL + 1442695040888963407LL;
        int j = (int)((uint64_t)(s >> 33) % (i + 1));
        uint8_t tmp = p[i]; p[i] = p[j]; p[j] = tmp;
    }
    for (int i = 0; i < 512; i++) {
        perm[i]   = p[i & 255];
        perm12[i] = perm[i] % 12;
    }
}

// Call once at startup with a fixed seed so shake looks consistent
struct AutoSeed { AutoSeed() { seed(1337); } } _auto_seed;

float noise2(float x, float y) {
    static const float F2 = 0.5f * (sqrtf(3.0f) - 1.0f);
    static const float G2 = (3.0f - sqrtf(3.0f)) / 6.0f;

    // Skew
    float s  = (x + y) * F2;
    int   i  = (int)floorf(x + s);
    int   j  = (int)floorf(y + s);
    float t  = (i + j) * G2;
    float X0 = i - t,   Y0 = j - t;
    float x0 = x - X0,  y0 = y - Y0;

    // Simplex triangle
    int i1, j1;
    if (x0 > y0) { i1 = 1; j1 = 0; }
    else          { i1 = 0; j1 = 1; }

    float x1 = x0 - i1 + G2,      y1 = y0 - j1 + G2;
    float x2 = x0 - 1.0f + 2*G2,  y2 = y0 - 1.0f + 2*G2;

    int ii = i & 255, jj = j & 255;
    int gi0 = perm12[ii      + perm[jj     ]];
    int gi1 = perm12[ii + i1 + perm[jj + j1]];
    int gi2 = perm12[ii + 1  + perm[jj + 1 ]];

    float n0 = 0, n1 = 0, n2 = 0;
    float t0 = 0.5f - x0*x0 - y0*y0;
    if (t0 >= 0) { t0 *= t0; n0 = t0*t0 * dot2(GRAD_X[gi0], GRAD_Y[gi0], x0, y0); }
    float t1 = 0.5f - x1*x1 - y1*y1;
    if (t1 >= 0) { t1 *= t1; n1 = t1*t1 * dot2(GRAD_X[gi1], GRAD_Y[gi1], x1, y1); }
    float t2 = 0.5f - x2*x2 - y2*y2;
    if (t2 >= 0) { t2 *= t2; n2 = t2*t2 * dot2(GRAD_X[gi2], GRAD_Y[gi2], x2, y2); }

    return 70.0f * (n0 + n1 + n2);  // [-1, 1]
}

} // namespace OpenSimplex

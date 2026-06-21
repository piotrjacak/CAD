#pragma once
#include "ParametricSurface.h"
#include <vector>

struct Seed {
    UV a, b;
    double dist = 0.0;
    bool ok = false;
};

// Traced intersection curve
struct IntersectionResult {
    bool ok = false;
    bool closed = false;
    std::vector<pmath::Vec3> points;
    std::vector<UV> paramA, paramB;
};

// Monte Carlo search
Seed monteCarloSeed(const ParametricSurface& A, const ParametricSurface& B,
                    bool sameSurface, int samples);

// Gauss-Newton
Seed refinePoint(const ParametricSurface& A, const ParametricSurface& B, Seed seed);

// Full pipeline
IntersectionResult findIntersection(const ParametricSurface& A, const ParametricSurface& B,
                                    bool sameSurface, int samples, double step);

// Seed from a hint point
IntersectionResult findIntersectionNear(const ParametricSurface& A, const ParametricSurface& B,
                                        const pmath::Vec3& hint, int samples, double step);

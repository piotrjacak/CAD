#pragma once
#include "paths/Machine.h"
#include "ParametricSurface.h"
#include <cmath>
#include <vector>

namespace paths {


class HeightMap {
public:
    double cell = 0.5;
    int n = 0;
    double minXY = 0.0; // lewy dolny róg mapy
    double baseZ = 0.0;
    std::vector<double> h;

    void build(const std::vector<const ParametricSurface*>& surfaces, const Machine& m);

    // najniższe Z freza gdzie frez nie wchodzi w model
    double ballTipZ(double x, double y, double r) const;
    double flatTipZ(double x, double y, double r) const;

private:
    int index(double c) const { return (int)std::floor((c - minXY) / cell); }
    double center(int i) const { return minXY + (i + 0.5) * cell; }
    double at(int i, int j) const { return h[(size_t)j * n + i]; }
};

void centerModel(const std::vector<const ParametricSurface*>& surfaces, Machine& m);

void maxDerivatives(const ParametricSurface* s, double& maxDu, double& maxDv);

HeightMap mergeMaps(const std::vector<HeightMap>& maps, int skipA, int skipB = -1);

} // namespace paths

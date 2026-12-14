#pragma once
#include "paths/BallPath.h"
#include "paths/HeightMap.h"
#include "paths/Machine.h"
#include "paths/PathWriter.h"
#include "ParametricSurface.h"
#include <string>
#include <vector>

class Scene;

namespace paths {

const double flatR = 5.0; // promien F10

// czy F10 wchodzi w model
inline bool nearModel(const HeightMap& hm, const Machine& m, double x, double y) {
    return hm.flatTipZ(x, y, flatR + 0.75) > m.baseZ + 1e-6;
}

// obrobka zgrubna
PathWriter roughingK16(const HeightMap& hm, const Machine& m);


// podstawka
void baseF10(const HeightMap& hm, const Machine& m, PathWriter& w);

// obwiednia na wysokosci z
void contourF10(const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                double z, const Machine& m, PathWriter& w);

double outwardSign(const ParametricSurface* S, const Machine& m);

// krzywe przeciec
void cornersK08(BallPath& path, double r, const std::vector<const ParametricSurface*>& surfaces,
                const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                const std::vector<HeightMap>& maps, const Machine& m);

// obrobka dokladna
PathWriter finishK08(const std::vector<const ParametricSurface*>& surfaces,
                     const std::vector<int>& patchesU, const std::vector<int>& patchesV,
                     const std::vector<HeightMap>& maps, const HeightMap& all, const Machine& m);

std::string generatePaths(Scene& scene);

} // namespace paths

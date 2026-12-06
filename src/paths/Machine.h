#pragma once
#include "core/pmath/pmath.h"

namespace paths {

// wektor w układzie frezarki
struct P3 {
    double x = 0.0, y = 0.0, z = 0.0;
};


// model: os Y w gore, podstawka XZ, y=0 
// frezarka: os Z w gore, podstawka XY, z=15
// (x, y, z) -> (x, -z, y)
struct Machine {
    double scale = 10.0;
    double blockSize = 150.0; 
    double blockHeight = 50.0;
    double baseZ = 15.0;        
    double safeZ = 70.0;        // bezpieczna wysokosc nad klockiem
    double offX = 0.0, offY = 0.0, offZ = 0.0;

    P3 toMachine(const pmath::Vec3& p) const {
        return { scale * p.x + offX, -scale * p.z + offY, baseZ + scale * p.y + offZ };
    }

    P3 dirToMachine(const pmath::Vec3& d) const { return { d.x, -d.z, d.y }; }
};

} // namespace paths

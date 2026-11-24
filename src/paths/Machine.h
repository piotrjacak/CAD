#pragma once
#include "core/pmath/pmath.h"

namespace paths {

// Punkt / wektor w układzie frezarki [mm]
struct P3 {
    double x = 0.0, y = 0.0, z = 0.0;
};

// Ustawienie modelu na klocku.
// Model: oś Y w górę, podstawka to płaszczyzna XZ, 1 jednostka = 1 cm.
// Frezarka: oś Z w górę, środek układu na spodzie środka klocka.
// Zamiana osi (x, y, z) -> (x, -z, y) zachowuje układ prawoskrętny.
struct Machine {
    double scale = 10.0;        // mm na jednostkę modelu
    double blockSize = 150.0;   // klocek 150 x 150 mm
    double blockHeight = 50.0;  // wysokość klocka
    double baseZ = 15.0;        // górna powierzchnia podstawki
    double safeZ = 66.0;        // bezpieczna wysokość nad klockiem
    double offX = 0.0, offY = 0.0; // przesunięcie wyśrodkowujące model

    P3 toMachine(const pmath::Vec3& p) const {
        return { scale * p.x + offX, -scale * p.z + offY, baseZ + scale * p.y };
    }
};

} // namespace paths

#include "paths/HeightMap.h"
#include <algorithm>

namespace paths {

void centerModel(const std::vector<const ParametricSurface*>& surfaces, Machine& m) {
    double minX = 1e30, maxX = -1e30, minZ = 1e30, maxZ = -1e30;
    for (const ParametricSurface* s : surfaces)
        for (int a = 0; a <= 200; ++a)
            for (int b = 0; b <= 200; ++b) {
                pmath::Vec3 p = s->eval(a / 200.0, b / 200.0);
                minX = std::min(minX, (double)p.x); maxX = std::max(maxX, (double)p.x);
                minZ = std::min(minZ, (double)p.z); maxZ = std::max(maxZ, (double)p.z);
            }
    m.offX = -m.scale * 0.5 * (minX + maxX);
    m.offY = m.scale * 0.5 * (minZ + maxZ);
}

void HeightMap::build(const std::vector<const ParametricSurface*>& surfaces, const Machine& m) {
    n = (int)std::lround(m.blockSize / cell);
    minXY = -0.5 * m.blockSize;
    baseZ = m.baseZ;
    h.assign((size_t)n * n, baseZ);

    for (const ParametricSurface* s : surfaces) {
        // Liczba próbek: najdłuższa pochodna [mm] / pół komórki -> kolejne próbki bliżej niż pół komórki
        double maxDu = 0.0, maxDv = 0.0;
        for (int a = 0; a <= 32; ++a)
            for (int b = 0; b <= 32; ++b) {
                maxDu = std::max(maxDu, (double)s->du(a / 32.0, b / 32.0).length());
                maxDv = std::max(maxDv, (double)s->dv(a / 32.0, b / 32.0).length());
            }
        int nu = (int)std::ceil(maxDu * m.scale / (0.5 * cell));
        int nv = (int)std::ceil(maxDv * m.scale / (0.5 * cell));

        for (int a = 0; a <= nu; ++a)
            for (int b = 0; b <= nv; ++b) {
                P3 p = m.toMachine(s->eval((double)a / nu, (double)b / nv));
                int i = index(p.x), j = index(p.y);
                if (i < 0 || j < 0 || i >= n || j >= n) continue;
                double& cur = h[(size_t)j * n + i];
                cur = std::max(cur, p.z);
            }
    }
}

double HeightMap::ballTipZ(double x, double y, double r) const {
    // Dla każdej komórki pod kulką: jak wysoko musi być czubek, żeby kulka tylko jej dotykała.
    // Kulka w odległości d od osi ma spód wyżej o r - sqrt(r^2 - d^2). Wynik to maksimum.
    double best = baseZ;
    int i0 = std::max(0, index(x - r)), i1 = std::min(n - 1, index(x + r));
    int j0 = std::max(0, index(y - r)), j1 = std::min(n - 1, index(y + r));
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) {
            double dx = center(i) - x, dy = center(j) - y;
            double d2 = dx * dx + dy * dy;
            if (d2 <= r * r) best = std::max(best, at(i, j) - (r - std::sqrt(r * r - d2)));
        }
    return best;
}

double HeightMap::flatTipZ(double x, double y, double r) const {
    // Płaskie dno dotyka najwyższej komórki pod sobą
    double best = baseZ;
    int i0 = std::max(0, index(x - r)), i1 = std::min(n - 1, index(x + r));
    int j0 = std::max(0, index(y - r)), j1 = std::min(n - 1, index(y + r));
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) {
            double dx = center(i) - x, dy = center(j) - y;
            if (dx * dx + dy * dy <= r * r) best = std::max(best, at(i, j));
        }
    return best;
}

} // namespace paths

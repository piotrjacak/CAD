#include "paths/BallPath.h"
#include <algorithm>
#include <cmath>

namespace paths {

BallPath::BallPath(const HeightMap& all, const Machine& m, double r)
    : all(all), m(m), r(r), edge(0.5 * m.blockSize + r + 2.0) {
    w.add(0.0, 0.0, m.safeZ);
}

void BallPath::moveTo(const P3& p, bool jump) {
    if (!started) { // wjazd z boku
        w.add(p.x, -edge, m.safeZ);
        last = { p.x, -edge, m.baseZ };
        w.add(last.x, last.y, last.z);
        started = true;
        jump = true;
    }
    double dx = p.x - last.x, dy = p.y - last.y, len = std::hypot(dx, dy);
    if (jump && len > 1.0) {
        // czy kulka na prostej zahaczy o model
        int k = (int)std::ceil(len / 0.5);
        double h = std::max(last.z, p.z);
        bool hit = false;
        for (int i = 1; i < k; ++i) {
            double t = (double)i / k;
            double z = all.ballTipZ(last.x + t * dx, last.y + t * dy, r);
            if (z > last.z + t * (p.z - last.z)) { hit = true; h = std::max(h, z + 0.5); }
        }
        if (hit) { // gora: pionowo w gore, poziomo na wysokosci h, zjazd do p
            if (h > last.z) w.add(last.x, last.y, h);
            if (h > p.z) { // zjazd z punktu 0.5 mm za p, jesli tam luzniej (przeszkoda z tylu), inaczej sprzed p
                double s = all.ballTipZ(p.x + 0.5 * dx / len, p.y + 0.5 * dy / len, r) < h ? 0.5 : -0.5;
                w.add(p.x + s * dx / len, p.y + s * dy / len, h);
            }
        }
    }
    w.add(p.x, p.y, p.z);
    last = p;
}

PathWriter BallPath::finish() {
    if (started) w.add(last.x, last.y, m.safeZ);
    return w;
}

} // namespace paths

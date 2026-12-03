#include "paths/BallPath.h"
#include <algorithm>
#include <cmath>

namespace paths {

BallPath::BallPath(const HeightMap& all, const Machine& m, double r)
    : all(all), m(m), big(r + 0.5), edge(0.5 * m.blockSize + r + 2.0) {
    w.add(0.0, 0.0, m.safeZ);
}

void BallPath::moveTo(const P3& p, bool jump) {
    if (!started) { // wjazd z boku: zjazd poza klockiem
        w.add(p.x, -edge, m.safeZ);
        last = { p.x, -edge, m.baseZ };
        w.add(last.x, last.y, last.z);
        started = true;
        jump = true;
    }
    if (jump) {
        int k = (int)std::ceil(std::hypot(p.x - last.x, p.y - last.y) / 0.5);
        for (int i = 1; i < k; ++i) {
            double t = (double)i / k;
            double x = last.x + t * (p.x - last.x), y = last.y + t * (p.y - last.y);
            w.add(x, y, std::max(last.z + t * (p.z - last.z), all.ballTipZ(x, y, big)));
        }
    }
    w.add(p.x, p.y, p.z);
    last = p;
}

PathWriter BallPath::finish() {
    if (started) w.add(last.x, last.y, m.safeZ); // uniesienie
    return w;
}

} // namespace paths

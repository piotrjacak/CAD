#include "paths/OffsetPiece.h"
#include <algorithm>

namespace paths {

pmath::Vec3 OffsetPiece::eval(double a, double b) const {
    if (kind == Face) {
        double u = u0 + (u1 - u0) * a, v = v0 + (v1 - v0) * b;
        return s.eval(u, v) + normal(u, v) * (float)r;
    }
    // krawedz: a wzdluz krawedzi, b przechodzi od normalnej jednej scianki do drugiej
    double u = kind == EdgeU ? u0 + (u1 - u0) * a : u0;
    double v = kind == EdgeV ? v0 + (v1 - v0) * a : v0;
    double eu = kind == EdgeV ? side : 0.0, ev = kind == EdgeU ? side : 0.0;
    pmath::Vec3 n = (normal(u - eu, v - ev) * (float)(1.0 - b) + normal(u + eu, v + ev) * (float)b).normalize();
    return s.eval(u, v) + n * (float)r;
}

pmath::Vec3 OffsetPiece::du(double a, double b) const {
    double a0 = std::max(a - h, 0.0), a1 = std::min(a + h, 1.0);
    return (eval(a1, b) - eval(a0, b)) * (float)(1.0 / (a1 - a0));
}

pmath::Vec3 OffsetPiece::dv(double a, double b) const {
    double b0 = std::max(b - h, 0.0), b1 = std::min(b + h, 1.0);
    return (eval(a, b1) - eval(a, b0)) * (float)(1.0 / (b1 - b0));
}

} // namespace paths

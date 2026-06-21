#include "Intersection.h"
#include <random>
#include <cmath>

namespace {

// Screen-space distance
double dist3(const ParametricSurface& A, const ParametricSurface& B, const UV& a, const UV& b) {
    return (A.eval(a.u, a.v) - B.eval(b.u, b.v)).length();
}

// Parameter-space distance (for self-intersection)
double paramSep(const ParametricSurface& S, const UV& a, const UV& b) {
    double du = std::fabs(a.u - b.u);
    double dv = std::fabs(a.v - b.v);
    if (S.wrapU()) du = std::min(du, 1.0 - du);
    if (S.wrapV()) dv = std::min(dv, 1.0 - dv);
    return std::sqrt(du * du + dv * dv);
}

// Wrap if cyclic, clamp otherwise
double fold(double t, bool wrap) {
    if (wrap) return t - std::floor(t);
    return t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
}

} // namespace

Seed monteCarloSeed(const ParametricSurface& A, const ParametricSurface& B,
                    bool sameSurface, int samples) {
    std::mt19937 rng(12345);
    std::uniform_real_distribution<double> uni(0.0, 1.0);
    const double minSep = 0.1;

    // Global
    Seed best;
    best.dist = 1e30;
    for (int i = 0; i < samples; ++i) {
        UV a{uni(rng), uni(rng)}, b{uni(rng), uni(rng)};
        if (sameSurface && paramSep(A, a, b) < minSep) continue;
        double d = dist3(A, B, a, b);
        if (d < best.dist) { best = Seed{a, b, d, true}; }
    }
    if (!best.ok) return best;

    // Local refinement
    double radius = 0.05;
    for (int it = 0; it < 200; ++it) {
        UV a = best.a, b = best.b;
        a.u += (uni(rng) * 2 - 1) * radius; a.v += (uni(rng) * 2 - 1) * radius;
        b.u += (uni(rng) * 2 - 1) * radius; b.v += (uni(rng) * 2 - 1) * radius;
        if (sameSurface && paramSep(A, a, b) < minSep) continue;
        double d = dist3(A, B, a, b);
        if (d < best.dist) { best.a = a; best.b = b; best.dist = d; }
        else radius *= 0.99; // shrink
    }
    return best;
}

Seed refinePoint(const ParametricSurface& A, const ParametricSurface& B, Seed s) {
    if (!s.ok) return s;

    for (int it = 0; it < 30; ++it) {
        pmath::Vec3 F = A.eval(s.a.u, s.a.v) - B.eval(s.b.u, s.b.v);
        s.dist = F.length();
        if (s.dist < 1e-6) break;

        // Jacobian
        pmath::Vec3 col[4] = {
            A.du(s.a.u, s.a.v), A.dv(s.a.u, s.a.v),
            B.du(s.b.u, s.b.v) * -1.0f, B.dv(s.b.u, s.b.v) * -1.0f
        };

        // Minimum-norm step: delta = -J^T (J J^T)^-1 F
        pmath::Mat4 m;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                double v = 0.0;
                for (int k = 0; k < 4; ++k) 
                    v += (double)col[k].data[r] * col[k].data[c];
                m.m[r][c] = (float)v;
            }
        for (int r = 0; r < 3; ++r) m.m[r][r] += 1e-9f; // regularization
        m.inverse();

        pmath::Vec3 y(
            m.m[0][0]*F.x + m.m[0][1]*F.y + m.m[0][2]*F.z,
            m.m[1][0]*F.x + m.m[1][1]*F.y + m.m[1][2]*F.z,
            m.m[2][0]*F.x + m.m[2][1]*F.y + m.m[2][2]*F.z);

        s.a.u -= col[0].dot(y); s.a.v -= col[1].dot(y);
        s.b.u -= col[2].dot(y); s.b.v -= col[3].dot(y);

        s.a.u = fold(s.a.u, A.wrapU()); s.a.v = fold(s.a.v, A.wrapV());
        s.b.u = fold(s.b.u, B.wrapU()); s.b.v = fold(s.b.v, B.wrapV());
    }

    s.dist = (A.eval(s.a.u, s.a.v) - B.eval(s.b.u, s.b.v)).length();
    s.ok = s.dist < 1e-3;
    return s;
}

namespace {

// Map 3d vector to 2d parameters
UV projectParam(const ParametricSurface& S, const UV& p, const pmath::Vec3& w) {
    pmath::Vec3 du = S.du(p.u, p.v), dv = S.dv(p.u, p.v);
    double a = du.dot(du), b = du.dot(dv), c = dv.dot(dv);
    double e = du.dot(w), f = dv.dot(w);
    double det = a * c - b * b;
    if (std::fabs(det) < 1e-12) return UV{0.0, 0.0};
    return UV{ (e * c - f * b) / det, (a * f - b * e) / det };
}

bool atBoundary(const ParametricSurface& S, const UV& p) {
    const double e = 1e-6;
    if (!S.wrapU() && (p.u <= e || p.u >= 1.0 - e)) return true;
    if (!S.wrapV() && (p.v <= e || p.v >= 1.0 - e)) return true;
    return false;
}

void foldSeed(const ParametricSurface& A, const ParametricSurface& B, Seed& s) {
    s.a.u = fold(s.a.u, A.wrapU()); s.a.v = fold(s.a.v, A.wrapV());
    s.b.u = fold(s.b.u, B.wrapU()); s.b.v = fold(s.b.v, B.wrapV());
}

bool corrector(const ParametricSurface& A, const ParametricSurface& B,
               const pmath::Vec3& Pprev, const pmath::Vec3& tan, double step, Seed& cur) {
    for (int k = 0; k < 12; ++k) {
        pmath::Vec3 Pa = A.eval(cur.a.u, cur.a.v);
        pmath::Vec3 F = Pa - B.eval(cur.b.u, cur.b.v);
        double R3 = (Pa - Pprev).dot(tan) - step;
        if (F.dot(F) + R3 * R3 < 1e-14) return true;

        pmath::Vec3 c0 = A.du(cur.a.u, cur.a.v);
        pmath::Vec3 c1 = A.dv(cur.a.u, cur.a.v);
        pmath::Vec3 c2 = B.du(cur.b.u, cur.b.v) * -1.0f;
        pmath::Vec3 c3 = B.dv(cur.b.u, cur.b.v) * -1.0f;

        pmath::Mat4 M;
        for (int r = 0; r < 3; ++r) {
            M.m[r][0] = c0.data[r]; M.m[r][1] = c1.data[r];
            M.m[r][2] = c2.data[r]; M.m[r][3] = c3.data[r];
        }
        M.m[3][0] = c0.dot(tan); M.m[3][1] = c1.dot(tan);
        M.m[3][2] = 0.0f;        M.m[3][3] = 0.0f;
        M.inverse();

        pmath::Vec4 d = M * pmath::Vec4(-F.x, -F.y, -F.z, -(float)R3);
        cur.a.u += d.x; cur.a.v += d.y; cur.b.u += d.z; cur.b.v += d.w;
        foldSeed(A, B, cur);
    }
    pmath::Vec3 Pa = A.eval(cur.a.u, cur.a.v);
    pmath::Vec3 F = Pa - B.eval(cur.b.u, cur.b.v);
    double R3 = (Pa - Pprev).dot(tan) - step;
    return F.dot(F) + R3 * R3 < 1e-10;
}

// March from seed
void marchDir(const ParametricSurface& A, const ParametricSurface& B,
              Seed start, double step, int dir, const pmath::Vec3& start3D,
              std::vector<pmath::Vec3>& pts, std::vector<UV>& pa,
              std::vector<UV>& pb, bool& closed) {
    const int maxSteps = 10000;
    Seed cur = start;
    for (int i = 0; i < maxSteps; ++i) {
        // Intersection tangent
        pmath::Vec3 nA = A.du(cur.a.u, cur.a.v).cross(A.dv(cur.a.u, cur.a.v));
        pmath::Vec3 nB = B.du(cur.b.u, cur.b.v).cross(B.dv(cur.b.u, cur.b.v));
        pmath::Vec3 tan = nA.cross(nB);
        float tl = tan.length();
        if (tl < 1e-9f) break;
        tan = tan * ((float)dir / tl);

        pmath::Vec3 Pprev = A.eval(cur.a.u, cur.a.v);

        Seed guess = cur;
        UV dA = projectParam(A, cur.a, tan * (float)step);
        UV dB = projectParam(B, cur.b, tan * (float)step);
        guess.a.u += dA.u; guess.a.v += dA.v;
        guess.b.u += dB.u; guess.b.v += dB.v;
        foldSeed(A, B, guess);

        if (!corrector(A, B, Pprev, tan, step, guess)) break;
        cur = guess;

        pmath::Vec3 Pnew = A.eval(cur.a.u, cur.a.v);
        pts.push_back(Pnew); pa.push_back(cur.a); pb.push_back(cur.b);

        if (i >= 2 && (Pnew - start3D).length() < step * 0.5f) { closed = true; break; }
        if (atBoundary(A, cur.a) || atBoundary(B, cur.b)) break;
    }
}

// Monte Carlo seed near a hint point
UV nearestParam(const ParametricSurface& S, const pmath::Vec3& target, int samples) {
    std::mt19937 rng(777);
    std::uniform_real_distribution<double> uni(0.0, 1.0);
    UV best{0.0, 0.0};
    double bd = 1e30;
    for (int i = 0; i < samples; ++i) {
        UV p{uni(rng), uni(rng)};
        double d = (S.eval(p.u, p.v) - target).length();
        if (d < bd) { bd = d; best = p; }
    }
    double radius = 0.05;
    for (int it = 0; it < 200; ++it) {
        UV p;
        p.u = fold(best.u + (uni(rng) * 2 - 1) * radius, S.wrapU());
        p.v = fold(best.v + (uni(rng) * 2 - 1) * radius, S.wrapV());
        double d = (S.eval(p.u, p.v) - target).length();
        if (d < bd) { bd = d; best = p; }
        else radius *= 0.99;
    }
    return best;
}

// March both directions from a refined seed
IntersectionResult traceFromSeed(const ParametricSurface& A, const ParametricSurface& B,
                                 Seed s, double step) {
    IntersectionResult res;
    if (!s.ok) return res;

    pmath::Vec3 start = A.eval(s.a.u, s.a.v);
    res.points.push_back(start);
    res.paramA.push_back(s.a);
    res.paramB.push_back(s.b);

    bool closed = false;
    marchDir(A, B, s, step, 1, start, res.points, res.paramA, res.paramB, closed);
    res.closed = closed;

    if (!closed) {
        // March the other way
        std::vector<pmath::Vec3> bpts;
        std::vector<UV> bpa, bpb;
        bool dummy = false;
        marchDir(A, B, s, step, -1, start, bpts, bpa, bpb, dummy);
        res.points.insert(res.points.begin(), bpts.rbegin(), bpts.rend());
        res.paramA.insert(res.paramA.begin(), bpa.rbegin(), bpa.rend());
        res.paramB.insert(res.paramB.begin(), bpb.rbegin(), bpb.rend());
    }

    res.ok = true;
    return res;
}

} // namespace

IntersectionResult findIntersection(const ParametricSurface& A, const ParametricSurface& B,
                                    bool sameSurface, int samples, double step) {
    Seed s = monteCarloSeed(A, B, sameSurface, samples);
    if (s.ok) s = refinePoint(A, B, s);
    return traceFromSeed(A, B, s, step);
}

IntersectionResult findIntersectionNear(const ParametricSurface& A, const ParametricSurface& B,
                                        const pmath::Vec3& hint, int samples, double step) {
    Seed s;
    s.a = nearestParam(A, hint, samples);
    s.b = nearestParam(B, hint, samples);
    s.ok = true;
    s = refinePoint(A, B, s);
    return traceFromSeed(A, B, s, step);
}

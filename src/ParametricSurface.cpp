#include "ParametricSurface.h"
#include "objects/SceneObject.h"
#include "objects/SurfaceObject.h"
#include "objects/TorusObject.h"
#include "objects/PointObject.h"
#include <cmath>

using objects::SceneObject;
using objects::SurfaceObject;
using objects::TorusObject;
using objects::ObjectType;

namespace {

const double TWO_PI = 6.283185307179586;

// Apply only the linear part
pmath::Vec3 linear(const pmath::Mat4& m, const pmath::Vec3& v) {
    return pmath::Vec3(
        m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z,
        m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z,
        m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z);
}

// Torus

class TorusSurface : public ParametricSurface {
public:
    explicit TorusSurface(TorusObject* t) : t_(t) {}

    pmath::Vec3 eval(double u, double v) const override {
        double a = u * TWO_PI, b = v * TWO_PI;
        double rr = t_->R + t_->r * std::cos(a);
        pmath::Vec3 p((float)(rr * std::cos(b)),
                      (float)(rr * std::sin(b)),
                      (float)(t_->r * std::sin(a)));
        return apply(p, true);
    }
    pmath::Vec3 du(double u, double v) const override {
        double a = u * TWO_PI, b = v * TWO_PI;
        double da = -t_->r * std::sin(a);
        pmath::Vec3 d((float)(da * std::cos(b)),
                      (float)(da * std::sin(b)),
                      (float)(t_->r * std::cos(a)));
        return apply(d * (float)TWO_PI, false);
    }
    pmath::Vec3 dv(double u, double v) const override {
        double a = u * TWO_PI, b = v * TWO_PI;
        double rr = t_->R + t_->r * std::cos(a);
        pmath::Vec3 d((float)(-rr * std::sin(b)),
                      (float)(rr * std::cos(b)),
                      0.0f);
        return apply(d * (float)TWO_PI, false);
    }
    bool wrapU() const override { return true; }
    bool wrapV() const override { return true; }

private:
    pmath::Vec3 apply(const pmath::Vec3& p, bool point) const {
        pmath::Vec3 r = linear(t_->transform, p);
        if (point) r = r + pmath::Vec3(t_->transform.m[0][3],
                                       t_->transform.m[1][3],
                                       t_->transform.m[2][3]);
        return r;
    }
    TorusObject* t_;
};

// Bezier C0/C2

// de Boor -> Bezier
const double W[16] = {
    1.0/6.0, 4.0/6.0, 1.0/6.0, 0.0,
    0.0,     4.0/6.0, 2.0/6.0, 0.0,
    0.0,     2.0/6.0, 4.0/6.0, 0.0,
    0.0,     1.0/6.0, 4.0/6.0, 1.0/6.0
};

void bernstein(double t, double* B) {
    double it = 1.0 - t;
    B[0] = it * it * it;
    B[1] = 3.0 * it * it * t;
    B[2] = 3.0 * it * t * t;
    B[3] = t * t * t;
}
void bernsteinDeriv(double t, double* B) {
    double it = 1.0 - t;
    B[0] = -3.0 * it * it;
    B[1] = 3.0 * it * (1.0 - 3.0 * t);
    B[2] = 3.0 * t * (2.0 - 3.0 * t);
    B[3] = 3.0 * t * t;
}

class BezierSurfaceEval : public ParametricSurface {
public:
    BezierSurfaceEval(SurfaceObject* s, bool c2) : s_(s), c2_(c2) {}

    pmath::Vec3 eval(double u, double v) const override { return sample(u, v, false, false); }
    pmath::Vec3 du(double u, double v) const override   { return sample(u, v, true,  false); }
    pmath::Vec3 dv(double u, double v) const override   { return sample(u, v, false, true);  }

    bool wrapU() const override {
        return s_->topology == SurfaceObject::Topology::Cylinder
            && s_->wrapAxis == SurfaceObject::WrapAxis::U;
    }
    bool wrapV() const override {
        return s_->topology == SurfaceObject::Topology::Cylinder
            && s_->wrapAxis == SurfaceObject::WrapAxis::V;
    }

private:
    pmath::Vec3 cp(int gu, int gv) const {
        auto p = s_->controlPointAt(gu, gv);
        if (!p) return pmath::Vec3();
        return pmath::Vec3(p->transform.m[0][3], p->transform.m[1][3], p->transform.m[2][3]);
    }

    // Local 4x4 Bezier net of the patch
    void patchNet(double u, double v, pmath::Vec3 net[4][4],
                  double& tu, double& tv, double& scaleU, double& scaleV) const {
        int pU = s_->patchesU < 1 ? 1 : s_->patchesU;
        int pV = s_->patchesV < 1 ? 1 : s_->patchesV;
        if (wrapU()) u -= std::floor(u);
        if (wrapV()) v -= std::floor(v);

        double fu = u * pU, fv = v * pV;
        int pi = (int)std::floor(fu); if (pi < 0) pi = 0; if (pi > pU - 1) pi = pU - 1;
        int pj = (int)std::floor(fv); if (pj < 0) pj = 0; if (pj > pV - 1) pj = pV - 1;
        tu = fu - pi; tv = fv - pj;
        scaleU = pU; scaleV = pV;

        // Control net for this patch 
        pmath::Vec3 raw[4][4];
        for (int b = 0; b < 4; ++b)
            for (int a = 0; a < 4; ++a) {
                int gu = c2_ ? pi + a : 3 * pi + a;
                int gv = c2_ ? pj + b : 3 * pj + b;
                raw[a][b] = cp(gu, gv);
            }

        if (!c2_) { // Bezier
            for (int a = 0; a < 4; ++a)
                for (int b = 0; b < 4; ++b) net[a][b] = raw[a][b];
            return;
        }
        // De Boor
        for (int ib = 0; ib < 4; ++ib) {
            for (int jb = 0; jb < 4; ++jb) {
                pmath::Vec3 acc;
                for (int j = 0; j < 4; ++j)
                    for (int i = 0; i < 4; ++i)
                        acc = acc + raw[i][j] * (float)(W[jb * 4 + j] * W[ib * 4 + i]);
                net[ib][jb] = acc;
            }
        }
    }

    pmath::Vec3 sample(double u, double v, bool dU, bool dV) const {
        pmath::Vec3 net[4][4];
        double tu, tv, scaleU, scaleV;
        patchNet(u, v, net, tu, tv, scaleU, scaleV);

        double Bu[4], Bv[4];
        if (dU) bernsteinDeriv(tu, Bu); else bernstein(tu, Bu);
        if (dV) bernsteinDeriv(tv, Bv); else bernstein(tv, Bv);

        pmath::Vec3 r;
        for (int a = 0; a < 4; ++a)
            for (int b = 0; b < 4; ++b)
                r = r + net[a][b] * (float)(Bu[a] * Bv[b]);

        if (dU) r = r * (float)scaleU;
        if (dV) r = r * (float)scaleV;
        return r;
    }

    SurfaceObject* s_;
    bool c2_;
};

} // namespace

std::unique_ptr<ParametricSurface> makeParametricSurface(SceneObject* obj) {
    if (!obj) return nullptr;
    switch (obj->getType()) {
    case ObjectType::Torus:
        return std::make_unique<TorusSurface>(static_cast<TorusObject*>(obj));
    case ObjectType::BezierSurfaceC0:
        return std::make_unique<BezierSurfaceEval>(static_cast<SurfaceObject*>(obj), false);
    case ObjectType::BezierSurfaceC2:
        return std::make_unique<BezierSurfaceEval>(static_cast<SurfaceObject*>(obj), true);
    default:
        return nullptr;
    }
}

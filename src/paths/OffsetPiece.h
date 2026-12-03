#pragma once
#include "ParametricSurface.h"

namespace paths {

// kawalek powierzchni srodka kulki toczacej sie po wypuklym placie C0:
// scianka (plat Beziera) odsunieta o r albo rurka o promieniu r wokol ostrej krawedzi
class OffsetPiece : public ParametricSurface {
public:
    enum Kind { Face, EdgeU, EdgeV }; // EdgeU: krawedz wzdluz u (v = v0), EdgeV: krawedz wzdluz v (u = u0)
    OffsetPiece(const ParametricSurface& s, double sgn, double r, Kind kind, double u0, double u1, double v0, double v1)
        : s(s), sgn(sgn), r(r), kind(kind), u0(u0), u1(u1), v0(v0), v1(v1) {}

    pmath::Vec3 eval(double a, double b) const override;
    // pochodne roznica dwoch bliskich punktow (na brzegu jednostronnie)
    pmath::Vec3 du(double a, double b) const override;
    pmath::Vec3 dv(double a, double b) const override;
    bool wrapU() const override { return false; }
    bool wrapV() const override { return false; }

private:
    pmath::Vec3 normal(double u, double v) const { return s.du(u, v).cross(s.dv(u, v)).normalize() * (float)sgn; }
    const ParametricSurface& s;
    double sgn, r;
    Kind kind;
    double u0, u1, v0, v1;
    static constexpr double h = 1e-3;    // krok pochodnej
    static constexpr double side = 1e-5; // tuz obok krawedzi - normalna sasiedniej scianki
};

} // namespace paths

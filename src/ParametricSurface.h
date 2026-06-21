#pragma once
#include <memory>
#include "core/pmath/pmath.h"

namespace objects { class SceneObject; }

// Parameter point on a surface, normalized [0,1]
struct UV { double u = 0.0, v = 0.0; };

class ParametricSurface {
public:
    virtual ~ParametricSurface() = default;

    virtual pmath::Vec3 eval(double u, double v) const = 0;
    virtual pmath::Vec3 du(double u, double v) const = 0;
    virtual pmath::Vec3 dv(double u, double v) const = 0;

    virtual bool wrapU() const = 0;
    virtual bool wrapV() const = 0;
};

std::unique_ptr<ParametricSurface> makeParametricSurface(objects::SceneObject* obj);

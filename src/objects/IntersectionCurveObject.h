#pragma once
#include "SceneObject.h"
#include "../ParametricSurface.h"
#include <vector>

namespace objects {

// Curve formed by the intersection of two surfaces. 
class IntersectionCurveObject : public SceneObject {
public:
    uint32_t surfaceAId = 0;
    uint32_t surfaceBId = 0;
    bool closed = false;
    std::vector<pmath::Vec3> points;   // polyline (scene space)
    std::vector<UV> paramA, paramB;    // parameters on surface A / B

    IntersectionCurveObject(uint32_t id, std::string name);
    ~IntersectionCurveObject() override = default;

    ObjectType getType() const override { return ObjectType::IntersectionCurve; }
    void updateGPUBuffers() override;
    void render(const RenderContext& ctx) override;
    float getPickRadius() const override { return 0.5f; }
};

} // namespace objects

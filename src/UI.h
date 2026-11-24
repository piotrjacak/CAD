#pragma once

#include "Scene.h"
#include "InputHandler.h"
#include "StereoParams.h"
#include <string>

struct UIResult {
    bool screenCursorChanged = false;
};

class UI {
public:
    UIResult render(Scene& scene,
                    float& cursorX, float& cursorY, float& cursorZ,
                    float& screenCursorX, float& screenCursorY,
                    PivotType& pivot, RotationAxis& rotAxis,
                    float default_R, float default_r, int default_meshAcc,
                    int displayW, int displayH,
                    StereoParams& stereo);

private:
    int   newSurfaceC0_patchesU  = 1;
    int   newSurfaceC0_patchesV  = 1;
    int   newSurfaceC0_topology  = 0;   // 0 = Plane, 1 = Cylinder
    float newSurfaceC0_width     = 5.0f;
    float newSurfaceC0_height    = 5.0f;
    float newSurfaceC0_radius    = 2.0f;
    float newSurfaceC0_cylHeight = 5.0f;

    int   newSurfaceC2_patchesU  = 1;
    int   newSurfaceC2_patchesV  = 1;
    int   newSurfaceC2_topology  = 0;
    float newSurfaceC2_width     = 5.0f;
    float newSurfaceC2_height    = 5.0f;
    float newSurfaceC2_radius    = 2.0f;
    float newSurfaceC2_cylHeight = 5.0f;

    float intersectionStep    = 0.1f;
    int   intersectionSamples = 20000;
    bool  intersectionUseCursor = false;
    int   intersectionSplinePoints = 30; // target points when converting to a spline

    std::string pathsLog; // komunikat po generowaniu ścieżek
};

#include <glad/glad.h>
#include "UI.h"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"
#include "objects/CurveObject.h"
#include "objects/PointObject.h"
#include "objects/TorusObject.h"
#include "objects/BezierCurveC0.h"
#include "objects/BezierCurveC2.h"
#include "objects/InterpolatingCurveC2.h"
#include "objects/BezierSurfaceC0.h"
#include "objects/BezierSurfaceC2.h"
#include "objects/SurfaceObject.h"
#include "objects/GregoryFillSurface.h"
#include "objects/IntersectionCurveObject.h"
#include "ParametricSurface.h"
#include "Intersection.h"
#include "Trim.h"
#include "SceneIO.h"
#include "FileDialog.h"
#include "paths/PathGenerator.h"
#include <memory>
#include <string>
#include <vector>
#include <cmath>

UIResult UI::render(Scene& scene,
                    float& cursorX, float& cursorY, float& cursorZ,
                    float& screenCursorX, float& screenCursorY,
                    PivotType& pivot, RotationAxis& rotAxis,
                    float default_R, float default_r, int default_meshAcc,
                    int displayW, int displayH,
                    StereoParams& stereo)
{
    UIResult result;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    float panel_width = 600.0f;
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panel_width, (float)displayH), ImGuiCond_Always);
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;

    objects::TorusObject*             selectedTorus    = nullptr;
    objects::BezierCurveC0*           selectedBezierC0 = nullptr;
    objects::BezierCurveC2*           selectedBezierC2 = nullptr;
    objects::InterpolatingCurveC2*    selectedInterpC2 = nullptr;
    objects::SurfaceObject*           selectedSurface  = nullptr;
    objects::GregoryFillSurface*      selectedGregory  = nullptr;
    objects::IntersectionCurveObject* selectedIntersection = nullptr;
    float currentR = default_R, current_r = default_r;
    int currentMeshAcc = default_meshAcc;

    for (auto& [id, obj] : scene.objects) {
        if (!obj->isSelected) continue;
        if (!selectedTorus)    selectedTorus    = dynamic_cast<objects::TorusObject*>(obj.get());
        if (!selectedBezierC0) selectedBezierC0 = dynamic_cast<objects::BezierCurveC0*>(obj.get());
        if (!selectedBezierC2) selectedBezierC2 = dynamic_cast<objects::BezierCurveC2*>(obj.get());
        if (!selectedInterpC2) selectedInterpC2 = dynamic_cast<objects::InterpolatingCurveC2*>(obj.get());
        if (!selectedGregory)  selectedGregory  = dynamic_cast<objects::GregoryFillSurface*>(obj.get());
        if (!selectedIntersection) selectedIntersection = dynamic_cast<objects::IntersectionCurveObject*>(obj.get());
        if (!selectedSurface && obj->getType() != objects::ObjectType::GregoryFill)
            selectedSurface = dynamic_cast<objects::SurfaceObject*>(obj.get());
    }
    if (selectedTorus) {
        currentR = selectedTorus->R;
        current_r = selectedTorus->r;
        currentMeshAcc = selectedTorus->meshAcc;
    }

    ImGui::Begin("Options", nullptr, window_flags);

    // Scene file
    if (ImGui::Button("Save Scene")) {
        std::string path = filedialog::saveFile();
        if (!path.empty()) sceneio::save(scene, path);
    }
    ImGui::SameLine();
    if (ImGui::Button("Load Scene")) {
        std::string path = filedialog::openFile();
        if (!path.empty() && sceneio::load(scene, path))
            for (auto& [id, obj] : scene.objects) obj->needsUpdate = true;
    }
    ImGui::Separator();

    // Torus parameters
    if (selectedTorus) {
        ImGui::Text("Selected Torus Parameters");
        bool paramsChanged = false;
        if (ImGui::SliderFloat("R", &currentR, 0.3f, 2.0f)) paramsChanged = true;
        if (ImGui::SliderFloat("r", &current_r, 0.1f, 1.0f)) paramsChanged = true;
        if (ImGui::SliderInt("m", &currentMeshAcc, 6, 128)) paramsChanged = true;
        if (paramsChanged) {
            selectedTorus->R = currentR;
            selectedTorus->r = current_r;
            selectedTorus->meshAcc = currentMeshAcc;
            selectedTorus->needsUpdate = true;
        }
    }
    else ImGui::TextDisabled("Select a Torus to edit parameters.");

    // Bezier C0
    ImGui::Separator();
    if (selectedBezierC0) {
        ImGui::Text("Selected Bezier Curve C0 Options");
        if (ImGui::Checkbox("Show polyline", &selectedBezierC0->showPolyline)) {}
        if (ImGui::Button("Add selected point to curve")) {
            for (auto& [id, obj] : scene.objects)
                if (obj->isSelected && obj->getType() == objects::ObjectType::Point)
                    if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(obj))
                        selectedBezierC0->addControlPoint(pt);
        }
        ImGui::Text("Control Points:");
        ImGui::BeginChild("BezierControlPoints", ImVec2(0, 150), true);
        for (size_t i = 0; i < selectedBezierC0->controlPoints.size(); ++i) {
            auto pt = selectedBezierC0->controlPoints[i].lock();
            if (!pt) continue;
            ImGui::PushID(static_cast<int>(pt->id));
            ImGui::Text("%s (ID: %u)", pt->name.c_str(), pt->id);
            ImGui::SameLine(ImGui::GetWindowWidth() - 70);
            if (ImGui::Button("Remove")) {
                selectedBezierC0->removeControlPoint(pt->id);
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    else ImGui::TextDisabled("Select a Bezier Curve C0 to edit options.");

    // Bezier C2
    ImGui::Separator();
    if (selectedBezierC2) {
        ImGui::Text("Selected Bezier Curve C2 Options");
        if (ImGui::Checkbox("Show polyline", &selectedBezierC2->showPolyline)) {}
        int basis = selectedBezierC2->isBsplineBasis ? 0 : 1;
        ImGui::Text("Curve Basis:");
        if (ImGui::RadioButton("B-spline", &basis, 0))  { selectedBezierC2->isBsplineBasis = true;  selectedBezierC2->needsUpdate = true; }
        ImGui::SameLine();
        if (ImGui::RadioButton("Bernstein", &basis, 1)) { selectedBezierC2->isBsplineBasis = false; selectedBezierC2->needsUpdate = true; }
        if (ImGui::Button("Add selected point to curve##C2")) {
            for (auto& [id, obj] : scene.objects)
                if (obj->isSelected && obj->getType() == objects::ObjectType::Point)
                    if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(obj))
                        selectedBezierC2->addControlPoint(pt);
        }
        ImGui::Text("Control Points:");
        ImGui::BeginChild("BezierC2ControlPoints", ImVec2(0, 150), true);
        for (size_t i = 0; i < selectedBezierC2->controlPoints.size(); ++i) {
            auto pt = selectedBezierC2->controlPoints[i].lock();
            if (!pt) continue;
            ImGui::PushID(static_cast<int>(pt->id));
            ImGui::Text("%s (ID: %u)", pt->name.c_str(), pt->id);
            ImGui::SameLine(ImGui::GetWindowWidth() - 70);
            if (ImGui::Button("Remove")) {
                selectedBezierC2->removeControlPoint(pt->id);
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    else ImGui::TextDisabled("Select a Bezier Curve C2 to edit options.");

    // Interpolating C2
    ImGui::Separator();
    if (selectedInterpC2) {
        ImGui::Text("Selected Interpolating Curve C2 Options");
        if (ImGui::Checkbox("Show polyline", &selectedInterpC2->showPolyline)) {}
        if (ImGui::Button("Add selected point to curve##IC2")) {
            for (auto& [id, obj] : scene.objects)
                if (obj->isSelected && obj->getType() == objects::ObjectType::Point)
                    if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(obj))
                        selectedInterpC2->addControlPoint(pt);
        }
        ImGui::Text("Interpolation Points:");
        ImGui::BeginChild("InterpC2Points", ImVec2(0, 150), true);
        for (size_t i = 0; i < selectedInterpC2->controlPoints.size(); ++i) {
            auto pt = selectedInterpC2->controlPoints[i].lock();
            if (!pt) continue;
            ImGui::PushID(static_cast<int>(pt->id));
            ImGui::Text("%s (ID: %u)", pt->name.c_str(), pt->id);
            ImGui::SameLine(ImGui::GetWindowWidth() - 70);
            if (ImGui::Button("Remove")) {
                selectedInterpC2->removeControlPoint(pt->id);
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
    }
    else ImGui::TextDisabled("Select an Interpolating Curve C2 to edit options.");

    // Bezier Surface (C0 / C2)
    ImGui::Separator();
    if (selectedSurface) {
        const char* typeStr =
            (selectedSurface->getType() == objects::ObjectType::BezierSurfaceC0) ? "C0" : "C2";
        ImGui::Text("Selected Bezier Surface %s Options", typeStr);
        const char* topoName =
            (selectedSurface->topology == objects::SurfaceObject::Topology::Plane)
                ? "Plane" : "Cylinder";
        ImGui::Text("Topology: %s",  topoName);
        ImGui::Text("Patches U: %d", selectedSurface->patchesU);
        ImGui::Text("Patches V: %d", selectedSurface->patchesV);
        ImGui::SliderInt("Tessellation",     &selectedSurface->tessLevel, 1, 64);
        ImGui::Checkbox ("Show control mesh", &selectedSurface->showControlMesh);
    }
    else ImGui::TextDisabled("Select a Bezier Surface to edit options.");

    // Gregory fill
    ImGui::Separator();
    if (selectedGregory) {
        ImGui::Text("Selected Gregory Fill Options");
        ImGui::SliderInt("Subdivisions##greg",  &selectedGregory->tessLevel, 1, 64);
        ImGui::Checkbox ("Show continuity vectors##greg", &selectedGregory->showContinuityVectors);
    }
    else ImGui::TextDisabled("Select a Gregory Fill to edit options.");

    // Intersection curve
    ImGui::Separator();
    if (selectedIntersection) {
        ImGui::Text("Selected Intersection Curve Options");
        ImGui::Text("Points: %d%s", (int)selectedIntersection->points.size(),
                    selectedIntersection->closed ? " (closed)" : "");
        ImGui::InputInt("Spline points", &intersectionSplinePoints);
        if (intersectionSplinePoints < 2) intersectionSplinePoints = 2;
        if (ImGui::Button("Convert to interpolating spline")) {
            const auto& P = selectedIntersection->points;
            int n = (int)P.size();
            if (n >= 2) {
                int stride = n / intersectionSplinePoints;
                if (stride < 1) stride = 1;
                std::vector<pmath::Vec3> chosen;
                for (int i = 0; i < n; i += stride) chosen.push_back(P[i]);
                if ((n - 1) % stride != 0) chosen.push_back(P[n - 1]);
                if (selectedIntersection->closed) chosen.push_back(P[0]); // close the loop

                auto curve = std::make_shared<objects::InterpolatingCurveC2>(
                    scene.nextId++,
                    "Interp C2 " + std::to_string(scene.interpC2Counter++));
                for (const auto& p : chosen) {
                    auto pt = std::make_shared<objects::PointObject>(
                        scene.nextId++,
                        "Point " + std::to_string(scene.pointCounter++));
                    pt->transform.shift(p.x, p.y, p.z);
                    scene.objects[pt->id] = pt;
                    curve->addControlPoint(pt);
                }
                scene.objects[curve->id] = curve;
                scene.objects.erase(selectedIntersection->id); // replace source curve
                selectedIntersection = nullptr;
            }
        }
    }
    else ImGui::TextDisabled("Select an Intersection Curve to edit options.");

    // Trimming
    ImGui::Separator();
    {
        objects::SceneObject* surfObj = nullptr;
        objects::TrimState*   trim    = nullptr;
        if (selectedSurface)    { surfObj = selectedSurface; trim = &selectedSurface->trim; }
        else if (selectedTorus) { surfObj = selectedTorus;   trim = &selectedTorus->trim; }

        // All selected intersection curves that touch this surface (a plane x torus
        // can produce several components that together bound the trimmed region).
        std::vector<objects::IntersectionCurveObject*> curves;
        if (surfObj)
            for (auto& [id, obj] : scene.objects)
                if (obj->isSelected)
                    if (auto ic = dynamic_cast<objects::IntersectionCurveObject*>(obj.get()))
                        if (ic->surfaceAId == surfObj->id || ic->surfaceBId == surfObj->id)
                            curves.push_back(ic);

        if (!curves.empty()) {
            ImGui::Text("Trimming (%d curve(s))", (int)curves.size());

            // (Re)build the visibility mask for the chosen side: 255 = kept.
            auto rebuild = [&]() {
                auto ps = makeParametricSurface(surfObj);
                std::vector<TrimCurve> tc;
                for (auto* ic : curves) {
                    const std::vector<UV>& param =
                        (ic->surfaceAId == surfObj->id) ? ic->paramA : ic->paramB;
                    tc.push_back({ &param, ic->closed });
                }
                std::vector<uint8_t> mask = buildTrimMask(tc, ps->wrapU(), ps->wrapV(), 256);
                if (trim->side == 0) for (auto& m : mask) m = 255 - m; // keep region 0
                if (trim->tex == 0) glGenTextures(1, &trim->tex);
                glBindTexture(GL_TEXTURE_2D, trim->tex);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, mask.data());
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glBindTexture(GL_TEXTURE_2D, 0);
            };

            if (ImGui::Button(trim->enabled ? "Rebuild trim" : "Enable trim")) {
                trim->enabled = true;
                trim->curveId = curves.front()->id;
                rebuild();
            }
            if (trim->enabled) {
                ImGui::SameLine();
                if (ImGui::Button("Disable trim")) trim->enabled = false;
                if (ImGui::RadioButton("Side A##trim", &trim->side, 0)) rebuild();
                ImGui::SameLine();
                if (ImGui::RadioButton("Side B##trim", &trim->side, 1)) rebuild();
            }
        } else {
            ImGui::TextDisabled("Select a surface and its intersection curve to trim.");
        }
    }

    // Cursor position
    ImGui::Separator();
    ImGui::Text("Cursor position");
    ImGui::DragFloat("Scene X", &cursorX, 0.01f);
    ImGui::DragFloat("Scene Y", &cursorY, 0.01f);
    ImGui::DragFloat("Scene Z", &cursorZ, 0.01f);
    if (ImGui::DragFloat("Screen X", &screenCursorX, 1.0f)) result.screenCursorChanged = true;
    if (ImGui::DragFloat("Screen Y", &screenCursorY, 1.0f)) result.screenCursorChanged = true;

    // Add objects
    ImGui::Separator();
    ImGui::Text("Add objects");
    if (ImGui::Button("Add Torus")) {
        auto obj = std::make_shared<objects::TorusObject>(
            scene.nextId++,
            "Torus " + std::to_string(scene.torusCounter++),
            default_R, default_r, default_meshAcc);
        obj->transform.shift(cursorX, cursorY, cursorZ);
        scene.objects[obj->id] = obj;
    }
    ImGui::SameLine();
    if (ImGui::Button("Add point")) {
        auto obj = std::make_shared<objects::PointObject>(
            scene.nextId++,
            "Point " + std::to_string(scene.pointCounter++));
        obj->transform.shift(cursorX, cursorY, cursorZ);
        for (auto& [id, curve] : scene.objects)
            if (curve->isSelected)
                if (auto* c = dynamic_cast<objects::CurveObject*>(curve.get()))
                    c->addControlPoint(obj);
        scene.objects[obj->id] = obj;
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Bezier Curve C0")) {
        auto obj = std::make_shared<objects::BezierCurveC0>(
            scene.nextId++,
            "Bezier C0 " + std::to_string(scene.bezierC0Counter++));
        for (auto& [id, other] : scene.objects)
            if (other->isSelected && other->getType() == objects::ObjectType::Point)
                if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(other))
                    obj->addControlPoint(pt);
        scene.objects[obj->id] = obj;
    }
    if (ImGui::Button("Add Bezier Curve C2")) {
        auto obj = std::make_shared<objects::BezierCurveC2>(
            scene.nextId++,
            "Bezier C2 " + std::to_string(scene.bezierC2Counter++));
        for (auto& [id, other] : scene.objects)
            if (other->isSelected && other->getType() == objects::ObjectType::Point)
                if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(other))
                    obj->addControlPoint(pt);
        scene.objects[obj->id] = obj;
    }
    ImGui::SameLine();
    if (ImGui::Button("Add Interpolating C2")) {
        auto obj = std::make_shared<objects::InterpolatingCurveC2>(
            scene.nextId++,
            "Interp C2 " + std::to_string(scene.interpC2Counter++));
        for (auto& [id, other] : scene.objects)
            if (other->isSelected && other->getType() == objects::ObjectType::Point)
                if (auto pt = std::dynamic_pointer_cast<objects::PointObject>(other))
                    obj->addControlPoint(pt);
        scene.objects[obj->id] = obj;
    }
    if (ImGui::Button("Add Bezier Surface C0")) {
        ImGui::OpenPopup("New Bezier Surface C0");
    }
    if (ImGui::BeginPopupModal("New Bezier Surface C0", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::RadioButton("Plane",    &newSurfaceC0_topology, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Cylinder", &newSurfaceC0_topology, 1);
        ImGui::Separator();

        ImGui::InputInt("Patches U", &newSurfaceC0_patchesU);
        if (newSurfaceC0_patchesU < 1) newSurfaceC0_patchesU = 1;
        ImGui::InputInt("Patches V", &newSurfaceC0_patchesV);
        if (newSurfaceC0_patchesV < 1) newSurfaceC0_patchesV = 1;

        if (newSurfaceC0_topology == 0) {
            ImGui::InputFloat("Width",  &newSurfaceC0_width);
            ImGui::InputFloat("Height", &newSurfaceC0_height);
        } else {
            ImGui::InputFloat("Radius", &newSurfaceC0_radius);
            ImGui::InputFloat("Height", &newSurfaceC0_cylHeight);
        }

        ImGui::Separator();
        if (ImGui::Button("Accept")) {
            if (newSurfaceC0_topology == 0) {
                objects::BezierSurfaceC0::createPlane(
                    scene,
                    newSurfaceC0_patchesU, newSurfaceC0_patchesV,
                    newSurfaceC0_width,    newSurfaceC0_height,
                    pmath::Vec3(cursorX, cursorY, cursorZ));
            } else {
                objects::BezierSurfaceC0::createCylinder(
                    scene,
                    newSurfaceC0_patchesU, newSurfaceC0_patchesV,
                    newSurfaceC0_radius,   newSurfaceC0_cylHeight,
                    pmath::Vec3(cursorX, cursorY, cursorZ));
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("Add Bezier Surface C2")) {
        ImGui::OpenPopup("New Bezier Surface C2");
    }
    if (ImGui::BeginPopupModal("New Bezier Surface C2", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::RadioButton("Plane##C2",    &newSurfaceC2_topology, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Cylinder##C2", &newSurfaceC2_topology, 1);
        ImGui::Separator();

        ImGui::InputInt("Patches U##C2", &newSurfaceC2_patchesU);
        if (newSurfaceC2_patchesU < 1) newSurfaceC2_patchesU = 1;
        ImGui::InputInt("Patches V##C2", &newSurfaceC2_patchesV);
        if (newSurfaceC2_patchesV < 1) newSurfaceC2_patchesV = 1;

        if (newSurfaceC2_topology == 0) {
            ImGui::InputFloat("Width##C2",  &newSurfaceC2_width);
            ImGui::InputFloat("Height##C2", &newSurfaceC2_height);
        } else {
            ImGui::InputFloat("Radius##C2",     &newSurfaceC2_radius);
            ImGui::InputFloat("Height##C2-cyl", &newSurfaceC2_cylHeight);
        }

        ImGui::Separator();
        if (ImGui::Button("Accept##C2")) {
            if (newSurfaceC2_topology == 0) {
                objects::BezierSurfaceC2::createPlane(
                    scene,
                    newSurfaceC2_patchesU, newSurfaceC2_patchesV,
                    newSurfaceC2_width,    newSurfaceC2_height,
                    pmath::Vec3(cursorX, cursorY, cursorZ));
            } else {
                objects::BezierSurfaceC2::createCylinder(
                    scene,
                    newSurfaceC2_patchesU, newSurfaceC2_patchesV,
                    newSurfaceC2_radius,   newSurfaceC2_cylHeight,
                    pmath::Vec3(cursorX, cursorY, cursorZ));
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel##C2")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // Fill a 3-sided hole
    if (ImGui::Button("Fill hole (Gregory)")) {
        objects::GregoryFillSurface::createFromSelection(scene);
    }

    // Surface intersection
    ImGui::Separator();
    {
        std::vector<objects::SceneObject*> selSurfaces;
        for (auto& [id, obj] : scene.objects) {
            if (!obj->isSelected) continue;
            objects::ObjectType t = obj->getType();
            if (t == objects::ObjectType::Torus ||
                t == objects::ObjectType::BezierSurfaceC0 ||
                t == objects::ObjectType::BezierSurfaceC2)
                selSurfaces.push_back(obj.get());
        }
        if (selSurfaces.size() == 1 || selSurfaces.size() == 2) {
            ImGui::SliderFloat("Precision (step)", &intersectionStep, 0.005f, 0.5f, "%.3f");
            ImGui::InputInt("Monte Carlo", &intersectionSamples);
            if (intersectionSamples < 100) intersectionSamples = 100;
            ImGui::Checkbox("Use 3D cursor as start hint", &intersectionUseCursor);
            if (ImGui::Button("Find intersection")) {
                objects::SceneObject* a = selSurfaces[0];
                objects::SceneObject* b = selSurfaces.size() == 2 ? selSurfaces[1] : selSurfaces[0];
                auto sa = makeParametricSurface(a);
                auto sb = makeParametricSurface(b);
                if (sa && sb) {
                    IntersectionResult r = intersectionUseCursor
                        ? findIntersectionNear(*sa, *sb, pmath::Vec3(cursorX, cursorY, cursorZ),
                                               intersectionSamples, intersectionStep)
                        : findIntersection(*sa, *sb, a == b, intersectionSamples, intersectionStep);
                    if (r.ok && r.points.size() >= 2) {
                        auto obj = std::make_shared<objects::IntersectionCurveObject>(
                            scene.nextId++,
                            "Intersection curve " + std::to_string(scene.intersectionCounter++));
                        obj->surfaceAId = a->id;
                        obj->surfaceBId = b->id;
                        obj->closed = r.closed;
                        obj->points = std::move(r.points);
                        obj->paramA = std::move(r.paramA);
                        obj->paramB = std::move(r.paramB);
                        scene.objects[obj->id] = obj;
                    }
                }
            }
        } else {
            ImGui::TextDisabled("Select 1 (self) or 2 surfaces to intersect.");
        }
    }

    // Point operations
    ImGui::Separator();
    {
        std::vector<uint32_t> selectedPointIds;
        for (auto& [id, obj] : scene.objects)
            if (obj->isSelected && obj->getType() == objects::ObjectType::Point)
                selectedPointIds.push_back(id);
        if (selectedPointIds.size() == 2) {
            if (ImGui::Button("Collapse points"))
                scene.collapsePoints(selectedPointIds[0], selectedPointIds[1]);
        } else {
            ImGui::TextDisabled("Select exactly 2 points to collapse.");
        }
    }

    // Object list
    ImGui::Separator();
    ImGui::Text("List of scene objects");
    if (ImGui::Button("Delete selected")) {
        scene.deleteSelected();
        selectedIntersection = nullptr;
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete All")) {
        scene.clear();
        selectedIntersection = nullptr;
    }
    ImGui::BeginChild("ObjectList", ImVec2(0, 200), true);
    for (auto& [id, obj] : scene.objects) {
        ImGui::PushID(static_cast<int>(id));
        ImGui::Checkbox("##sel", &obj->isSelected);
        ImGui::SameLine();
        char nameBuf[64];
        strncpy_s(nameBuf, obj->name.c_str(), sizeof(nameBuf));
        nameBuf[sizeof(nameBuf) - 1] = '\0';
        ImGui::InputText("##Name", nameBuf, sizeof(nameBuf));
        if (ImGui::IsItemDeactivatedAfterEdit()) {
            std::string newName(nameBuf);
            bool nameExists = false;
            for (auto& [otherId, otherObj] : scene.objects)
                if (otherId != id && otherObj->name == newName) { nameExists = true; break; }
            if (!nameExists && !newName.empty())
                obj->name = newName;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();

    // Transform settings
    ImGui::Separator();
    ImGui::Text("Transform Pivot Point");
    int pivotInt = (int)pivot;
    ImGui::RadioButton("Local", &pivotInt, 0); ImGui::SameLine();
    ImGui::RadioButton("Median", &pivotInt, 1); ImGui::SameLine();
    ImGui::RadioButton("Cursor", &pivotInt, 2);
    pivot = (PivotType)pivotInt;

    ImGui::Text("Objects Rotation Axis");
    int rotAxisInt = (int)rotAxis;
    ImGui::RadioButton("Free (XY)", &rotAxisInt, 0); ImGui::SameLine();
    ImGui::RadioButton("X", &rotAxisInt, 1); ImGui::SameLine();
    ImGui::RadioButton("Y", &rotAxisInt, 2); ImGui::SameLine();
    ImGui::RadioButton("Z", &rotAxisInt, 3);
    rotAxis = (RotationAxis)rotAxisInt;

    // Stereo
    ImGui::Separator();
    ImGui::Text("Stereoscopic Rendering");
    ImGui::Checkbox("Enable Anaglyph", &stereo.enabled);
    if (stereo.enabled) {
        ImGui::SliderFloat("Eye Separation",      &stereo.eyeSep,      0.001f, 0.5f);
        ImGui::SliderFloat("Convergence Distance", &stereo.convergence, 0.5f,  20.0f);
    }

    // Ścieżki frezowania (zapis do cad/CAD/paths)
    ImGui::Separator();
    if (ImGui::Button("Generuj sciezki"))
        pathsLog = paths::generatePaths(scene);
    ImGui::TextUnformatted(pathsLog.c_str());

    ImGui::End();

    // Parameter-space view of the selected intersection curve.
    if (selectedIntersection) {
        auto trimTexOf = [&](uint32_t sid) -> unsigned int {
            auto o = scene.findById(sid);
            if (!o) return 0;
            if (auto s = dynamic_cast<objects::SurfaceObject*>(o.get())) return s->trim.enabled ? s->trim.tex : 0;
            if (auto t = dynamic_cast<objects::TorusObject*>(o.get()))   return t->trim.enabled ? t->trim.tex : 0;
            return 0;
        };
        ImGui::Begin("Intersection parameter space");
        auto drawPlot = [&](const char* label, const std::vector<UV>& pts, bool closed, unsigned int tex) {
            ImGui::Text("%s", label);
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 o = ImGui::GetCursorScreenPos();
            const float sz = 256.0f;
            const ImU32 border = IM_COL32(120, 120, 120, 255);
            const ImU32 col    = IM_COL32(255, 160, 40, 255);
            if (tex)
                dl->AddImage((ImTextureID)(intptr_t)tex, o, ImVec2(o.x + sz, o.y + sz),
                             ImVec2(0, 1), ImVec2(1, 0));
            dl->AddRect(o, ImVec2(o.x + sz, o.y + sz), border);
            auto pt = [&](const UV& q) {
                return ImVec2(o.x + (float)q.u * sz, o.y + (1.0f - (float)q.v) * sz);
            };
            auto seam = [&](const UV& p, const UV& q) { // wrap
                return std::fabs(p.u - q.u) > 0.5 || std::fabs(p.v - q.v) > 0.5;
            };
            for (size_t i = 1; i < pts.size(); ++i)
                if (!seam(pts[i - 1], pts[i]))
                    dl->AddLine(pt(pts[i - 1]), pt(pts[i]), col, 1.5f);
            if (closed && pts.size() > 1 && !seam(pts.back(), pts.front()))
                dl->AddLine(pt(pts.back()), pt(pts.front()), col, 1.5f);
            ImGui::Dummy(ImVec2(sz, sz));
        };
        drawPlot("Surface A", selectedIntersection->paramA, selectedIntersection->closed,
                 trimTexOf(selectedIntersection->surfaceAId));
        drawPlot("Surface B", selectedIntersection->paramB, selectedIntersection->closed,
                 trimTexOf(selectedIntersection->surfaceBId));
        ImGui::End();
    }

    ImGui::Render();

    return result;
}

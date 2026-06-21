#include "IntersectionCurveObject.h"
#include <glad/glad.h>
#include "../shader.h"

namespace objects {

IntersectionCurveObject::IntersectionCurveObject(uint32_t id, std::string name)
    : SceneObject(id, std::move(name)) {}

void IntersectionCurveObject::updateGPUBuffers() {
    if (points.empty()) { needsUpdate = false; return; }

    if (VAO == 0) {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
    }

    std::vector<float> vbo;
    vbo.reserve(points.size() * 3);
    for (const auto& p : points) { vbo.push_back(p.x); vbo.push_back(p.y); vbo.push_back(p.z); }

    std::vector<unsigned int> idx;
    idx.reserve(points.size() + 1);
    for (size_t i = 0; i < points.size(); ++i) idx.push_back((unsigned int)i);
    if (closed) idx.push_back(0); // close the loop

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vbo.size() * sizeof(float), vbo.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    indexCount = (int)idx.size();
    needsUpdate = false;
}

void IntersectionCurveObject::render(const RenderContext& ctx) {
    if (VAO == 0 || indexCount == 0 || !ctx.shaderProgram) return;

    ctx.shaderProgram->use();
    ctx.shaderProgram->setMat4("model", ctx.sceneModel);
    ctx.shaderProgram->setMat4("view", ctx.view);
    ctx.shaderProgram->setMat4("projection", ctx.projection);
    if (isSelected) ctx.shaderProgram->setVec3("uColor", 1.0f, 0.9f, 0.3f);
    else            ctx.shaderProgram->setVec3("uColor", 1.0f, 0.5f, 0.0f);

    glBindVertexArray(VAO);
    glDrawElements(GL_LINE_STRIP, indexCount, GL_UNSIGNED_INT, 0);
    glPointSize(6.0f);
    glDrawElements(GL_POINTS, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

} // namespace objects

#include "rendering/Renderer.h"
#include <algorithm>
#include <string>
#include <vector>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include "rendering/Mesh.h"
#include "rendering/Texture.h"
#include "scene/Camera.h"
#include "scene/Frustum.h"
#include "scene/Model.h"
#include "scene/Scene.h"

namespace {
constexpr int MaxLights = ShadowMap::MaxLights;
std::shared_ptr<Mesh> coneMesh() {
    std::vector<Vertex> v{{{0, 0, 0}, {0, 0, -1}, {.5f, 0}}};
    std::vector<std::uint32_t> i;
    for (int s = 0; s < 32; ++s) {
        float a = glm::two_pi<float>() * s / 32;
        glm::vec3 p(glm::cos(a), glm::sin(a), 1);
        v.push_back({p, glm::normalize(glm::vec3(p.x, p.y, -1)), {0, 0}});
    }
    for (int s = 0; s < 32; ++s)
        i.insert(i.end(), {0u, unsigned(s + 1), unsigned((s + 1) % 32 + 1)});
    return std::make_shared<Mesh>(v, i);
}
std::shared_ptr<Mesh> markerMesh() {
    std::vector<Vertex> v;
    std::vector<std::uint32_t> i;
    for (int r = 0; r <= 10; ++r)
        for (int s = 0; s <= 16; ++s) {
            float a = glm::pi<float>() * r / 10, b = glm::two_pi<float>() * s / 16;
            glm::vec3 p(glm::sin(a) * glm::cos(b), glm::cos(a), glm::sin(a) * glm::sin(b));
            v.push_back({p, p, {float(s) / 16, float(r) / 10}});
        }
    for (int r = 0; r < 10; ++r)
        for (int s = 0; s < 16; ++s) {
            unsigned a = r * 17 + s, b = a + 17;
            i.insert(i.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    return std::make_shared<Mesh>(v, i);
}
glm::mat4 lightMatrix(const SpotLight &l) {
    const glm::vec3 direction = glm::normalize(l.direction);
    glm::vec3 up(0.0f, 1.0f, 0.0f);
    if (glm::abs(glm::dot(direction, up)) > 0.99f)
        up = glm::vec3(0.0f, 0.0f, 1.0f);
    const float fieldOfView = glm::clamp(l.outerCutoffDegrees * 2.0f, 1.0f, 179.0f);
    return glm::perspective(glm::radians(fieldOfView), 1.0f, 0.1f, 50.0f) *
           glm::lookAt(l.position, l.position + direction, up);
}
glm::mat4 coneModel(const SpotLight &l) {
    glm::vec3 d = glm::normalize(l.direction), u = glm::abs(d.y) > .99f ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0),
              x = glm::normalize(glm::cross(u, d)), y = glm::normalize(glm::cross(d, x));
    glm::mat4 o(1);
    o[0] = glm::vec4(x, 0);
    o[1] = glm::vec4(y, 0);
    o[2] = glm::vec4(d, 0);
    float len = 7, r = glm::tan(glm::radians(l.outerCutoffDegrees)) * len;
    return glm::translate(glm::mat4(1), l.position) * o * glm::scale(glm::mat4(1), {r, r, len});
}
Aabb objectBounds(const SceneObject &o) {
    return o.model ? Aabb{o.model->boundsMin(), o.model->boundsMax()} : Aabb{o.mesh->boundsMin(), o.mesh->boundsMax()};
}
bool isInObjectRegion(const SceneObject &o, const ModelMesh &p) {
    if (!o.restrictModelRegion)
        return true;
    glm::vec3 c = (p.boundsMin + p.boundsMax) * .5f;
    return c.x >= o.modelRegionMin.x && c.x <= o.modelRegionMax.x && c.y >= o.modelRegionMin.y &&
           c.y <= o.modelRegionMax.y && c.z >= o.modelRegionMin.z && c.z <= o.modelRegionMax.z;
}
int drawDepth(const SceneObject &o) {
    int draws = 0;
    if (o.model) {
        for (const auto &p : o.model->meshes())
            if (isInObjectRegion(o, p) && p.mesh) {
                p.mesh->draw();
                ++draws;
            }
    } else if (o.mesh) {
        o.mesh->draw();
        ++draws;
    }
    return draws;
}
} // namespace
bool Renderer::initialize() {
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    coneMesh_ = coneMesh();
    lightMarkerMesh_ = markerMesh();
    if (!shadowMap_.initialize(1024)) {
        shutdown();
        return false;
    }
    depthShader_ = std::make_unique<Shader>();
    return true;
}
bool Renderer::loadShaders(const char *dir) {
    delete mainShader_;
    mainShader_ = new Shader();
    std::string p(dir);
    return mainShader_->load(p + "/basic.vert", p + "/basic.frag") &&
           depthShader_->load(p + "/shadow_depth.vert", p + "/shadow_depth.frag");
}
void Renderer::shutdown() {
    delete mainShader_;
    mainShader_ = nullptr;
    depthShader_.reset();
    shadowMap_.destroy();
    coneMesh_.reset();
    lightMarkerMesh_.reset();
}
void Renderer::render(const Scene &scene, const Camera &camera, float aspect, int width, int height) {
    statistics_ = {};
    statistics_.totalObjects = int(scene.objects().size());
    const int count = static_cast<int>(std::min(scene.lamps().size(), static_cast<std::size_t>(MaxLights)));
    if (settings_.shadowsEnabled && depthShader_) {
        depthShader_->use();
        for (int n = 0; n < count; ++n) {
            const auto &l = scene.lamps()[n].spotLight;
            if (!l.enabled)
                continue;
            auto lm = lightMatrix(l);
            shadowMap_.setLightSpaceMatrix(n, lm);
            shadowMap_.beginLayer(n);
            depthShader_->setMat4("lightSpaceMatrix", lm);
            for (const auto &o : scene.objects()) {
                depthShader_->setMat4("model", o.transform.modelMatrix());
                statistics_.shadowDrawCalls += drawDepth(o);
            }
        }
        shadowMap_.endPass(width, height);
    }
    glm::vec3 clearColor = scene.backgroundColor;
    if (settings_.shadingMode == ShadingMode::Pbr)
        clearColor *= 0.55f;
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Shader &s = *mainShader_;
    s.use();
    s.setMat4("view", camera.viewMatrix());
    s.setMat4("projection", camera.projectionMatrix(aspect));
    s.setVec3("viewPosition", camera.position());
    s.setInt("unlit", 0);
    s.setFloat("opacity", 1);
    s.setInt("spotLightCount", count);
    s.setInt("shadowsEnabled", settings_.shadowsEnabled);
    s.setFloat("shadowBias", settings_.shadowBias);
    s.setFloat("pcfRadius", settings_.pcfRadius);
    s.setInt("shadingMode", int(settings_.shadingMode));
    // Sampler types must use distinct units even when shadows are disabled.
    s.setInt("diffuseTexture", 0);
    s.setInt("shadowMaps", 5);
    s.setInt("roughnessTexture", 2);
    s.setInt("metallicTexture", 3);
    s.setInt("aoTexture", 4);
    shadowMap_.bind(5);
    for (int n = 0; n < MaxLights; ++n)
        s.setMat4(("lightSpaceMatrices[" + std::to_string(n) + "]").c_str(), shadowMap_.lightSpaceMatrix(n));
    for (int n = 0; n < count; ++n) {
        const auto &l = scene.lamps()[n].spotLight;
        std::string u = "spotLights[" + std::to_string(n) + "].";
        s.setVec3((u + "position").c_str(), l.position);
        s.setVec3((u + "direction").c_str(), l.direction);
        s.setVec3((u + "color").c_str(), l.color);
        s.setFloat((u + "intensity").c_str(), l.intensity);
        s.setFloat((u + "innerCutoff").c_str(), glm::cos(glm::radians(l.innerCutoffDegrees)));
        s.setFloat((u + "outerCutoff").c_str(), glm::cos(glm::radians(l.outerCutoffDegrees)));
        s.setFloat((u + "constantAttenuation").c_str(), l.constantAttenuation);
        s.setFloat((u + "linearAttenuation").c_str(), l.linearAttenuation);
        s.setFloat((u + "quadraticAttenuation").c_str(), l.quadraticAttenuation);
        s.setInt((u + "enabled").c_str(), l.enabled);
    }
    Frustum f;
    f.update(camera.projectionMatrix(aspect) * camera.viewMatrix());
    for (const auto &o : scene.objects()) {
        if (settings_.frustumCullingEnabled &&
            !f.intersects(Frustum::transform(objectBounds(o), o.transform.modelMatrix()))) {
            ++statistics_.culledObjects;
            continue;
        }
        ++statistics_.visibleObjects;
        s.setMat4("model", o.transform.modelMatrix());
        s.setVec2("textureTiling", o.textureTiling);
        if (o.model)
            for (const auto &p : o.model->meshes()) {
                if (!isInObjectRegion(o, p) || !p.mesh)
                    continue;
                const glm::vec3 tint = o.hasMaterialOverride ? o.materialTint : p.material.albedoTint;
                const float metallic = o.hasMaterialOverride ? o.materialMetallic : p.material.metallic;
                const float roughness = o.hasMaterialOverride ? o.materialRoughness : p.material.roughness;
                s.setVec3("textureTint", o.textureTint * tint);
                s.setFloat("metallic", metallic);
                s.setFloat("roughness", roughness);
                s.setVec3("objectColor", p.material.diffuseColor * tint);
                s.setVec3("materialSpecular", p.material.specularColor);
                s.setFloat("materialShininess", p.material.shininess);
                const bool useTexture = o.useDiffuseTexture && p.material.diffuseTexture;
                s.setInt("useTexture", useTexture ? 1 : 0);
                s.setInt("useRoughnessTexture", 0);
                s.setInt("useMetallicTexture", 0);
                s.setInt("useAoTexture", 0);
                s.setInt("packedOrmTexture", 0);
                if (useTexture)
                    p.material.diffuseTexture->bind(0);
                p.mesh->draw();
                ++statistics_.mainDrawCalls;
            }
        else {
            s.setVec3("textureTint", o.textureTint);
            s.setFloat("metallic", 0.0f);
            s.setFloat("roughness", 0.55f);
            s.setVec3("objectColor", o.color);
            s.setVec3("materialSpecular", glm::vec3(.15f));
            s.setFloat("materialShininess", 16);
            s.setInt("useTexture", o.diffuseTexture ? 1 : 0);
            s.setInt("useRoughnessTexture", 0);
            s.setInt("useMetallicTexture", 0);
            s.setInt("useAoTexture", 0);
            s.setInt("packedOrmTexture", 0);
            if (o.diffuseTexture)
                o.diffuseTexture->bind(0);
            if (o.mesh)
                o.mesh->draw();
            ++statistics_.mainDrawCalls;
        }
    }
    for (const auto &lamp : scene.lamps()) {
        s.setMat4("model", lamp.transform.modelMatrix());
        for (const auto &p : lamp.model->meshes()) {
            s.setVec3("objectColor", glm::vec3(0));
            s.setVec3("materialSpecular", glm::vec3(0));
            s.setFloat("materialShininess", 1);
            s.setInt("useTexture", 0);
            p.mesh->draw();
        }
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    s.setInt("unlit", 1);
    for (const auto &lamp : scene.lamps())
        if (lamp.spotLight.showDebugCone) {
            s.setMat4("model", coneModel(lamp.spotLight));
            s.setVec3("unlitColor", lamp.spotLight.enabled ? lamp.spotLight.color : glm::vec3(.35f));
            s.setFloat("opacity", lamp.spotLight.enabled ? .16f : .06f);
            coneMesh_->draw();
        }
    for (const auto &lamp : scene.lamps())
        if (lamp.spotLight.enabled) {
            s.setMat4("model", glm::translate(glm::mat4(1), lamp.spotLight.position + lamp.spotLight.direction * .34f) *
                                   glm::scale(glm::mat4(1), glm::vec3(.18f)));
            s.setVec3("unlitColor",
                      glm::min(lamp.spotLight.color * glm::max(lamp.spotLight.intensity / 3.f, 1.f), glm::vec3(1)));
            s.setFloat("opacity", 1);
            lightMarkerMesh_->draw();
        }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

#pragma once

#include <memory>
#include "rendering/RenderSettings.h"
#include "rendering/ShadowMap.h"
#include "rendering/Shader.h"

class Camera;
class Mesh;
class Scene;

class Renderer {
  public:
    bool initialize();
    void shutdown();
    bool loadShaders(const char *shaderDirectory);
    void render(const Scene &scene, const Camera &camera, float aspectRatio, int viewportWidth, int viewportHeight);
    RenderSettings &settings() {
        return settings_;
    }
    const RenderStatistics &statistics() const {
        return statistics_;
    }

  private:
    std::shared_ptr<Mesh> coneMesh_;
    std::shared_ptr<Mesh> lightMarkerMesh_;
    Shader *mainShader_ = nullptr;
    std::unique_ptr<Shader> depthShader_;
    ShadowMap shadowMap_;
    RenderSettings settings_;
    RenderStatistics statistics_;
};

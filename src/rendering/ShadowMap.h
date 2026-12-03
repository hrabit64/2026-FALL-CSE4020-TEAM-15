#pragma once

#include <array>
#include <glm/glm.hpp>

class ShadowMap {
  public:
    static constexpr int MaxLights = 4;
    bool initialize(int resolution = 1024);
    void destroy();
    void beginLayer(int layer) const;
    void endPass(int viewportWidth, int viewportHeight) const;
    void bind(unsigned int textureUnit) const;
    const glm::mat4 &lightSpaceMatrix(int layer) const;
    void setLightSpaceMatrix(int layer, const glm::mat4 &matrix);
    int resolution() const {
        return resolution_;
    }

  private:
    unsigned int depthTextureArray_ = 0;
    unsigned int framebuffer_ = 0;
    int resolution_ = 0;
    std::array<glm::mat4, MaxLights> lightSpaceMatrices_{};
};

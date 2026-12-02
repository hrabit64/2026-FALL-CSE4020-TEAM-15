#include "rendering/ShadowMap.h"

#include <glad/glad.h>

bool ShadowMap::initialize(int resolution) {
    destroy();
    resolution_ = resolution;
    glGenTextures(1, &depthTextureArray_);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthTextureArray_);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, resolution_, resolution_, MaxLights, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = {1.f, 1.f, 1.f, 1.f};
    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, border);
    glGenFramebuffers(1, &framebuffer_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthTextureArray_, 0, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return complete;
}
void ShadowMap::destroy() {
    if (framebuffer_) glDeleteFramebuffers(1, &framebuffer_);
    if (depthTextureArray_) glDeleteTextures(1, &depthTextureArray_);
    framebuffer_ = depthTextureArray_ = 0; resolution_ = 0;
}
void ShadowMap::beginLayer(int layer) const {
    glViewport(0, 0, resolution_, resolution_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthTextureArray_, 0, layer);
    glClear(GL_DEPTH_BUFFER_BIT);
}
void ShadowMap::endPass(int width, int height) const { glBindFramebuffer(GL_FRAMEBUFFER, 0); glViewport(0, 0, width, height); }
void ShadowMap::bind(unsigned int textureUnit) const { glActiveTexture(GL_TEXTURE0 + textureUnit); glBindTexture(GL_TEXTURE_2D_ARRAY, depthTextureArray_); }
const glm::mat4 &ShadowMap::lightSpaceMatrix(int layer) const { return lightSpaceMatrices_[layer]; }
void ShadowMap::setLightSpaceMatrix(int layer, const glm::mat4 &matrix) { lightSpaceMatrices_[layer] = matrix; }

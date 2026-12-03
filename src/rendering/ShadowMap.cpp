#include "rendering/ShadowMap.h"

#include <glad/glad.h>
// Validate the requested resolution.
bool ShadowMap::initialize(int resolution) {

    if (resolution <= 0) {
        return false;
    }

    destroy(); // Release any previously allocated resources.

    resolution_ = resolution;

    // Initialize all four light-space matrices to identity.
    lightSpaceMatrices_.fill(glm::mat4(1.0f));

    // Generate the depth texture array object.
    glGenTextures(1, &depthTextureArray_);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthTextureArray_);

    glTexImage3D(GL_TEXTURE_2D_ARRAY,  // target
                 0,                    // level
                 GL_DEPTH_COMPONENT24, // internalformat
                 resolution_,          // width
                 resolution_,          // height
                 ShadowMap::MaxLights, // depth
                 0,                    // border
                 GL_DEPTH_COMPONENT,   // format
                 GL_FLOAT,             // type
                 nullptr               // data
    );

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    const float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};

    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);

    glGenFramebuffers(1, &framebuffer_);

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);

    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthTextureArray_, 0, 0);

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    const bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);

    if (!complete) {

        destroy();

        return false;
    }
    return true;
}

void ShadowMap::destroy() {
    if (framebuffer_ != 0) {
        glDeleteFramebuffers(1, &framebuffer_);
        framebuffer_ = 0;
    }

    if (depthTextureArray_ != 0) {
        glDeleteTextures(1, &depthTextureArray_);
        depthTextureArray_ = 0;
    }

    resolution_ = 0;
    lightSpaceMatrices_.fill(glm::mat4(1.0f));
}

void ShadowMap::beginLayer(int layer) const {
    if (layer < 0 || layer >= MaxLights) {
        return;
    }

    // Bind the shadow FBO and attach the selected texture-array layer as its depth attachment.
    // Use the shadow-map resolution as the viewport for this light's depth pass.
    glViewport(0, 0, resolution_, resolution_);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer_);

    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, depthTextureArray_, 0,
                              layer // Corresponds to the spotlight index.
    );

    // Clear depth values left from the previous frame.
    glClear(GL_DEPTH_BUFFER_BIT);
}

// Finish the depth pass by restoring the default framebuffer and original viewport.
void ShadowMap::endPass(int viewportWidth, int viewportHeight) const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, viewportWidth, viewportHeight);
}

// Bind the depth texture array to the specified texture unit for later sampling.
void ShadowMap::bind(unsigned int textureUnit) const {
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D_ARRAY, depthTextureArray_);
}

// Return the light-space matrix for the specified light layer.
const glm::mat4 &ShadowMap::lightSpaceMatrix(int layer) const {
    return lightSpaceMatrices_[layer];
}

// Store the light-space matrix for the specified light layer.
void ShadowMap::setLightSpaceMatrix(int layer, const glm::mat4 &matrix) {
    if (layer < 0 || layer >= MaxLights) {
        return;
    }

    lightSpaceMatrices_[layer] = matrix;
}

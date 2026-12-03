#pragma once

#include <memory>
#include <string>
#include <glm/glm.hpp>

class Texture;

struct Material {
    glm::vec3 diffuseColor{1.0f};
    glm::vec3 specularColor{0.25f};
    float shininess = 32.0f;
    std::shared_ptr<Texture> diffuseTexture;

    // Per-material defaults; a SceneObject can override these scalar values.
    glm::vec3 albedoTint{1.0f};
    float metallic = 0.0f;
    float roughness = 0.55f;
    std::string surfaceName{"source"};

    // Optional extended MTL maps. The current renderer uses scalar PBR values
    // and keeps these map switches disabled; diffuseTexture remains active.
    std::shared_ptr<Texture> metallicTexture;
    std::shared_ptr<Texture> roughnessTexture;
    std::shared_ptr<Texture> ambientOcclusionTexture;
    bool packedOrmTexture = false;
    bool hasAuthoredPbr = false;
};

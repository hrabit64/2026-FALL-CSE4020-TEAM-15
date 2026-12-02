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

    // The source assets share a texture atlas, but their disconnected geometry
    // pieces can still represent different real-world surfaces (fabric, wood,
    // metal, ...).  These values are authored by Model's material-part loader.
    glm::vec3 albedoTint{1.0f};
    float metallic = 0.0f;
    float roughness = 0.55f;
    std::string surfaceName{"source"};

    // Extended PBR MTL maps (Pm/Pr/AO).  The interior kit supplies these as
    // linear textures; baseColor remains diffuseTexture and is decoded as sRGB
    // by the Direct Lighting PBR shader.
    std::shared_ptr<Texture> metallicTexture;
    std::shared_ptr<Texture> roughnessTexture;
    std::shared_ptr<Texture> ambientOcclusionTexture;
    bool packedOrmTexture = false;
    bool hasAuthoredPbr = false;
};

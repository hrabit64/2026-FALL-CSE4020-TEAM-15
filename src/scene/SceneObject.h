#pragma once

#include <memory>
#include <string>
#include <glm/glm.hpp>
#include "scene/Transform.h"

class Mesh;
class Model;
class Texture;

class SceneObject {
  public:
    SceneObject(std::shared_ptr<Mesh> mesh, const glm::vec3 &color);
    SceneObject(std::shared_ptr<Model> model, const glm::vec3 &color);
    std::shared_ptr<Mesh> mesh;
    std::shared_ptr<Model> model;
    std::shared_ptr<Texture> diffuseTexture;
    Transform transform;
    glm::vec3 color;
    std::string name{"Object"};
    glm::vec3 textureTint{1.0f};
    glm::vec2 textureTiling{1.0f};
    bool useDiffuseTexture = true;
    bool hasMaterialOverride = false;
    glm::vec3 materialTint{1.0f};
    float materialMetallic = 0.0f;
    float materialRoughness = 0.55f;
    // Optional local OBJ-space range used to place one combined asset as
    // multiple semantic furniture zones without duplicating GPU meshes.
    bool restrictModelRegion = false;
    glm::vec3 modelRegionMin{0.0f};
    glm::vec3 modelRegionMax{0.0f};
};

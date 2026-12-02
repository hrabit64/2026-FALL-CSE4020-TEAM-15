#pragma once

#include <memory>
#include <glm/glm.hpp>

#include "scene/Transform.h"

class Model;

struct SpotLight {
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    glm::vec3 color{1.0f};
    float intensity = 3.0f;
    float innerCutoffDegrees = 25.0f;
    float outerCutoffDegrees = 35.0f;
    float constantAttenuation = 1.0f;
    float linearAttenuation = 0.09f;
    float quadraticAttenuation = 0.032f;
    bool enabled = true;
    bool showDebugCone = false;
};

class Lamp {
  public:
    Lamp(std::shared_ptr<Model> model, const Transform &transform);
    void syncSpotLight();

    std::shared_ptr<Model> model;
    Transform transform;
    SpotLight spotLight;
};

#include "scene/Lamp.h"

#include <utility>

Lamp::Lamp(std::shared_ptr<Model> modelValue, const Transform &transformValue)
    : model(std::move(modelValue)), transform(transformValue) {
    syncSpotLight();
}

void Lamp::syncSpotLight() {
    spotLight.position = transform.position;
    spotLight.direction = glm::normalize(glm::vec3(transform.modelMatrix() * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
}

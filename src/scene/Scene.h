#pragma once

#include <memory>
#include <vector>
#include <cstddef>
#include <glm/glm.hpp>
#include "scene/SceneObject.h"
#include "scene/Lamp.h"

class Mesh;
class Model;

class Scene {
  public:
    glm::vec3 backgroundColor{0.055f, 0.06f, 0.075f};

    SceneObject &addObject(const std::shared_ptr<Mesh> &mesh, const glm::vec3 &color);
    SceneObject &addObject(const std::shared_ptr<Model> &model, const glm::vec3 &color);
    Lamp &addLamp(const std::shared_ptr<Model> &model, const Transform &transform);
    const std::vector<SceneObject> &objects() const;
    std::vector<SceneObject> &objects();
    void removeObject(std::size_t index);
    std::vector<Lamp> &lamps();
    const std::vector<Lamp> &lamps() const;
    void clear();

  private:
    std::vector<SceneObject> objects_;
    std::vector<Lamp> lamps_;
};

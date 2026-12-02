#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "scene/Material.h"

class Mesh;

struct ModelMesh {
    std::shared_ptr<Mesh> mesh;
    Material material;
    std::string materialName;
    std::string objectName;
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
};

class Model {
  public:
    // When authored PBR maps are disabled, OBJ material parts receive the
    // project's legacy surface profile during import (fabric/wood/metal/etc.).
    static std::shared_ptr<Model> loadObj(const std::filesystem::path &path, bool useAuthoredPbr = true);

    const std::vector<ModelMesh> &meshes() const;
    const glm::vec3 &boundsMin() const;
    const glm::vec3 &boundsMax() const;
    glm::vec3 boundsSize() const;

  private:
    std::vector<ModelMesh> meshes_;
    glm::vec3 boundsMin_{0.0f};
    glm::vec3 boundsMax_{0.0f};
};

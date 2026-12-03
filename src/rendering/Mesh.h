#pragma once

#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

class Mesh {
  public:
    Mesh(const std::vector<Vertex> &vertices, const std::vector<std::uint32_t> &indices);
    ~Mesh();
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&other) noexcept;
    Mesh &operator=(Mesh &&other) noexcept;
    void draw() const;
    void destroy();
    const glm::vec3 &boundsMin() const {
        return boundsMin_;
    }
    const glm::vec3 &boundsMax() const {
        return boundsMax_;
    }

  private:
    unsigned int vao_ = 0, vbo_ = 0, ebo_ = 0;
    int indexCount_ = 0;
    glm::vec3 boundsMin_{0.0f}, boundsMax_{0.0f};
};

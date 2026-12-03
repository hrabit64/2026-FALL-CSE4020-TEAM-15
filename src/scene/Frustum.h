#pragma once

#include <array>
#include <glm/glm.hpp>

struct Aabb {
    glm::vec3 minimum{0.0f};
    glm::vec3 maximum{0.0f};
};
struct FrustumPlane {
    glm::vec3 normal{0.0f};
    float distance = 0.0f;
};

class Frustum {
  public:
    void update(const glm::mat4 &viewProjection);
    bool intersects(const Aabb &worldBounds) const;
    static Aabb transform(const Aabb &localBounds, const glm::mat4 &model);

  private:
    std::array<FrustumPlane, 6> planes_{};
};

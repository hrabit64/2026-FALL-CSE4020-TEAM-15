#pragma once

#include <glm/glm.hpp>

class Camera {
  public:
    Camera();
    void move(float forward, float right, float vertical, float deltaTime);
    void processMouseDelta(float deltaX, float deltaY);
    void setMovementBounds(const glm::vec3 &minimum, const glm::vec3 &maximum);
    const glm::vec3 &position() const;
    glm::mat4 viewMatrix() const;
    glm::mat4 projectionMatrix(float aspectRatio) const;
    float mouseSensitivity = 0.12f;
    float moveSpeed = 3.5f;

  private:
    void updateVectors();
    glm::vec3 position_{0.0f, 1.7f, 3.0f};
    glm::vec3 front_{0.0f, 0.0f, -1.0f};
    glm::vec3 up_{0.0f, 1.0f, 0.0f};
    glm::vec3 right_{1.0f, 0.0f, 0.0f};
    float yaw_ = -90.0f;
    float pitch_ = 0.0f;
    glm::vec3 movementMin_{-100.0f};
    glm::vec3 movementMax_{100.0f};
};

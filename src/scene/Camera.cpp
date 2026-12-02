#include "scene/Camera.h"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

Camera::Camera() {
    updateVectors();
}
void Camera::move(float forward, float right, float vertical, float deltaTime) {
    glm::vec3 horizontalFront(front_.x, 0.0f, front_.z);
    if (glm::length(horizontalFront) > 0.0f)
        horizontalFront = glm::normalize(horizontalFront);
    glm::vec3 direction = horizontalFront * forward + right_ * right + glm::vec3(0.0f, vertical, 0.0f);
    if (glm::length(direction) > 0.0f)
        position_ += glm::normalize(direction) * moveSpeed * deltaTime;
    position_ = glm::clamp(position_, movementMin_, movementMax_);
}
void Camera::setMovementBounds(const glm::vec3 &minimum, const glm::vec3 &maximum) {
    movementMin_ = minimum;
    movementMax_ = maximum;
    position_ = glm::clamp(position_, movementMin_, movementMax_);
}
const glm::vec3 &Camera::position() const {
    return position_;
}
void Camera::processMouseDelta(float deltaX, float deltaY) {
    yaw_ += deltaX * mouseSensitivity;
    pitch_ = std::clamp(pitch_ + deltaY * mouseSensitivity, -89.0f, 89.0f);
    updateVectors();
}
glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(position_, position_ + front_, up_);
}
glm::mat4 Camera::projectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(60.0f), aspectRatio, 0.1f, 100.0f);
}
void Camera::updateVectors() {
    glm::vec3 front;
    front.x = cos(glm::radians(yaw_)) * cos(glm::radians(pitch_));
    front.y = sin(glm::radians(pitch_));
    front.z = sin(glm::radians(yaw_)) * cos(glm::radians(pitch_));
    front_ = glm::normalize(front);
    right_ = glm::normalize(glm::cross(front_, glm::vec3(0.0f, 1.0f, 0.0f)));
    up_ = glm::normalize(glm::cross(right_, front_));
}

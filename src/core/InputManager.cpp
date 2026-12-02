#include "core/InputManager.h"

#include <GLFW/glfw3.h>
#include <imgui/imgui.h>

void InputManager::attach(GLFWwindow *window) {
    window_ = window;
    glfwSetWindowUserPointer(window, this);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    setCursorCaptured(true);
}
bool InputManager::isKeyDown(int key) const {
    return key >= 0 && key < 1024 && keys_[key];
}
void InputManager::consumeMouseDelta(float &deltaX, float &deltaY) {
    deltaX = mouseDeltaX_;
    deltaY = mouseDeltaY_;
    mouseDeltaX_ = mouseDeltaY_ = 0.0f;
}
void InputManager::setCursorCaptured(bool captured) {
    cursorCaptured_ = captured;
    firstMouse_ = true;
    mouseDeltaX_ = mouseDeltaY_ = 0.0f;
    glfwSetInputMode(window_, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}
void InputManager::keyCallback(GLFWwindow *window, int key, int, int action, int) {
    static_cast<InputManager *>(glfwGetWindowUserPointer(window))->onKey(key, action);
}
void InputManager::mouseButtonCallback(GLFWwindow *window, int button, int action, int) {
    static_cast<InputManager *>(glfwGetWindowUserPointer(window))->onMouseButton(button, action);
}
void InputManager::cursorPositionCallback(GLFWwindow *window, double x, double y) {
    static_cast<InputManager *>(glfwGetWindowUserPointer(window))->onCursorPosition(x, y);
}
void InputManager::onKey(int key, int action) {
    if (key >= 0 && key < 1024)
        keys_[key] = action != GLFW_RELEASE;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        setCursorCaptured(false);
}
void InputManager::onMouseButton(int button, int action) {
    const bool imguiWantsMouse = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse;
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && !cursorCaptured_ && !imguiWantsMouse)
        setCursorCaptured(true);
}
void InputManager::onCursorPosition(double x, double y) {
    if (!cursorCaptured_)
        return;
    if (firstMouse_) {
        lastMouseX_ = x;
        lastMouseY_ = y;
        firstMouse_ = false;
        return;
    }
    mouseDeltaX_ += static_cast<float>(x - lastMouseX_);
    mouseDeltaY_ += static_cast<float>(lastMouseY_ - y);
    lastMouseX_ = x;
    lastMouseY_ = y;
}

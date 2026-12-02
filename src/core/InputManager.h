#pragma once

struct GLFWwindow;

class InputManager {
  public:
    void attach(GLFWwindow *window);
    bool isKeyDown(int key) const;
    bool cursorCaptured() const {
        return cursorCaptured_;
    }
    void consumeMouseDelta(float &deltaX, float &deltaY);
    void setCursorCaptured(bool captured);

  private:
    static void keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);
    static void mouseButtonCallback(GLFWwindow *window, int button, int action, int mods);
    static void cursorPositionCallback(GLFWwindow *window, double xPosition, double yPosition);
    void onKey(int key, int action);
    void onMouseButton(int button, int action);
    void onCursorPosition(double xPosition, double yPosition);
    GLFWwindow *window_ = nullptr;
    bool keys_[1024]{};
    bool cursorCaptured_ = true;
    bool firstMouse_ = true;
    double lastMouseX_ = 0.0, lastMouseY_ = 0.0;
    float mouseDeltaX_ = 0.0f, mouseDeltaY_ = 0.0f;
};

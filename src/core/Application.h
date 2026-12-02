#pragma once

#include "core/InputManager.h"
#include "rendering/Renderer.h"
#include "scene/Camera.h"
#include "scene/ExhibitionBuilder.h"
#include "scene/Scene.h"
#include "ui/ImGuiPanel.h"

struct GLFWwindow;

class Application {
  public:
    int run();

  private:
    bool initialize();
    void processInput(float deltaTime);
    void shutdown();
    static void framebufferSizeCallback(GLFWwindow *window, int width, int height);
    GLFWwindow *window_ = nullptr;
    InputManager input_;
    Camera camera_;
    Scene scene_;
    Renderer renderer_;
    ExhibitionBuilder exhibitionBuilder_;
    ImGuiPanel imguiPanel_;
    int framebufferWidth_ = 1280, framebufferHeight_ = 720;
};

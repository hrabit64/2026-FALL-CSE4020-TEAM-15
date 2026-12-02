#pragma once

struct GLFWwindow;
class Scene;
class Renderer;

class ImGuiPanel {
  public:
    void initialize(GLFWwindow *window);
    void beginFrame(bool allowMouseInteraction = true);
    void drawLightingControls(Scene &scene, Renderer &renderer, float deltaTime);
    void render();
    void shutdown();
};

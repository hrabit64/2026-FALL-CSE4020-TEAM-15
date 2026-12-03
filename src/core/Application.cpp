#include "core/Application.h"

#include <iostream>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui/imgui.h>

#ifndef FURNITURE_SHADER_DIR
#define FURNITURE_SHADER_DIR "shaders"
#endif

int Application::run() {
    if (!initialize())
        return -1;

    float lastFrameTime = static_cast<float>(glfwGetTime());
    while (!glfwWindowShouldClose(window_)) {
        const float currentTime = static_cast<float>(glfwGetTime());
        const float deltaTime = currentTime - lastFrameTime;
        lastFrameTime = currentTime;

        glfwPollEvents();
        // A captured cursor belongs exclusively to the FPS camera.  ImGui is
        // fed a neutral mouse state until ESC releases the cursor.
        imguiPanel_.beginFrame(!input_.cursorCaptured());
        imguiPanel_.drawLightingControls(scene_, renderer_, deltaTime);
        processInput(deltaTime);

        glfwGetFramebufferSize(window_, &framebufferWidth_, &framebufferHeight_);
        if (framebufferHeight_ > 0) {
            const float aspectRatio = static_cast<float>(framebufferWidth_) / framebufferHeight_;
            renderer_.render(scene_, camera_, aspectRatio, framebufferWidth_, framebufferHeight_);
        }
        imguiPanel_.render();
        glfwSwapBuffers(window_);
    }

    shutdown();
    return 0;
}

bool Application::initialize() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    window_ =
        glfwCreateWindow(framebufferWidth_, framebufferHeight_, "Interactive Furniture Exhibition", nullptr, nullptr);
    if (!window_) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window_);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);
    input_.attach(window_);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD.\n";
        shutdown();
        return false;
    }

    if (!renderer_.initialize()) {
        std::cerr << "Failed to initialize renderer shadow resources.\n";
        shutdown();
        return false;
    }
    imguiPanel_.initialize(window_);
    if (!renderer_.loadShaders(FURNITURE_SHADER_DIR)) {
        shutdown();
        return false;
    }

    exhibitionBuilder_.initialize(scene_, camera_);
    return true;
}

void Application::processInput(float deltaTime) {
    const ImGuiIO &imguiInput = ImGui::GetIO();
    // Never let FPS movement/camera look consume input while an ImGui window,
    // list, combo, or slider owns the interaction.
    const bool imguiOwnsInput = !input_.cursorCaptured() && (imguiInput.WantCaptureKeyboard ||
                                                             imguiInput.WantCaptureMouse || ImGui::IsAnyItemActive());
    if (imguiOwnsInput) {
        float discardedMouseDeltaX;
        float discardedMouseDeltaY;
        input_.consumeMouseDelta(discardedMouseDeltaX, discardedMouseDeltaY);
        return;
    }

    const float forward = (input_.isKeyDown(GLFW_KEY_W) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_S) ? 1.0f : 0.0f);
    const float right = (input_.isKeyDown(GLFW_KEY_D) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_A) ? 1.0f : 0.0f);
    const float vertical =
        (input_.isKeyDown(GLFW_KEY_SPACE) ? 1.0f : 0.0f) - (input_.isKeyDown(GLFW_KEY_LEFT_SHIFT) ? 1.0f : 0.0f);

    camera_.move(forward, right, vertical, deltaTime);

    float mouseDeltaX;
    float mouseDeltaY;
    input_.consumeMouseDelta(mouseDeltaX, mouseDeltaY);
    camera_.processMouseDelta(mouseDeltaX, mouseDeltaY);
}

void Application::shutdown() {
    scene_.clear();
    exhibitionBuilder_.clear();
    renderer_.shutdown();
    imguiPanel_.shutdown();

    if (window_) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }
    glfwTerminate();
}

void Application::framebufferSizeCallback(GLFWwindow *, int width, int height) {
    glViewport(0, 0, width, height);
}

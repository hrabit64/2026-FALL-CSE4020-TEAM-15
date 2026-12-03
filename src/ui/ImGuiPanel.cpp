#include "ui/ImGuiPanel.h"

#include <algorithm>
#include <string>

#include <GLFW/glfw3.h>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_glfw.h>
#include <imgui/imgui_impl_opengl3.h>

#include "scene/Lamp.h"
#include "scene/Scene.h"
#include "rendering/Renderer.h"

void ImGuiPanel::initialize(GLFWwindow *window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
}

void ImGuiPanel::beginFrame(bool allowMouseInteraction) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    if (!allowMouseInteraction) {
        ImGuiIO &io = ImGui::GetIO();
        io.MousePos = ImVec2(-100000.0f, -100000.0f);
        io.MouseWheel = 0.0f;
        io.MouseWheelH = 0.0f;
        for (bool &button : io.MouseDown)
            button = false;
    }
    ImGui::NewFrame();
}

void ImGuiPanel::drawLightingControls(Scene &scene, Renderer &renderer, float deltaTime) {
    ImGui::Begin("Spot Light Controls");
    ImGui::TextUnformatted("Press ESC to release the camera cursor.");
    ImGui::TextUnformatted("Click empty scene space to capture it again.");
    RenderSettings &settings = renderer.settings();
    const char *modes[] = {"Phong", "Direct Lighting PBR"};
    int mode = static_cast<int>(settings.shadingMode);
    if (ImGui::Combo("Shading mode", &mode, modes, 2))
        settings.shadingMode = static_cast<ShadingMode>(mode);
    ImGui::Checkbox("Shadow mapping", &settings.shadowsEnabled);
    if (settings.shadowsEnabled) {
        ImGui::SliderFloat("Shadow bias", &settings.shadowBias, 0.0001f, 0.02f, "%.4f");
        ImGui::SliderFloat("PCF radius", &settings.pcfRadius, 0.0f, 2.5f, "%.2f");
    }

    ImGui::Checkbox("Frustum culling", &settings.frustumCullingEnabled);
    const RenderStatistics &stats = renderer.statistics();
    ImGui::Text("Objects: %d  visible: %d  culled: %d", stats.totalObjects, stats.visibleObjects, stats.culledObjects);
    ImGui::Text("Main draws: %d  shadow draws: %d  %.1f FPS", stats.mainDrawCalls, stats.shadowDrawCalls,
                deltaTime > 0.f ? 1.f / deltaTime : 0.f);

    if (ImGui::Button("Turn all on")) {
        for (Lamp &lamp : scene.lamps())
            lamp.spotLight.enabled = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Turn all off")) {
        for (Lamp &lamp : scene.lamps())
            lamp.spotLight.enabled = false;
    }
    int lightIndex = 1;
    for (Lamp &lamp : scene.lamps()) {
        ImGui::PushID(lightIndex);
        const std::string title = "Light " + std::to_string(lightIndex++);
        if (ImGui::CollapsingHeader(title.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
            SpotLight &light = lamp.spotLight;
            ImGui::Checkbox("Enabled", &light.enabled);
            ImGui::Checkbox("Show debug cone", &light.showDebugCone);
            if (light.showDebugCone)
                ImGui::TextUnformatted("Shows this light's outer cutoff and approximate range.");
            ImGui::SliderFloat("Intensity", &light.intensity, 0.0f, 8.0f, "%.2f");
            ImGui::ColorEdit3("Color", &light.color.x);

            glm::vec3 rotation = lamp.transform.rotationDegrees;
            if (ImGui::SliderFloat3("Rotation", &rotation.x, -180.0f, 180.0f, "%.1f deg")) {
                lamp.transform.rotationDegrees = rotation;
                lamp.syncSpotLight();
            }

            ImGui::SliderFloat("Inner cutoff", &light.innerCutoffDegrees, 1.0f, 45.0f, "%.1f deg");
            ImGui::SliderFloat("Outer cutoff", &light.outerCutoffDegrees, 1.0f, 60.0f, "%.1f deg");
            light.outerCutoffDegrees = std::max(light.outerCutoffDegrees, light.innerCutoffDegrees + 0.1f);
        }
        ImGui::PopID();
    }
    ImGui::End();
}

void ImGuiPanel::render() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void ImGuiPanel::shutdown() {
    if (!ImGui::GetCurrentContext())
        return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

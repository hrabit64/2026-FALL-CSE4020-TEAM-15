#pragma once

enum class ShadingMode { Phong = 0, Pbr = 1 };

struct RenderSettings {
    ShadingMode shadingMode = ShadingMode::Phong;
    bool shadowsEnabled = true;
    bool frustumCullingEnabled = true;
    float shadowBias = 0.0035f;
    float pcfRadius = 1.0f;
};

struct RenderStatistics {
    int totalObjects = 0;
    int visibleObjects = 0;
    int culledObjects = 0;
    int mainDrawCalls = 0;
    int shadowDrawCalls = 0;
};

#include "geometry/PlaneGeometry.h"

std::vector<Vertex> PlaneGeometry::createVertices() {
    return {{{-0.5f, 0.0f, -0.5f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
            {{0.5f, 0.0f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
            {{0.5f, 0.0f, 0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
            {{-0.5f, 0.0f, 0.5f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f}}};
}
std::vector<std::uint32_t> PlaneGeometry::createIndices() {
    return {0, 1, 2, 0, 2, 3};
}

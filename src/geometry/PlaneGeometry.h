#pragma once

#include <cstdint>
#include <vector>
#include "rendering/Mesh.h"

class PlaneGeometry {
  public:
    static std::vector<Vertex> createVertices();
    static std::vector<std::uint32_t> createIndices();
};

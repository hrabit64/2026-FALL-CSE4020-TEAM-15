#include "scene/Frustum.h"

#include <algorithm>

namespace {
FrustumPlane makePlane(const glm::vec4 &v) {
    const float l = glm::length(glm::vec3(v));
    return {glm::vec3(v) / l, v.w / l};
}
} // namespace
void Frustum::update(const glm::mat4 &m) {
    const glm::vec4 r0(m[0][0], m[1][0], m[2][0], m[3][0]), r1(m[0][1], m[1][1], m[2][1], m[3][1]),
        r2(m[0][2], m[1][2], m[2][2], m[3][2]), r3(m[0][3], m[1][3], m[2][3], m[3][3]);
    planes_ = {makePlane(r3 + r0), makePlane(r3 - r0), makePlane(r3 + r1),
               makePlane(r3 - r1), makePlane(r3 + r2), makePlane(r3 - r2)};
}
bool Frustum::intersects(const Aabb &b) const {
    for (const auto &p : planes_) {
        glm::vec3 v(p.normal.x >= 0 ? b.maximum.x : b.minimum.x, p.normal.y >= 0 ? b.maximum.y : b.minimum.y,
                    p.normal.z >= 0 ? b.maximum.z : b.minimum.z);
        if (glm::dot(p.normal, v) + p.distance < 0)
            return false;
    }
    return true;
}
Aabb Frustum::transform(const Aabb &b, const glm::mat4 &m) {
    Aabb result;
    result.minimum = glm::vec3(1e30f);
    result.maximum = glm::vec3(-1e30f);
    for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 2; ++y)
            for (int z = 0; z < 2; ++z) {
                const glm::vec3 p =
                    glm::vec3(m * glm::vec4(x ? b.maximum.x : b.minimum.x, y ? b.maximum.y : b.minimum.y,
                                            z ? b.maximum.z : b.minimum.z, 1));
                result.minimum = glm::min(result.minimum, p);
                result.maximum = glm::max(result.maximum, p);
            }
    return result;
}

#pragma once

#include <string>
#include <glm/glm.hpp>

class Shader {
  public:
    ~Shader();
    Shader() = default;
    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;
    bool load(const std::string &vertexPath, const std::string &fragmentPath);
    void use() const;
    void setMat4(const char *name, const glm::mat4 &value) const;
    void setVec3(const char *name, const glm::vec3 &value) const;
    void setVec2(const char *name, const glm::vec2 &value) const;
    void setFloat(const char *name, float value) const;
    void setInt(const char *name, int value) const;
    void destroy();

  private:
    unsigned int program_ = 0;
};

#include "rendering/Shader.h"

#include <cstdlib>
#include "InitShader.h"
#include <glm/gtc/type_ptr.hpp>

Shader::~Shader() {
    destroy();
}
bool Shader::load(const std::string &vertexPath, const std::string &fragmentPath) {
    destroy();
    program_ = InitShader(vertexPath.c_str(), fragmentPath.c_str());
    return program_ != 0;
}
void Shader::use() const {
    glUseProgram(program_);
}
void Shader::setMat4(const char *name, const glm::mat4 &value) const {
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(value));
}
void Shader::setVec3(const char *name, const glm::vec3 &value) const {
    glUniform3fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}
void Shader::setVec2(const char *name, const glm::vec2 &value) const {
    glUniform2fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}
void Shader::setFloat(const char *name, float value) const {
    glUniform1f(glGetUniformLocation(program_, name), value);
}
void Shader::setInt(const char *name, int value) const {
    glUniform1i(glGetUniformLocation(program_, name), value);
}
void Shader::destroy() {
    if (program_)
        glDeleteProgram(program_);
    program_ = 0;
}

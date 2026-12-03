#pragma once

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include <glad/glad.h>

#define BUFFER_OFFSET(x) (reinterpret_cast<const void *>(x))

// Return 0 on failure so Application can release resources and report the error.
inline GLuint InitShader(const char *vertexPath, const char *fragmentPath) {
    const GLuint program = glCreateProgram();
    if (program == 0)
        return 0;

    const char *paths[] = {vertexPath, fragmentPath};
    const GLenum types[] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
    for (int index = 0; index < 2; ++index) {
        std::ifstream file(paths[index], std::ios::binary);
        if (!file) {
            std::cerr << "Failed to read shader: " << paths[index] << '\n';
            glDeleteProgram(program);
            return 0;
        }
        const std::string source{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        const char *data = source.c_str();
        const GLuint shader = glCreateShader(types[index]);
        if (shader == 0) {
            glDeleteProgram(program);
            return 0;
        }
        glShaderSource(shader, 1, &data, nullptr);
        glCompileShader(shader);

        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) {
            GLint size = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &size);
            std::vector<char> log(static_cast<size_t>(size > 0 ? size : 1), '\0');
            glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
            std::cerr << paths[index] << " failed to compile:\n" << log.data() << '\n';
            glDeleteShader(shader);
            glDeleteProgram(program);
            return 0;
        }
        glAttachShader(program, shader);
        // The attached object stays alive until the program releases it.
        glDeleteShader(shader);
    }

    glLinkProgram(program);
    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint size = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &size);
        std::vector<char> log(static_cast<size_t>(size > 0 ? size : 1), '\0');
        glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::cerr << "Shader program failed to link:\n" << log.data() << '\n';
        glDeleteProgram(program);
        return 0;
    }
    glUseProgram(program);
    return program;
}

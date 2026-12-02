#include "rendering/Texture.h"

#include <iostream>
#include <unordered_map>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glad/glad.h>

namespace {
std::unordered_map<std::string, std::weak_ptr<Texture>> textureCache;
}

Texture::~Texture() {
    if (id_ != 0)
        glDeleteTextures(1, &id_);
}

std::shared_ptr<Texture> Texture::loadCached(const std::filesystem::path &path) {
    const std::string key = std::filesystem::weakly_canonical(path).string();
    if (const auto existing = textureCache[key].lock())
        return existing;

    auto texture = std::shared_ptr<Texture>(new Texture());
    if (!texture->load(path))
        return nullptr;
    textureCache[key] = texture;
    return texture;
}

bool Texture::load(const std::filesystem::path &path) {
    const std::string pathString = path.string();
    int width = 0;
    int height = 0;
    stbi_uc *pixels = stbi_load(pathString.c_str(), &width, &height, nullptr, STBI_rgb_alpha);
    if (!pixels) {
        std::cerr << "Could not decode texture: " << pathString << " (" << stbi_failure_reason() << ")\n";
        return false;
    }

    glGenTextures(1, &id_);
    glBindTexture(GL_TEXTURE_2D, id_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    stbi_image_free(pixels);
    return true;
}

void Texture::bind(unsigned int textureUnit) const {
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, id_);
}

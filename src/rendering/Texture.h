#pragma once

#include <filesystem>
#include <memory>

class Texture {
  public:
    ~Texture();

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;

    static std::shared_ptr<Texture> loadCached(const std::filesystem::path &path);
    void bind(unsigned int textureUnit = 0) const;

  private:
    Texture() = default;
    bool load(const std::filesystem::path &path);

    unsigned int id_ = 0;
};

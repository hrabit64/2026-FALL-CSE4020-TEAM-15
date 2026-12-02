#pragma once

#include <memory>
#include <string>
#include <unordered_map>

class Camera;
class Model;
class Scene;

class ExhibitionBuilder {
  public:
    void initialize(Scene &scene, Camera &camera);
    void clear();

  private:
    void buildRoom(Scene &scene, Camera &camera);
    void buildFurniture(Scene &scene);
    std::shared_ptr<Model> loadSpotlightModel();

    std::unordered_map<std::string, std::shared_ptr<Model>> modelCache_;
};

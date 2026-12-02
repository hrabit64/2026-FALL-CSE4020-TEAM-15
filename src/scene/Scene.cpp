#include "scene/Scene.h"

SceneObject::SceneObject(std::shared_ptr<Mesh> meshValue, const glm::vec3 &objectColor)
    : mesh(std::move(meshValue)), color(objectColor) {}
SceneObject::SceneObject(std::shared_ptr<Model> modelValue, const glm::vec3 &objectColor)
    : model(std::move(modelValue)), color(objectColor) {}
SceneObject &Scene::addObject(const std::shared_ptr<Mesh> &mesh, const glm::vec3 &color) {
    objects_.emplace_back(mesh, color);
    return objects_.back();
}
SceneObject &Scene::addObject(const std::shared_ptr<Model> &model, const glm::vec3 &color) {
    objects_.emplace_back(model, color);
    return objects_.back();
}
Lamp &Scene::addLamp(const std::shared_ptr<Model> &model, const Transform &transform) {
    lamps_.emplace_back(model, transform);
    return lamps_.back();
}
const std::vector<SceneObject> &Scene::objects() const {
    return objects_;
}
std::vector<SceneObject> &Scene::objects() {
    return objects_;
}
void Scene::removeObject(std::size_t index) {
    if (index < objects_.size())
        objects_.erase(objects_.begin() + static_cast<std::ptrdiff_t>(index));
}
std::vector<Lamp> &Scene::lamps() {
    return lamps_;
}
const std::vector<Lamp> &Scene::lamps() const {
    return lamps_;
}
void Scene::clear() {
    objects_.clear();
    lamps_.clear();
}

#include "scene/Model.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <cmath>
#include <sstream>
#include <unordered_map>
#include <utility>

#include "rendering/Mesh.h"
#include "rendering/Texture.h"

namespace {
struct FaceIndex {
    int position = -1;
    int texCoord = -1;
    int normal = -1;
};

struct MeshBuilder {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<int> sourcePositionIndices;
    std::unordered_map<std::string, std::uint32_t> vertexIndices;
    std::string materialName;
    std::string objectName;
};

struct Component {
    std::vector<std::uint32_t> triangles;
    glm::vec3 boundsMin{std::numeric_limits<float>::max()};
    glm::vec3 boundsMax{std::numeric_limits<float>::lowest()};
};

class DisjointSet {
  public:
    explicit DisjointSet(size_t size) : parents_(size), ranks_(size, 0) {
        for (size_t index = 0; index < size; ++index)
            parents_[index] = static_cast<int>(index);
    }

    int find(int value) {
        if (parents_[value] != value)
            parents_[value] = find(parents_[value]);
        return parents_[value];
    }

    void unite(int first, int second) {
        first = find(first);
        second = find(second);
        if (first == second)
            return;
        if (ranks_[first] < ranks_[second])
            std::swap(first, second);
        parents_[second] = first;
        if (ranks_[first] == ranks_[second])
            ++ranks_[first];
    }

  private:
    std::vector<int> parents_;
    std::vector<int> ranks_;
};

bool isOfficePropsBackdrop(const std::filesystem::path &path, const std::string &objectName) {
    return path.stem() == "Office Props" && (objectName == "Plane" || objectName == "Plane.001");
}

int resolveIndex(int index, size_t count) {
    if (index > 0)
        return index - 1;
    if (index < 0)
        return static_cast<int>(count) + index;
    return -1;
}

FaceIndex parseFaceIndex(const std::string &token, size_t positionCount, size_t texCoordCount, size_t normalCount) {
    FaceIndex result;
    std::stringstream stream(token);
    std::string value;
    std::getline(stream, value, '/');
    if (!value.empty())
        result.position = resolveIndex(std::stoi(value), positionCount);
    if (std::getline(stream, value, '/') && !value.empty())
        result.texCoord = resolveIndex(std::stoi(value), texCoordCount);
    if (std::getline(stream, value, '/') && !value.empty())
        result.normal = resolveIndex(std::stoi(value), normalCount);
    return result;
}

std::filesystem::path resolveTexturePath(const std::filesystem::path &mtlPath, const std::string &reference) {
    // Some DCC exporters leave absolute source paths and MTL options such as
    // "-o 1 0 0 C:/texture.jpg". The project ships the textures beside the OBJ,
    // so resolve the trailing filename against nearby textures/ folders.
    const size_t filenameStart = reference.find_last_of(" \t");
    const std::filesystem::path sourcePath(filenameStart == std::string::npos ? reference
                                                                              : reference.substr(filenameStart + 1));
    if (sourcePath.is_absolute() && std::filesystem::exists(sourcePath))
        return sourcePath;

    const std::filesystem::path fileName = sourcePath.filename();
    const auto findSemanticTexture = [&](const std::filesystem::path &folder) {
        if (!std::filesystem::exists(folder) || !std::filesystem::is_directory(folder))
            return std::filesystem::path{};
        std::string semantic;
        const std::string requested = fileName.string();
        if (requested.find("BaseColor") != std::string::npos)
            semantic = "_BaseColor";
        else if (requested.find("Roughness") != std::string::npos)
            semantic = "_Roughness";
        else if (requested.find("Metallic") != std::string::npos)
            semantic = "_Metallic";
        else if (requested.find("Normal") != std::string::npos)
            semantic = "_Normal";
        if (semantic.empty())
            return std::filesystem::path{};
        for (const auto &entry : std::filesystem::directory_iterator(folder)) {
            if (!entry.is_regular_file())
                continue;
            const std::string name = entry.path().filename().string();
            if (name.find(semantic) != std::string::npos)
                return entry.path();
        }
        return std::filesystem::path{};
    };
    std::filesystem::path directory = mtlPath.parent_path();
    for (int level = 0; level < 4 && !directory.empty(); ++level) {
        const std::filesystem::path reducedCandidate = directory / "textures_512" / fileName;
        if (std::filesystem::exists(reducedCandidate))
            return reducedCandidate;
        const std::filesystem::path packCandidate = directory / "512px Textures" / fileName;
        if (std::filesystem::exists(packCandidate))
            return packCandidate;
        if (const auto semantic = findSemanticTexture(directory / "512px Textures"); !semantic.empty())
            return semantic;
        const std::filesystem::path optimizedCandidate = directory / "textures_1k" / fileName;
        if (std::filesystem::exists(optimizedCandidate))
            return optimizedCandidate;
        const std::filesystem::path candidate = directory / "textures" / fileName;
        if (std::filesystem::exists(candidate))
            return candidate;
        directory = directory.parent_path();
    }
    if (std::filesystem::exists(mtlPath.parent_path() / sourcePath))
        return mtlPath.parent_path() / sourcePath;
    return {};
}

std::unordered_map<std::string, Material> loadMaterials(const std::filesystem::path &path) {
    std::unordered_map<std::string, Material> materials;
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Could not open MTL file: " << path.string() << '\n';
        return materials;
    }

    std::string line;
    std::string currentName;
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string command;
        stream >> command;
        if (command == "newmtl") {
            stream >> currentName;
            materials[currentName] = Material{};
        } else if (command == "Kd" && !currentName.empty()) {
            stream >> materials[currentName].diffuseColor.r >> materials[currentName].diffuseColor.g >>
                materials[currentName].diffuseColor.b;
        } else if (command == "Ks" && !currentName.empty()) {
            stream >> materials[currentName].specularColor.r >> materials[currentName].specularColor.g >>
                materials[currentName].specularColor.b;
        } else if (command == "Ns" && !currentName.empty()) {
            stream >> materials[currentName].shininess;
        } else if (command == "Pm" && !currentName.empty()) {
            stream >> materials[currentName].metallic;
            materials[currentName].hasAuthoredPbr = true;
        } else if (command == "Pr" && !currentName.empty()) {
            stream >> materials[currentName].roughness;
            materials[currentName].hasAuthoredPbr = true;
        } else if (command == "map_Kd" && !currentName.empty()) {
            std::string textureReference;
            std::getline(stream >> std::ws, textureReference);
            const std::filesystem::path texturePath = resolveTexturePath(path, textureReference);
            if (!texturePath.empty())
                materials[currentName].diffuseTexture = Texture::loadCached(texturePath);
            else
                std::cerr << "Could not resolve MTL texture reference: " << textureReference << '\n';
        } else if ((command == "map_Pm" || command == "map_Pr" || command == "map_AO" || command == "map_refl" ||
                    command == "map_Ns") &&
                   !currentName.empty()) {
            std::string textureReference;
            std::getline(stream >> std::ws, textureReference);
            const std::filesystem::path texturePath = resolveTexturePath(path, textureReference);
            if (texturePath.empty()) {
                std::cerr << "Could not resolve MTL texture reference: " << textureReference << '\n';
                continue;
            }
            std::shared_ptr<Texture> texture = Texture::loadCached(texturePath);
            if (command == "map_Pm" || command == "map_refl")
                materials[currentName].metallicTexture = std::move(texture);
            else if (command == "map_Pr" || command == "map_Ns")
                materials[currentName].roughnessTexture = std::move(texture);
            else
                materials[currentName].ambientOcclusionTexture = std::move(texture);
            materials[currentName].hasAuthoredPbr = true;
            if (materials[currentName].metallicTexture && materials[currentName].roughnessTexture &&
                materials[currentName].metallicTexture == materials[currentName].roughnessTexture)
                materials[currentName].packedOrmTexture = true;
        }
    }
    return materials;
}
} // namespace

std::shared_ptr<Model> Model::loadObj(const std::filesystem::path &path, [[maybe_unused]] bool useAuthoredPbr) {
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Could not open OBJ file: " << path.string() << '\n';
        return nullptr;
    }

    auto model = std::shared_ptr<Model>(new Model());
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texCoords;
    std::vector<glm::vec3> normals;
    std::unordered_map<std::string, Material> materials;
    MeshBuilder builder;
    builder.materialName = "__default__";
    materials[builder.materialName] = Material{};
    bool hasBounds = false;
    bool skipCurrentObject = false;
    std::string currentObjectName;

    auto flushMesh = [&]() {
        if (builder.indices.empty())
            return;

        std::vector<Component> components;
        const size_t triangleCount = builder.indices.size() / 3;
        if (path.stem() == "Office Props" || path.string().find("Office_Props_separated_OBJ") != std::string::npos) {
            // The Office Props export already separates geometry by object and
            // material.  Splitting every disconnected triangle island creates
            // thousands of tiny VAOs, delays the first frame, and is not
            // needed for its authored materials.
            Component component;
            component.triangles.reserve(triangleCount);
            for (size_t triangle = 0; triangle < triangleCount; ++triangle)
                component.triangles.push_back(static_cast<std::uint32_t>(triangle));
            for (const Vertex &vertex : builder.vertices) {
                component.boundsMin = glm::min(component.boundsMin, vertex.position);
                component.boundsMax = glm::max(component.boundsMax, vertex.position);
            }
            components.push_back(std::move(component));
        } else {
            DisjointSet connectivity(triangleCount);
            std::unordered_map<int, int> firstTriangleForPosition;
            for (size_t triangle = 0; triangle < triangleCount; ++triangle) {
                for (size_t corner = 0; corner < 3; ++corner) {
                    const std::uint32_t vertexIndex = builder.indices[triangle * 3 + corner];
                    const int sourcePosition = builder.sourcePositionIndices[vertexIndex];
                    const auto [found, inserted] =
                        firstTriangleForPosition.emplace(sourcePosition, static_cast<int>(triangle));
                    if (!inserted)
                        connectivity.unite(static_cast<int>(triangle), found->second);
                }
            }
            std::unordered_map<int, size_t> componentIndices;
            for (size_t triangle = 0; triangle < triangleCount; ++triangle) {
                const int root = connectivity.find(static_cast<int>(triangle));
                const auto [found, inserted] = componentIndices.emplace(root, components.size());
                if (inserted)
                    components.emplace_back();
                Component &component = components[found->second];
                component.triangles.push_back(static_cast<std::uint32_t>(triangle));
                for (size_t corner = 0; corner < 3; ++corner) {
                    const glm::vec3 &position = builder.vertices[builder.indices[triangle * 3 + corner]].position;
                    component.boundsMin = glm::min(component.boundsMin, position);
                    component.boundsMax = glm::max(component.boundsMax, position);
                }
            }
            std::sort(components.begin(), components.end(), [](const Component &left, const Component &right) {
                return left.triangles.size() > right.triangles.size();
            });
        }

        Material sourceMaterial;
        if (const auto material = materials.find(builder.materialName); material != materials.end())
            sourceMaterial = material->second;
        for (const Component &component : components) {
            ModelMesh mesh;
            mesh.material = sourceMaterial;
            // Legacy Cute Furniture assets do not carry useful source materials,
            // but Office Props has authored Kd/map_Kd data that must stay intact.
            if (path.stem() != "Office Props") {
                mesh.material.metallicTexture.reset();
                mesh.material.roughnessTexture.reset();
                mesh.material.ambientOcclusionTexture.reset();
                mesh.material.albedoTint = glm::vec3(1.0f);
                mesh.material.metallic = 0.0f;
                mesh.material.roughness = 0.55f;
                mesh.material.surfaceName = "legacy";
                mesh.material.hasAuthoredPbr = false;
            }
            mesh.materialName = builder.materialName + "." + mesh.material.surfaceName;
            mesh.objectName = builder.objectName;
            mesh.boundsMin = component.boundsMin;
            mesh.boundsMax = component.boundsMax;

            std::unordered_map<std::uint32_t, std::uint32_t> remappedVertices;
            for (const std::uint32_t triangle : component.triangles) {
                for (size_t corner = 0; corner < 3; ++corner) {
                    const std::uint32_t sourceVertex = builder.indices[triangle * 3 + corner];
                    remappedVertices.emplace(sourceVertex, static_cast<std::uint32_t>(remappedVertices.size()));
                }
            }

            std::vector<Vertex> vertices(remappedVertices.size());
            for (const auto &[sourceVertex, destinationVertex] : remappedVertices)
                vertices[destinationVertex] = builder.vertices[sourceVertex];
            std::vector<std::uint32_t> indices;
            indices.reserve(component.triangles.size() * 3);
            for (const std::uint32_t triangle : component.triangles)
                for (size_t corner = 0; corner < 3; ++corner)
                    indices.push_back(remappedVertices.at(builder.indices[triangle * 3 + corner]));
            mesh.mesh = std::make_shared<Mesh>(vertices, indices);
            model->meshes_.push_back(std::move(mesh));
        }
        builder = MeshBuilder{};
        builder.objectName = currentObjectName;
    };

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string command;
        stream >> command;
        if (command == "v") {
            glm::vec3 position;
            stream >> position.x >> position.y >> position.z;
            positions.push_back(position);
            if (!hasBounds) {
                model->boundsMin_ = model->boundsMax_ = position;
                hasBounds = true;
            } else {
                model->boundsMin_ = glm::min(model->boundsMin_, position);
                model->boundsMax_ = glm::max(model->boundsMax_, position);
            }
        } else if (command == "vt") {
            glm::vec2 texCoord;
            stream >> texCoord.x >> texCoord.y;
            texCoords.push_back(texCoord);
        } else if (command == "vn") {
            glm::vec3 normal;
            stream >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        } else if (command == "mtllib") {
            std::string materialFile;
            // OBJ permits whitespace in an MTL filename (for example
            // "mtllib Office Props.mtl"), so retain the full remainder.
            std::getline(stream >> std::ws, materialFile);
            const auto loadedMaterials = loadMaterials(path.parent_path() / materialFile);
            materials.insert(loadedMaterials.begin(), loadedMaterials.end());
        } else if (command == "usemtl" || command == "o" || command == "g") {
            std::string name;
            stream >> name;
            if (command == "usemtl") {
                flushMesh();
                builder.materialName = name;
                if (materials.find(name) == materials.end())
                    materials[name] = Material{};
            } else if (!builder.indices.empty()) {
                flushMesh();
                builder.materialName = "__default__";
            }
            if (command == "o") {
                skipCurrentObject = isOfficePropsBackdrop(path, name);
                currentObjectName = name;
                builder.objectName = name;
            }
        } else if (command == "f") {
            if (skipCurrentObject)
                continue;
            std::vector<FaceIndex> face;
            std::string token;
            while (stream >> token)
                face.push_back(parseFaceIndex(token, positions.size(), texCoords.size(), normals.size()));
            for (size_t i = 1; i + 1 < face.size(); ++i) {
                for (const FaceIndex &index : {face[0], face[i], face[i + 1]}) {
                    if (index.position < 0 || index.position >= static_cast<int>(positions.size()))
                        continue;
                    const std::string key = std::to_string(index.position) + "/" + std::to_string(index.texCoord) +
                                            "/" + std::to_string(index.normal);
                    const auto [found, inserted] =
                        builder.vertexIndices.emplace(key, static_cast<std::uint32_t>(builder.vertices.size()));
                    if (inserted) {
                        Vertex vertex{};
                        vertex.position = positions[index.position];
                        vertex.texCoord =
                            index.texCoord >= 0 && index.texCoord < static_cast<int>(texCoords.size())
                                ? glm::vec2(texCoords[index.texCoord].x, 1.0f - texCoords[index.texCoord].y)
                                : glm::vec2(0.0f);
                        vertex.normal = index.normal >= 0 && index.normal < static_cast<int>(normals.size())
                                            ? normals[index.normal]
                                            : glm::vec3(0.0f, 1.0f, 0.0f);
                        builder.vertices.push_back(vertex);
                        builder.sourcePositionIndices.push_back(index.position);
                    }
                    builder.indices.push_back(found->second);
                }
            }
        }
    }
    flushMesh();
    if (model->meshes_.empty()) {
        std::cerr << "OBJ contains no drawable faces: " << path.string() << '\n';
        return nullptr;
    }
    // Bounds should represent drawable geometry, not ignored presentation planes.
    model->boundsMin_ = model->meshes_.front().boundsMin;
    model->boundsMax_ = model->meshes_.front().boundsMax;
    for (const ModelMesh &modelMesh : model->meshes_) {
        model->boundsMin_ = glm::min(model->boundsMin_, modelMesh.boundsMin);
        model->boundsMax_ = glm::max(model->boundsMax_, modelMesh.boundsMax);
    }
    return model;
}

const std::vector<ModelMesh> &Model::meshes() const {
    return meshes_;
}
const glm::vec3 &Model::boundsMin() const {
    return boundsMin_;
}
const glm::vec3 &Model::boundsMax() const {
    return boundsMax_;
}
glm::vec3 Model::boundsSize() const {
    return boundsMax_ - boundsMin_;
}

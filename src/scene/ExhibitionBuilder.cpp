#include "scene/ExhibitionBuilder.h"

#include <filesystem>
#include <memory>

#include "geometry/PlaneGeometry.h"
#include "rendering/Mesh.h"
#include "rendering/Texture.h"
#include "scene/Camera.h"
#include "scene/Model.h"
#include "scene/Scene.h"

#ifndef FURNITURE_ASSET_DIR
#define FURNITURE_ASSET_DIR "assets"
#endif

#ifndef OFFICE_PROPS_ASSET_DIR
#define OFFICE_PROPS_ASSET_DIR "local-docs/office_props"
#endif

#ifndef INTERIOR_KIT_ASSET_DIR
#define INTERIOR_KIT_ASSET_DIR "local-docs/interior_kit_v1_obj_pbr"
#endif

#ifndef OFFICE_PROPS_SEPARATED_ASSET_DIR
#define OFFICE_PROPS_SEPARATED_ASSET_DIR "local-docs/Office_Props_separated_OBJ"
#endif

#ifndef FURNITURE_PACK_ASSET_DIR
#define FURNITURE_PACK_ASSET_DIR "local-docs/Furniture Pack OBJ"
#endif

namespace SceneAsset {
constexpr const char *CeilingLamp = "Spotlight.obj";
} // namespace SceneAsset

void ExhibitionBuilder::initialize(Scene &scene, Camera &camera) {
    buildRoom(scene, camera);
    buildFurniture(scene);
}

void ExhibitionBuilder::clear() {
    modelCache_.clear();
}

void ExhibitionBuilder::buildRoom(Scene &scene, Camera &camera) {
    camera.setMovementBounds({-5.75f, 0.10f, -4.75f}, {5.75f, 5.85f, 4.75f});
    const auto plane = std::make_shared<Mesh>(PlaneGeometry::createVertices(), PlaneGeometry::createIndices());
    const std::filesystem::path textureDirectory = std::filesystem::path(FURNITURE_ASSET_DIR) / "textures_1k";
    const auto floorTexture = Texture::loadCached(textureDirectory / "herringbone_parquet_diff_4k.jpg");
    const auto wallpaperTexture = Texture::loadCached(textureDirectory / "white_stucco_diff_4k.jpg");
    const auto addPlane = [&scene, &plane](const glm::vec3 &position, const glm::vec3 &rotation, const glm::vec3 &scale,
                                           const glm::vec3 &color, const std::shared_ptr<Texture> &texture,
                                           const glm::vec2 &tiling) {
        SceneObject &object = scene.addObject(plane, color);
        object.transform.position = position;
        object.transform.rotationDegrees = rotation;
        object.transform.scale = scale;
        object.diffuseTexture = texture;
        object.textureTint = color;
        object.textureTiling = tiling;
    };

    addPlane({0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {12.0f, 1.0f, 10.0f}, glm::vec3(1.0f), floorTexture, {6.0f, 5.0f});
    addPlane({0.0f, 6.0f, 0.0f}, {180.0f, 0.0f, 0.0f}, {12.0f, 1.0f, 10.0f}, glm::vec3(1.0f), wallpaperTexture,
             {6.0f, 5.0f});
    addPlane({-6.0f, 3.0f, 0.0f}, {0.0f, 0.0f, -90.0f}, {6.0f, 1.0f, 10.0f}, glm::vec3(1.0f), wallpaperTexture,
             {3.0f, 5.0f});
    addPlane({6.0f, 3.0f, 0.0f}, {0.0f, 0.0f, 90.0f}, {6.0f, 1.0f, 10.0f}, glm::vec3(1.0f), wallpaperTexture,
             {3.0f, 5.0f});
    addPlane({0.0f, 3.0f, -5.0f}, {90.0f, 0.0f, 0.0f}, {12.0f, 1.0f, 6.0f}, glm::vec3(1.0f), wallpaperTexture,
             {6.0f, 3.0f});
    addPlane({0.0f, 3.0f, 5.0f}, {-90.0f, 0.0f, 0.0f}, {12.0f, 1.0f, 6.0f}, glm::vec3(1.0f), wallpaperTexture,
             {6.0f, 3.0f});
    scene.objects()[0].name = "Floor";
    scene.objects()[1].name = "Ceiling";
    scene.objects()[2].name = "Left Wall";
    scene.objects()[3].name = "Right Wall";
    scene.objects()[4].name = "Back Wall";
    scene.objects()[5].name = "Front Wall";
}

void ExhibitionBuilder::buildFurniture(Scene &scene) {
    // Single authored layout: OBJ path, exported transform, and material live
    // together here. No separate saved-layout override is used.
    struct Placement {
        const char *asset;
        glm::vec3 position;
        glm::vec3 rotation;
        glm::vec3 scale;
        glm::vec3 tint;
        float metallic = 0.0f;
        float roughness = 0.55f;
        bool useTexture = true;
    };
    const Placement furniture[] = {
        {"sofas/sofa/sofa.obj",
         {-3.4504f, -0.00114208f, 3.85074f},
         {0.0f, 180.0f, 0.0f},
         glm::vec3(0.612703f),
         {0.95f, 0.96f, 1.0f}},
        {"tables/table5/Table5.obj",
         {-3.27f, -0.000264451f, 25.0752f},
         glm::vec3(0.0f),
         glm::vec3(1.06633f),
         {0.92f, 0.72f, 0.46f}},
        {"sofas/armchair/armchair.obj",
         {-5.00226f, -6.9216e-05f, 1.0249f},
         {0.0f, 46.2f, 0.0f},
         glm::vec3(0.487437f),
         {0.82f, 0.90f, 0.95f}},
        {"dressers and cabinets/bedside table 1/bedsideTable1.obj",
         {31.4455f, 0.0226861f, 1.02f},
         {0.0f, 90.0f, 0.0f},
         {2.46f, 3.46f, 3.57f},
         {0.75f, 0.46f, 0.25f}},
        {"tables/table6/Table6.obj",
         {-5.6f, 0.0246973f, 16.2425f},
         glm::vec3(0.0f),
         glm::vec3(0.6272f),
         {0.72f, 0.48f, 0.26f}},
        {"Kitchen/Cabinet with stove and oven/CabinetWithStoveAndOven.obj",
         {6.28422f, 0.000920097f, 0.345051f},
         {0.0f, 180.0f, 0.0f},
         glm::vec3(2.65924f),
         {0.88f, 0.88f, 0.84f}},
        {"Kitchen/Cupboard/Cupboard.obj",
         {5.99738f, 0.792358f, 2.04111f},
         {0.0f, 180.0f, 0.0f},
         {1.89f, 2.43f, 2.96f},
         {0.84f, 0.86f, 0.82f}},
        {"Kitchen/Cabinet with sink/CabinetWithSink.obj",
         {6.24787f, 0.000671422f, -6.04924f},
         {0.0f, 180.0f, 0.0f},
         glm::vec3(2.659f),
         {0.78f, 0.80f, 0.76f}},
        {"tables/table1/Table1.obj",
         {1.65f, 0.05357f, 23.0276f},
         glm::vec3(0.0f),
         glm::vec3(2.0f),
         {0.65f, 0.38f, 0.18f}},
        {"chairs/chair2/chair2.obj",
         {2.87935f, 1.7674f, -0.0410732f},
         {0.0f, -180.0f, 0.0f},
         glm::vec3(0.4f),
         {0.88f, 0.62f, 0.22f},
         1.0f,
         0.2f},
        {"chairs/chair3/chair3.obj",
         {2.2409f, 0.0f, 10.5683f},
         {0.0f, 180.0f, 0.0f},
         glm::vec3(2.34509f),
         {0.30f, 0.56f, 0.42f}},
        {"chairs/chair4/chair4.obj",
         {2.93068f, 1.77396f, -1.14082f},
         {0.0f, -180.0f, 0.0f},
         glm::vec3(0.4f),
         {0.62f, 0.42f, 0.22f},
         0.0f,
         0.85f},
        {"dressers and cabinets/dresser/dresser.obj",
         {-13.4529f, 0.011486f, -4.50676f},
         {0.0f, -90.0f, 0.0f},
         {0.86f, 1.81f, 1.4f},
         {0.48f, 0.30f, 0.16f}},
        {"dressers and cabinets/bedside table 2/bedsideTable2.obj",
         {2.87f, 1.80097f, -9.58377f},
         {0.0f, -180.0f, 0.0f},
         glm::vec3(0.8f),
         {0.56f, 0.36f, 0.18f},
         0.05f,
         0.32f},
        {"wardrobes/wardrobe1/wardrobe1.obj",
         {-27.4519f, 0.123496f, 20.1427f},
         {0.0f, -42.6f, 0.0f},
         glm::vec3(1.40414f),
         {0.44f, 0.28f, 0.14f}},
        {"tables/table3/Table3.obj",
         {2.81f, 0.00157963f, 21.8964f},
         glm::vec3(0.0f),
         {2.88f, 2.86f, 1.56518f},
         {0.48f, 0.30f, 0.16f}},
        {"chairs/chair1/chair1.obj",
         {2.25986f, 0.0419842f, 12.0174f},
         {0.0f, -180.0f, 0.0f},
         glm::vec3(2.3f),
         {0.22f, 0.30f, 0.34f}},
        {"dressers and cabinets/bedside table 1/bedsideTable1.obj",
         {-6.07974f, 0.00382701f, 19.5292f},
         {0.0f, -1.5f, 0.0f},
         {2.41f, 4.27f, 2.65f},
         {0.68f, 0.44f, 0.22f}},
        {"chairs/chair4/chair4.obj",
         {-0.421134f, 0.00111334f, 3.50526f},
         {0.0f, -150.3f, 0.0f},
         glm::vec3(1.38647f),
         {0.74f, 0.38f, 0.20f}},
        {"tables/table2/Table2.obj",
         {2.87f, 1.74312f, -0.54095f},
         glm::vec3(0.0f),
         glm::vec3(0.2f),
         {0.58f, 0.38f, 0.20f},
         0.0f,
         0.08f},
    };
    for (const Placement &placement : furniture) {
        const std::filesystem::path modelPath = std::filesystem::path(FURNITURE_PACK_ASSET_DIR) / placement.asset;
        const std::string cacheKey = modelPath.generic_string();
        std::shared_ptr<Model> model;
        if (const auto found = modelCache_.find(cacheKey); found != modelCache_.end())
            model = found->second;
        else {
            model = Model::loadObj(modelPath, false);
            if (model)
                modelCache_.emplace(cacheKey, model);
        }
        if (!model)
            continue;
        SceneObject &object = scene.addObject(model, glm::vec3(1.0f));
        object.name = std::filesystem::path(placement.asset).stem().string();
        object.textureTint = placement.tint;
        object.color = placement.tint;
        object.useDiffuseTexture = placement.useTexture;
        object.hasMaterialOverride = true;
        object.materialTint = placement.tint;
        object.materialMetallic = placement.metallic;
        object.materialRoughness = placement.roughness;
        object.transform.position = placement.position;
        object.transform.rotationDegrees = placement.rotation;
        object.transform.scale = placement.scale;
    }

    const auto lampModel = loadSpotlightModel();
    if (!lampModel)
        return;
    const glm::vec3 lampPositions[] = {
        {-3.0f, 5.55f, -2.3f}, {3.0f, 5.55f, -2.3f}, {-3.0f, 5.55f, 2.3f}, {3.0f, 5.55f, 2.3f}};
    for (const glm::vec3 &position : lampPositions) {
        Transform transform;
        transform.position = position;
        transform.rotationDegrees.x = 90.0f;
        transform.scale = glm::vec3(1.3f);
        scene.addLamp(lampModel, transform);
    }
}

std::shared_ptr<Model> ExhibitionBuilder::loadSpotlightModel() {
    constexpr const char *cacheKey = "spotlight/Spotlight.obj";
    if (const auto found = modelCache_.find(cacheKey); found != modelCache_.end())
        return found->second;

    const auto model =
        Model::loadObj(std::filesystem::path(FURNITURE_ASSET_DIR) / "models" / "spotlight" / SceneAsset::CeilingLamp);
    if (model)
        modelCache_.emplace(cacheKey, model);
    return model;
}

#include "Prefab.h"

#include <algorithm>
#include <string>
#include <vector>

#include "Actor/GameObject.h"
#include "Animation/AnimationClip.h"
#include "Animation/Animator.h"
#include "Logger.h"
#include "Scene/SceneBase.h"
#include "Utils/FileUtils.h"

namespace Feather2D {

namespace {
bool numberField(const cJSON *object, const char *key, float &out) {
    const cJSON *item = cJSON_GetObjectItem(object, key);
    if (!cJSON_IsNumber(item))
        return false;
    out = static_cast<float>(item->valuedouble);
    return true;
}
} // namespace

Ref<GameObject> SpawnGameObjectFromJSON(SceneBase &scene, const cJSON *objectJson,
                                        std::string *outName) {
    if (!cJSON_IsObject(objectJson))
        return nullptr;
    const cJSON *typeJson = cJSON_GetObjectItem(objectJson, "type");
    if (!cJSON_IsString(typeJson) || !typeJson->valuestring || !*typeJson->valuestring)
        return nullptr;
    const std::string typeName = typeJson->valuestring;

    const cJSON *nameJson = cJSON_GetObjectItem(objectJson, "name");
    const std::string objectName =
        (cJSON_IsString(nameJson) && nameJson->valuestring) ? nameJson->valuestring : "";

    Ref<GameObject> object = objectName.empty()
                                 ? scene.createGameObjectByType(typeName)
                                 : scene.createGameObjectByType(typeName, objectName);
    if (!object)
        return nullptr;

    const Vector2 oldPos = object->getPosition();
    const Vector2 oldSize = object->getSize();
    const Vector2 oldScale = object->getScale();
    float x = oldPos.x;
    float y = oldPos.y;
    numberField(objectJson, "x", x);
    numberField(objectJson, "y", y);
    object->setPosition(x, y);

    float width = oldSize.x;
    float height = oldSize.y;
    numberField(objectJson, "width", width);
    numberField(objectJson, "height", height);
    object->setSize(width, height);

    float scaleX = oldScale.x;
    float scaleY = oldScale.y;
    float uniformScale = 1.0f;
    if (numberField(objectJson, "scale", uniformScale)) {
        scaleX = uniformScale;
        scaleY = uniformScale;
    }
    numberField(objectJson, "scaleX", scaleX);
    numberField(objectJson, "scaleY", scaleY);
    object->setScale(scaleX, scaleY);

    float rotation = object->getRotation();
    numberField(objectJson, "rotation", rotation);
    object->setRotation(rotation);

    const cJSON *activeJson = cJSON_GetObjectItem(objectJson, "active");
    if (cJSON_IsBool(activeJson))
        object->setActive(cJSON_IsTrue(activeJson));

    const cJSON *colorJson = cJSON_GetObjectItem(objectJson, "color");
    if (cJSON_IsArray(colorJson) && cJSON_GetArraySize(colorJson) >= 3) {
        int channels[4] = {255, 255, 255, 255};
        const int count = std::min(4, cJSON_GetArraySize(colorJson));
        bool valid = true;
        for (int i = 0; i < count; ++i) {
            const cJSON *channel = cJSON_GetArrayItem(colorJson, i);
            if (!cJSON_IsNumber(channel)) {
                valid = false;
                break;
            }
            channels[i] = std::clamp(static_cast<int>(channel->valuedouble), 0, 255);
        }
        if (valid) {
            object->setColor({static_cast<unsigned char>(channels[0]),
                              static_cast<unsigned char>(channels[1]),
                              static_cast<unsigned char>(channels[2]),
                              static_cast<unsigned char>(channels[3])});
        }
    }

    // Legacy shorthand: "animator": { "clipsFile": ..., "clips": ..., "play": ... }
    const cJSON *animatorJson = cJSON_GetObjectItem(objectJson, "animator");
    if (cJSON_IsObject(animatorJson)) {
        if (auto *animator = object->addComponent<Animator>()) {
            if (!animator->loadFromJSON(animatorJson))
                FEATHER2D_LOG_WARNING("Prefab 动画组件配置加载失败");
        }
    }

    // Generic components:
    // "components": [
    //   { "type": "Animator", "properties": { ... } },
    //   { "type": "SpriteRenderer", "properties": { ... } }
    // ]
    const cJSON *componentsJson = cJSON_GetObjectItem(objectJson, "components");
    if (cJSON_IsArray(componentsJson)) {
        const cJSON *desc = nullptr;
        cJSON_ArrayForEach(desc, componentsJson) {
            if (!cJSON_IsObject(desc))
                continue;
            const cJSON *typeJson = cJSON_GetObjectItem(desc, "type");
            if (!cJSON_IsString(typeJson) || !typeJson->valuestring ||
                !*typeJson->valuestring)
                continue;
            auto component =
                ClassFactory<Component>::Instance().Create(typeJson->valuestring);
            if (!component) {
                FEATHER2D_LOG_WARNING("Prefab 未注册组件类型：%s", typeJson->valuestring);
                continue;
            }
            auto *attached =
                object->addComponent(std::shared_ptr<Component>(std::move(component)));
            if (!attached)
                continue;
            const cJSON *properties = cJSON_GetObjectItem(desc, "properties");
            const cJSON *config = cJSON_IsObject(properties) ? properties : desc;
            if (!attached->loadFromJSON(config))
                FEATHER2D_LOG_WARNING("Prefab 组件配置加载失败：%s", typeJson->valuestring);
        }
    }

    if (outName)
        *outName = object->getName();
    return object;
}

int LoadObjectsFromJSON(SceneBase &scene, const cJSON *root) {
    const cJSON *array = nullptr;
    if (cJSON_IsArray(root)) {
        array = root;
    } else if (cJSON_IsObject(root)) {
        array = cJSON_GetObjectItem(root, "objects");
        if (!cJSON_IsArray(array))
            return -1;
    } else {
        return -1;
    }

    int spawned = 0;
    const cJSON *item = nullptr;
    cJSON_ArrayForEach(item, array) {
        if (SpawnGameObjectFromJSON(scene, item))
            ++spawned;
        else
            FEATHER2D_LOG_WARNING("Prefab 对象创建失败");
    }
    return spawned;
}

int LoadSceneJSON(SceneBase &scene, const std::string &path) {
    cJSON *root = FileUtils::LoadJSON(path);
    if (!root)
        return -1;
    const int result = LoadObjectsFromJSON(scene, root);
    cJSON_Delete(root);
    return result;
}

cJSON *SerializeGameObjectToJSON(const GameObject &object) {
    cJSON *json = cJSON_CreateObject();
    const std::string typeName(object.getTypeName());
    cJSON_AddStringToObject(json, "type", typeName.c_str());
    cJSON_AddStringToObject(json, "name", object.getName().c_str());
    cJSON_AddNumberToObject(json, "x", object.getPosition().x);
    cJSON_AddNumberToObject(json, "y", object.getPosition().y);
    cJSON_AddNumberToObject(json, "width", object.getSize().x);
    cJSON_AddNumberToObject(json, "height", object.getSize().y);
    cJSON_AddNumberToObject(json, "scaleX", object.getScale().x);
    cJSON_AddNumberToObject(json, "scaleY", object.getScale().y);
    cJSON_AddNumberToObject(json, "rotation", object.getRotation());
    cJSON_AddBoolToObject(json, "active", object.isActive());

    const Color color = object.getColor();
    cJSON *colorJson = cJSON_CreateArray();
    for (int channel : {static_cast<int>(color.r), static_cast<int>(color.g),
                        static_cast<int>(color.b), static_cast<int>(color.a)}) {
        cJSON_AddItemToArray(colorJson, cJSON_CreateNumber(channel));
    }
    cJSON_AddItemToObject(json, "color", colorJson);

    cJSON *componentsJson = cJSON_CreateArray();
    for (const auto &component : object.getComponents()) {
        if (!component)
            continue;
        cJSON *properties = component->saveToJSON();
        if (!properties)
            continue;
        cJSON *desc = cJSON_CreateObject();
        cJSON_AddStringToObject(desc, "type", component->getTypeName());
        cJSON_AddItemToObject(desc, "properties", properties);
        cJSON_AddItemToArray(componentsJson, desc);
    }
    if (cJSON_GetArraySize(componentsJson) > 0)
        cJSON_AddItemToObject(json, "components", componentsJson);
    else
        cJSON_Delete(componentsJson);
    return json;
}

cJSON *SerializeSceneToJSON(const SceneBase &scene) {
    cJSON *root = cJSON_CreateObject();
    cJSON *objects = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "objects", objects);

    std::vector<std::string> names;
    names.reserve(scene.getGameObjects().size());
    for (const auto &entry : scene.getGameObjects()) {
        if (entry.second)
            names.push_back(entry.first);
    }
    std::sort(names.begin(), names.end());
    for (const auto &name : names) {
        const auto it = scene.getGameObjects().find(name);
        if (it == scene.getGameObjects().end() || !it->second)
            continue;
        cJSON_AddItemToArray(objects, SerializeGameObjectToJSON(*it->second));
    }
    return root;
}

bool SaveSceneJSON(const SceneBase &scene, const std::string &path) {
    cJSON *root = SerializeSceneToJSON(scene);
    if (!root)
        return false;
    const bool ok = FileUtils::SaveJSON(path, root, true);
    cJSON_Delete(root);
    return ok;
}

} // namespace Feather2D

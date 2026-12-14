//
// Data-driven GameObject spawning and scene (de)serialization using JSON.
//

#ifndef FEATHER2D_PREFAB_H
#define FEATHER2D_PREFAB_H

#include <string>

#include "DefType.h"
#include "cJSON.h"

namespace Feather2D {

    class GameObject;
    class SceneBase;

    // Spawns one GameObject described by JSON:
    // {
    //   "type": "Enemy", "name": "Enemy_01",          // name optional
    //   "x": 300, "y": 200, "width": 32, "height": 32,
    //   "scaleX": 1, "scaleY": 1, "rotation": 0,
    //   "active": true, "color": [255, 255, 255, 255],
    //   "animator": { "clipsFile": "...", "clips": {...}, "play": "idle", "speed": 1 }
    // }
    // Returns nullptr when the type is unregistered or creation/init fails.
    Ref<GameObject> SpawnGameObjectFromJSON(SceneBase &scene, const cJSON *objectJson,
                                            std::string *outName = nullptr);

    // root may be an array of object descriptors or an object containing
    // an "objects" array. Returns the number spawned, or -1 if root is invalid.
    int LoadObjectsFromJSON(SceneBase &scene, const cJSON *root);
    // Returns the number spawned, or -1 if the file cannot be loaded.
    int LoadSceneJSON(SceneBase &scene, const std::string &path);

    // Caller owns the returned cJSON* (delete with cJSON_Delete).
    cJSON *SerializeGameObjectToJSON(const GameObject &object);
    cJSON *SerializeSceneToJSON(const SceneBase &scene);
    bool SaveSceneJSON(const SceneBase &scene, const std::string &path);

} // namespace Feather2D

#endif // FEATHER2D_PREFAB_H

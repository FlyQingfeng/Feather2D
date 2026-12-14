//
// Created by Administrator on 2025/11/29.
//
#include "GameObjctTypeRegistry.h"
#include <unordered_map>
#include <mutex>
namespace Feather2D::game_object {
    namespace {
        GameTypeId next_id = 1;
        std::unordered_map<std::string_view, GameTypeId> name_to_id;
        std::mutex reg_mutex;
    }

    GameTypeId registerType(std::string_view name) {
        std::lock_guard lock(reg_mutex);
        if (auto it = name_to_id.find(name); it != name_to_id.end()) {
            return it->second;
        }
        GameTypeId id = next_id++;
        name_to_id[name] = id;
        return id;
    }
}
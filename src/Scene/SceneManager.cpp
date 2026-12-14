#include "SceneManager.h"

#include <algorithm>

#include "Logger.h"

namespace Feather2D {

SceneManager &SceneManager::Instance() {
    static SceneManager instance;
    return instance;
}

SceneManager::~SceneManager() {
    pending_.clear();
    destroyAll();
}

void SceneManager::PushScene(ScenePtr scene) {
    pending_.push_back({PendingType::Push, std::move(scene), nullptr});
}

void SceneManager::PushScene(SceneFactory factory) {
    pending_.push_back({PendingType::Push, nullptr, std::move(factory)});
}

void SceneManager::PopScene() {
    pending_.push_back({PendingType::Pop, nullptr, nullptr});
}

void SceneManager::ReplaceScene(ScenePtr scene) {
    pending_.push_back({PendingType::Replace, std::move(scene), nullptr});
}

void SceneManager::ReplaceScene(SceneFactory factory) {
    pending_.push_back({PendingType::Replace, nullptr, std::move(factory)});
}

void SceneManager::ClearScenes() {
    pending_.push_back({PendingType::Clear, nullptr, nullptr});
}

void SceneManager::ApplyPending() {
    while (!pending_.empty()) {
        PendingOp op = std::move(pending_.front());
        pending_.pop_front();
        ScenePtr target = op.scene;
        if (!target && op.factory)
            target = op.factory();

        switch (op.type) {
        case PendingType::Push:
            applyPush(std::move(target));
            break;
        case PendingType::Pop:
            destroyTop();
            break;
        case PendingType::Replace:
            applyReplace(std::move(target));
            break;
        case PendingType::Clear:
            destroyAll();
            break;
        }
    }
}

void SceneManager::applyPush(ScenePtr scene) {
    if (!scene)
        return;
    if (std::find(scenes_.begin(), scenes_.end(), scene) != scenes_.end()) {
        FEATHER2D_LOG_WARNING("场景已在栈中，忽略重复 PushScene");
        return;
    }
    if (!scene->init()) {
        FEATHER2D_LOG_ERROR("场景初始化失败，忽略 PushScene");
        return;
    }
    scenes_.push_back(std::move(scene));
}

void SceneManager::applyReplace(ScenePtr scene) {
    if (!scene)
        return;
    if (!scene->init()) {
        FEATHER2D_LOG_ERROR("场景初始化失败，保留原场景");
        return;
    }
    if (!scenes_.empty()) {
        scenes_.back()->destroy();
        scenes_.pop_back();
    }
    scenes_.push_back(std::move(scene));
}

void SceneManager::destroyTop() {
    if (scenes_.empty())
        return;
    scenes_.back()->destroy();
    scenes_.pop_back();
}

void SceneManager::destroyAll() {
    while (!scenes_.empty()) {
        scenes_.back()->destroy();
        scenes_.pop_back();
    }
}

void SceneManager::Update(double deltaTime) {
    ApplyPending();
    if (!scenes_.empty())
        scenes_.back()->update(deltaTime);
}

void SceneManager::Render() {
    for (auto &scene : scenes_) {
        if (scene)
            scene->render();
    }
}

SceneManager::ScenePtr SceneManager::GetCurrentScene() const {
    return scenes_.empty() ? nullptr : scenes_.back();
}

SceneManager::ScenePtr SceneManager::GetScene(std::size_t index) const {
    if (index >= scenes_.size())
        return nullptr;
    return scenes_[index];
}

} // namespace Feather2D

//
// Created by Administrator on 2026/2/19.
//

#include "SceneBase.h"
#include "Actor/GameObject.h"
#include "Actor/Actor.h"
#include "Logger.h"

Feather2D::SceneBase::SceneBase() = default;

void Feather2D::SceneBase::registerTypeCount(std::string_view type_name) {
    ++gameObjectTypeNumMap_[std::string(type_name)];
}

void Feather2D::SceneBase::unregisterTypeCount(std::string_view type_name) {
    auto it = gameObjectTypeNumMap_.find(std::string(type_name));
    if (it == gameObjectTypeNumMap_.end())
        return;
    if (--it->second <= 0)
        gameObjectTypeNumMap_.erase(it);
}

Ref<Feather2D::GameObject> Feather2D::SceneBase::createGameObjectByType(const std::string &type_name) {
    if (type_name.empty())
        return nullptr;
    for (int n = 1;; ++n) {
        std::string candidate = type_name + std::to_string(n);
        if (gamObjects_.find(candidate) == gamObjects_.end())
            return createGameObjectByType(type_name, candidate);
    }
}

Ref<Feather2D::GameObject> Feather2D::SceneBase::createGameObjectByType(const std::string &type_name,
                                                                  const std::string &name) {
    if (type_name.empty() || name.empty() || gamObjects_.find(name) != gamObjects_.end())
        return nullptr;
    Ref<GameObject> obj = ClassFactory<GameObject>::Instance().Create(type_name);
    if (!obj)
        return nullptr;
    obj->setName(name);
    if (!obj->init()) {
        obj->destroy();
        return nullptr;
    }
    gamObjects_[name] = obj;
    registerTypeCount(type_name);
    return obj;
}

bool Feather2D::SceneBase::destroyGameObject(const std::string &name) {
    auto it = gamObjects_.find(name);
    if (it == gamObjects_.end())
        return false;
    auto obj = it->second;
    gamObjects_.erase(it);
    if (obj) {
        unregisterTypeCount(obj->getTypeName());
        // destroy() is idempotent in the base class and releases subclass resources.
        obj->destroy();
    }
    return true;
}

bool Feather2D::SceneBase::destroyGameObject(Ref<GameObject> obj) {
    if (!obj)
        return false;
    return destroyGameObject(obj->getName());
}

bool Feather2D::SceneBase::init() {
    return true;
}

void Feather2D::SceneBase::update(double deltaTime) {
    // Snapshot so creating/destroying objects during object updates is safe.
    std::vector<Ref<GameObject>> objects;
    objects.reserve(gamObjects_.size());
    for (auto &entry : gamObjects_)
        objects.push_back(entry.second);

    for (auto &obj : objects) {
        if (!obj || !obj->isActive() || obj->isMarkedForDestroy())
            continue;
        obj->update(static_cast<float>(deltaTime));
    }

    // Remove objects that requested destruction during update.
    std::vector<std::string> dead;
    for (auto &entry : gamObjects_) {
        if (!entry.second || entry.second->isMarkedForDestroy())
            dead.push_back(entry.first);
    }
    for (auto &name : dead)
        destroyGameObject(name);
}

void Feather2D::SceneBase::render() {
    for (auto &entry : gamObjects_) {
        auto &obj = entry.second;
        if (obj && obj->isActive() && !obj->isMarkedForDestroy())
            obj->render();
    }
}

void Feather2D::SceneBase::destroy() {
    for (auto &entry : gamObjects_) {
        if (entry.second && !entry.second->isMarkedForDestroy())
            entry.second->destroy();
    }
    gamObjects_.clear();
    gameObjectTypeNumMap_.clear();
    player_.reset();
}

Feather2D::SceneBase::~SceneBase() {
    // Qualified call: derived destructors have already run.
    SceneBase::destroy();
}

int Feather2D::SceneBase::getGameObjectNum() {
    return static_cast<int>(gamObjects_.size());
}

int Feather2D::SceneBase::getGameObjectNum(const std::string &type_name) {
    auto it = gameObjectTypeNumMap_.find(type_name);
    return it == gameObjectTypeNumMap_.end() ? 0 : it->second;
}

Ref<Feather2D::GameObject> Feather2D::SceneBase::findGameObject(const std::string &name) const {
    auto it = gamObjects_.find(name);
    return it == gamObjects_.end() ? nullptr : it->second;
}

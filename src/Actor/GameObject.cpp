// Feather2D/src/Core/GameObject.cpp
#include "GameObject.h"
#include "raylib.h"
#include "Scene/SceneBase.h"
#include <iostream>

namespace Feather2D {

GameObject::GameObject()
    :GameObject({0,0})
{

}

GameObject::GameObject(Vector2 pos)
    : name_("")
    , position_(pos)
    , size_{1.0f, 1.0f}
    , scale_{1.0f, 1.0f}
    , rotation_(0.0f)
    , color_(WHITE)
    , active_(true)
    , markedForDestroy_(false)
    , transform_({1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1})  // 单位矩阵
{
#ifdef FEATHER2D_DEBUG
    FEATHER2D_LOG_DEBUG("[GameObject] Created: %s", name_.c_str());
#endif
}

GameObject::~GameObject() {
    for (auto& component : components_) {
        if (component && !component->isMarkedForRemoval()) {
            component->markedForRemoval_ = true;
            component->destroy();
        }
        if (component)
            component->owner_ = nullptr;
    }
    components_.clear();
#ifdef FEATHER2D_DEBUG
    FEATHER2D_LOG_DEBUG("[GameObject] Destroyed: %s", name_.c_str());
#endif
}

// ============ 初始化 ============
bool GameObject::init() {
#ifdef FEATHER2D_DEBUG
    FEATHER2D_LOG_DEBUG("[GameObject] Init: %s", name_.c_str());
#endif
    return true;
}

// ============ 更新 ============
void GameObject::update(float deltaTime) {
    updateComponents(deltaTime);
}

Component *GameObject::addComponent(std::shared_ptr<Component> component) {
    if (!component || component->owner_)
        return nullptr;
    component->owner_ = this;
    if (!component->init()) {
        component->owner_ = nullptr;
        return nullptr;
    }
    Component *raw = component.get();
    components_.push_back(std::move(component));
    return raw;
}

void GameObject::updateComponents(float deltaTime) {
    // Snapshot keeps components alive if one removes itself/another during update.
    auto snapshot = components_;
    for (auto& component : snapshot) {
        if (!component || !component->isEnabled() || component->isMarkedForRemoval() ||
            component->getOwner() != this)
            continue;
        component->update(deltaTime);
    }
}

// ============ 渲染 ============
void GameObject::render() {
    if (!active_) return;

    // 基类绘制一个矩形表示对象
    DrawRectangleRec(getBounds(), color_);
    renderComponents();

#ifdef FEATHER2D_DEBUG
    // Debug 模式绘制边界框
    DrawRectangleLinesEx(getBounds(), 1, GREEN);
#endif
}

void GameObject::renderComponents() {
    for (auto& component : components_) {
        if (component && component->isEnabled() && !component->isMarkedForRemoval() &&
            component->getOwner() == this)
            component->render();
    }
}

bool GameObject::removeComponent(Component* component) {
    if (!component)
        return false;
    for (auto it = components_.begin(); it != components_.end(); ++it) {
        if (it->get() == component) {
            auto owned = *it;
            components_.erase(it);
            owned->markedForRemoval_ = true;
            owned->destroy();
            owned->owner_ = nullptr;
            return true;
        }
    }
    return false;
}

// ============ 销毁 ============
void GameObject::destroy() {
    if (markedForDestroy_)
        return;
    markedForDestroy_ = true;
    auto snapshot = std::move(components_);
    components_.clear();
    for (auto& component : snapshot) {
        if (component && !component->isMarkedForRemoval()) {
            component->markedForRemoval_ = true;
            component->destroy();
        }
        if (component)
            component->owner_ = nullptr;
    }
#ifdef FEATHER2D_DEBUG
    FEATHER2D_LOG_DEBUG("[GameObject] Destroy: %s", name_.c_str());
#endif
}

// ============ 变换 ============
void GameObject::translate(float dx, float dy) {
    position_.x += dx;
    position_.y += dy;
}

void GameObject::scale(float sx, float sy) {
    // Size is the unscaled design size; getBounds() applies scale_ once.
    scale_.x *= sx;
    scale_.y *= sy;
}

// ============ 碰撞 ============
Rectangle GameObject::getBounds() const {
    return {
        position_.x,
        position_.y,
        size_.x * scale_.x,
        size_.y * scale_.y
    };
}

bool GameObject::checkCollision(const GameObject* other) const {
    if (!other || !active_ || !other->active_) {
        return false;
    }

    Rectangle myBounds = getBounds();
    Rectangle otherBounds = other->getBounds();

    return CheckCollisionRecs(myBounds, otherBounds);
}

} // namespace Feather2D
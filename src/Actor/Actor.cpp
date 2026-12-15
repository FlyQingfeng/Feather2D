//
// Created by Administrator on 2026/2/19.
//

#include "Actor.h"
#include "raylib.h"

namespace Feather2D {
    bool Actor::init() {
        return GameObject::init();
    }

    void Actor::update(float deltaTime) {
        GameObject::update(deltaTime);
    }

    void Actor::render() {
        if (!isActive()) return;
        GameObject::render();
        if (texture_.id!=0) {
            DrawTextureEx( texture_, getPosition(), getRotation(), 1, getColor());
        }
    }

    void Actor::destroy() {
        GameObject::destroy();
    }
}
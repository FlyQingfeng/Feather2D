#include "SceneEditor.h"

#include <cmath>

#include "Actor/GameObject.h"
#include "Graphics/Renderer.h"

namespace Feather2D {

namespace {
bool pointInRect(Vector2 point, const Rectangle &rect) {
    return point.x >= rect.x && point.x <= rect.x + rect.width && point.y >= rect.y &&
           point.y <= rect.y + rect.height;
}
} // namespace

SceneEditor::SceneEditor(SceneBase *scene) : scene_(scene) {}

void SceneEditor::setScene(SceneBase *scene) {
    scene_ = scene;
    clearSelection();
}

void SceneEditor::setViewportSize(int width, int height) {
    if (width > 0)
        viewportWidth_ = width;
    if (height > 0)
        viewportHeight_ = height;
}

void SceneEditor::setGridSize(float size) {
    if (size > 0.0f)
        gridSize_ = size;
}

Vector2 SceneEditor::applySnap(Vector2 position) const {
    if (!snapEnabled_ || !(gridSize_ > 0.0f))
        return position;
    return {std::round(position.x / gridSize_) * gridSize_,
            std::round(position.y / gridSize_) * gridSize_};
}

GameObject *SceneEditor::getSelectedObject() const {
    if (!scene_ || selectedName_.empty())
        return nullptr;
    return scene_->findGameObject(selectedName_).get();
}

void SceneEditor::clearSelection() {
    selectedName_.clear();
    dragging_ = false;
    dragOffset_ = {0, 0};
}

void SceneEditor::selectGameObject(const std::string &name) {
    if (!scene_ || name.empty() || !scene_->findGameObject(name)) {
        clearSelection();
        return;
    }
    selectedName_ = name;
    dragging_ = false;
    dragOffset_ = {0, 0};
}

void SceneEditor::update(const EditorInput &input) {
    mouseWorld_ = CameraScreenToWorld(input.mouseScreen, camera_, viewportWidth_, viewportHeight_);
    if (!scene_)
        return;
    if (!selectedName_.empty() && !getSelectedObject())
        clearSelection();

    if (input.deselectPressed)
        clearSelection();
    if (input.deletePressed)
        deleteSelected();

    if (input.leftPressed) {
        GameObject *hit = nullptr;
        for (const auto &entry : scene_->getGameObjects()) {
            const auto &object = entry.second;
            if (!object || !object->isActive() || object->isMarkedForDestroy())
                continue;
            if (pointInRect(mouseWorld_, object->getBounds())) {
                hit = object.get();
                break;
            }
        }
        if (hit) {
            selectedName_ = hit->getName();
            dragging_ = true;
            dragOffset_ = {mouseWorld_.x - hit->getPosition().x,
                           mouseWorld_.y - hit->getPosition().y};
        } else {
            clearSelection();
        }
    }

    if (dragging_ && input.leftDown && !input.leftPressed) {
        if (GameObject *selected = getSelectedObject()) {
            const Vector2 target{mouseWorld_.x - dragOffset_.x, mouseWorld_.y - dragOffset_.y};
            selected->setPosition(applySnap(target));
        }
    } else if (dragging_ && (input.leftReleased || !input.leftDown)) {
        dragging_ = false;
    }
}

bool SceneEditor::setSelectedPosition(Vector2 position) {
    GameObject *selected = getSelectedObject();
    if (!selected)
        return false;
    selected->setPosition(applySnap(position));
    return true;
}

bool SceneEditor::moveSelected(float dx, float dy) {
    GameObject *selected = getSelectedObject();
    if (!selected)
        return false;
    const Vector2 current = selected->getPosition();
    selected->setPosition(applySnap({current.x + dx, current.y + dy}));
    return true;
}

bool SceneEditor::deleteSelected() {
    if (!scene_ || selectedName_.empty())
        return false;
    const bool removed = scene_->destroyGameObject(selectedName_);
    clearSelection();
    return removed;
}

void SceneEditor::render() const {
    GameObject *selected = getSelectedObject();
    if (!selected)
        return;
    Renderer::DrawRectangleLinesEx(selected->getBounds(), 2.0f, YELLOW);
}

} // namespace Feather2D

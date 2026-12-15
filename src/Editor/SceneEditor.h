//
// Lightweight runtime scene editor: selection, dragging, grid snapping and
// deletion of GameObjects in a SceneBase. Input is decoupled for testing.
//

#ifndef FEATHER2D_SCENEEDITOR_H
#define FEATHER2D_SCENEEDITOR_H

#include <string>

#include "Graphics/CameraUtils.h"
#include "Scene/SceneBase.h"
#include "FeatherTypes.h"

namespace Feather2D {

    struct EditorInput {
        Vector2 mouseScreen{0, 0};
        bool leftDown = false;
        bool leftPressed = false;
        bool leftReleased = false;
        bool deletePressed = false;
        bool deselectPressed = false;
    };

    class SceneEditor {
    public:
        explicit SceneEditor(SceneBase *scene = nullptr);

        void setScene(SceneBase *scene);
        SceneBase *getScene() const { return scene_; }

        void setCamera(const Camera2D &camera) { camera_ = camera; }
        const Camera2D &getCamera() const { return camera_; }
        void setViewportSize(int width, int height);
        int getViewportWidth() const { return viewportWidth_; }
        int getViewportHeight() const { return viewportHeight_; }

        void setGridSize(float size);
        float getGridSize() const { return gridSize_; }
        void setSnapEnabled(bool enabled) { snapEnabled_ = enabled; }
        bool isSnapEnabled() const { return snapEnabled_; }

        void update(const EditorInput &input);

        void selectGameObject(const std::string &name);
        void clearSelection();
        const std::string &getSelectedName() const { return selectedName_; }
        GameObject *getSelectedObject() const;

        bool setSelectedPosition(Vector2 position);
        bool moveSelected(float dx, float dy);
        bool deleteSelected();

        bool isDragging() const { return dragging_; }
        Vector2 getMouseWorld() const { return mouseWorld_; }

        // Draws the selection outline in world space. Call inside BeginMode2D(camera).
        void render() const;

    private:
        Vector2 applySnap(Vector2 position) const;

        SceneBase *scene_ = nullptr;
        std::string selectedName_;
        Camera2D camera_{{0, 0}, {0, 0}, 0.0f, 1.0f};
        int viewportWidth_ = 1200;
        int viewportHeight_ = 600;
        float gridSize_ = 16.0f;
        bool snapEnabled_ = true;
        bool dragging_ = false;
        Vector2 dragOffset_{0, 0};
        Vector2 mouseWorld_{0, 0};
    };

} // namespace Feather2D

#endif // FEATHER2D_SCENEEDITOR_H

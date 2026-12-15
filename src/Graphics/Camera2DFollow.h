//
// Camera2D follow helper with deadzone, smoothing and world bounds clamping.
//

#ifndef FEATHER2D_CAMERA2DFOLLOW_H
#define FEATHER2D_CAMERA2DFOLLOW_H

#include "FeatherTypes.h"

namespace Feather2D {

    class Camera2DFollow {
    public:
        Camera2DFollow() = default;
        explicit Camera2DFollow(const Camera2D &camera) : camera_(camera) {}

        void setCamera(const Camera2D &camera) { camera_ = camera; }
        const Camera2D &getCamera() const { return camera_; }
        Camera2D &getCameraMutable() { return camera_; }

        void setViewportSize(int width, int height);
        int getViewportWidth() const { return viewportWidth_; }
        int getViewportHeight() const { return viewportHeight_; }

        // 0 = snap immediately; larger values follow faster.
        void setFollowSharpness(float sharpness);
        float getFollowSharpness() const { return sharpness_; }

        // Target may move freely inside this box centered on the camera.
        void setDeadzoneSize(Vector2 size);
        Vector2 getDeadzoneSize() const { return deadzoneSize_; }

        // Clamps the camera target so the viewport stays inside bounds.
        void setBounds(Rectangle bounds);
        void clearBounds();
        bool hasBounds() const { return boundsEnabled_; }
        Rectangle getBounds() const { return bounds_; }

        void snapTo(Vector2 target);
        void follow(Vector2 target, float deltaTime);

        Rectangle getViewRect() const;

    private:
        Vector2 clampTarget(Vector2 target) const;

        Camera2D camera_{{0, 0}, {0, 0}, 0.0f, 1.0f};
        int viewportWidth_ = 1200;
        int viewportHeight_ = 600;
        Vector2 deadzoneSize_{0, 0};
        Rectangle bounds_{0, 0, 0, 0};
        bool boundsEnabled_ = false;
        float sharpness_ = 0.0f;
    };

} // namespace Feather2D

#endif // FEATHER2D_CAMERA2DFOLLOW_H

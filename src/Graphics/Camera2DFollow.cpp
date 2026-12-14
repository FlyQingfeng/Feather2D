#include "Camera2DFollow.h"

#include <algorithm>
#include <cmath>

#include "Graphics/CameraUtils.h"

namespace Feather2D {

void Camera2DFollow::setViewportSize(int width, int height) {
    if (width > 0)
        viewportWidth_ = width;
    if (height > 0)
        viewportHeight_ = height;
}

void Camera2DFollow::setFollowSharpness(float sharpness) {
    sharpness_ = sharpness > 0.0f ? sharpness : 0.0f;
}

void Camera2DFollow::setDeadzoneSize(Vector2 size) {
    deadzoneSize_.x = size.x > 0.0f ? size.x : 0.0f;
    deadzoneSize_.y = size.y > 0.0f ? size.y : 0.0f;
}

void Camera2DFollow::setBounds(Rectangle bounds) {
    bounds_ = bounds;
    boundsEnabled_ = true;
    camera_.target = clampTarget(camera_.target);
}

void Camera2DFollow::clearBounds() {
    boundsEnabled_ = false;
}

Vector2 Camera2DFollow::clampTarget(Vector2 target) const {
    if (!boundsEnabled_)
        return target;
    const float zoom = camera_.zoom > 0.0f ? camera_.zoom : 1.0f;
    const float halfWidth = static_cast<float>(viewportWidth_) * 0.5f / zoom;
    const float halfHeight = static_cast<float>(viewportHeight_) * 0.5f / zoom;

    float x = target.x;
    float y = target.y;
    if (bounds_.width <= halfWidth * 2.0f) {
        x = bounds_.x + bounds_.width * 0.5f;
    } else {
        x = std::clamp(x, bounds_.x + halfWidth, bounds_.x + bounds_.width - halfWidth);
    }
    if (bounds_.height <= halfHeight * 2.0f) {
        y = bounds_.y + bounds_.height * 0.5f;
    } else {
        y = std::clamp(y, bounds_.y + halfHeight, bounds_.y + bounds_.height - halfHeight);
    }
    return {x, y};
}

void Camera2DFollow::snapTo(Vector2 target) {
    camera_.target = clampTarget(target);
}

void Camera2DFollow::follow(Vector2 target, float deltaTime) {
    Vector2 desired = camera_.target;
    if (deadzoneSize_.x > 0.0f || deadzoneSize_.y > 0.0f) {
        const float halfW = deadzoneSize_.x * 0.5f;
        const float halfH = deadzoneSize_.y * 0.5f;
        if (target.x < desired.x - halfW)
            desired.x = target.x + halfW;
        else if (target.x > desired.x + halfW)
            desired.x = target.x - halfW;
        if (target.y < desired.y - halfH)
            desired.y = target.y + halfH;
        else if (target.y > desired.y + halfH)
            desired.y = target.y - halfH;
    } else {
        desired = target;
    }
    desired = clampTarget(desired);

    if (sharpness_ <= 0.0f || !(deltaTime > 0.0f)) {
        camera_.target = desired;
        return;
    }
    const float alpha = 1.0f - std::exp(-sharpness_ * deltaTime);
    camera_.target.x += (desired.x - camera_.target.x) * alpha;
    camera_.target.y += (desired.y - camera_.target.y) * alpha;
    camera_.target = clampTarget(camera_.target);
}

Rectangle Camera2DFollow::getViewRect() const {
    return CameraViewRect(camera_, viewportWidth_, viewportHeight_);
}

} // namespace Feather2D

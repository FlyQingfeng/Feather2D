#include "CameraUtils.h"

#include <algorithm>
#include <cmath>

namespace Feather2D {

namespace {
float safeZoom(const Camera2D &camera) {
    return camera.zoom > 0.0f ? camera.zoom : 1.0f;
}
} // namespace

Vector2 CameraWorldToScreen(Vector2 world, const Camera2D &camera, int screenWidth,
                            int screenHeight) {
    const float zoom = safeZoom(camera);
    const float relX = world.x - camera.target.x;
    const float relY = world.y - camera.target.y;
    const float radians = camera.rotation * 3.14159265358979323846f / 180.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    const float rotatedX = relX * c - relY * s;
    const float rotatedY = relX * s + relY * c;
    return {rotatedX * zoom + static_cast<float>(screenWidth) * 0.5f + camera.offset.x,
            rotatedY * zoom + static_cast<float>(screenHeight) * 0.5f + camera.offset.y};
}

Vector2 CameraScreenToWorld(Vector2 screen, const Camera2D &camera, int screenWidth,
                            int screenHeight) {
    const float zoom = safeZoom(camera);
    const float px =
        (screen.x - (static_cast<float>(screenWidth) * 0.5f + camera.offset.x)) / zoom;
    const float py =
        (screen.y - (static_cast<float>(screenHeight) * 0.5f + camera.offset.y)) / zoom;
    const float radians = camera.rotation * 3.14159265358979323846f / 180.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    const float relX = px * c + py * s;
    const float relY = -px * s + py * c;
    return {relX + camera.target.x, relY + camera.target.y};
}

Rectangle CameraViewRect(const Camera2D &camera, int screenWidth, int screenHeight) {
    const Vector2 corners[4] = {
        CameraScreenToWorld({0.0f, 0.0f}, camera, screenWidth, screenHeight),
        CameraScreenToWorld({static_cast<float>(screenWidth), 0.0f}, camera, screenWidth,
                            screenHeight),
        CameraScreenToWorld({static_cast<float>(screenWidth), static_cast<float>(screenHeight)},
                            camera, screenWidth, screenHeight),
        CameraScreenToWorld({0.0f, static_cast<float>(screenHeight)}, camera, screenWidth,
                            screenHeight)};
    float minX = corners[0].x;
    float maxX = corners[0].x;
    float minY = corners[0].y;
    float maxY = corners[0].y;
    for (int i = 1; i < 4; ++i) {
        minX = std::min(minX, corners[i].x);
        maxX = std::max(maxX, corners[i].x);
        minY = std::min(minY, corners[i].y);
        maxY = std::max(maxY, corners[i].y);
    }
    return {minX, minY, maxX - minX, maxY - minY};
}

} // namespace Feather2D

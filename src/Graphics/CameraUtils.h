//
// Camera2D coordinate conversion helpers (matches raylib's 2D camera math).
//

#ifndef ENGINE_CAMERAUTILS_H
#define ENGINE_CAMERAUTILS_H

#include "raylib.h"

namespace Engine {

    // Screen coordinates use top-left origin; world coordinates use the same
    // space transformed by Camera2D (target, offset, rotation in degrees, zoom).
    Vector2 CameraWorldToScreen(Vector2 world, const Camera2D &camera, int screenWidth,
                                int screenHeight);
    Vector2 CameraScreenToWorld(Vector2 screen, const Camera2D &camera, int screenWidth,
                                int screenHeight);

    // Axis-aligned bounding box in world space of the visible viewport.
    Rectangle CameraViewRect(const Camera2D &camera, int screenWidth, int screenHeight);

} // namespace Engine

#endif // ENGINE_CAMERAUTILS_H

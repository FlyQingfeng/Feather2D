//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIO_RENDERER_H
#define SUPERMARIO_RENDERER_H


#include "FeatherTypes.h"
#include <cstdint>
#include <string>

namespace Feather2D {

    class Renderer {
    public:
        static constexpr Color ColorFromRGBA(std::uint32_t rgba) {
            return {static_cast<unsigned char>(rgba >> 24), static_cast<unsigned char>(rgba >> 16),
                    static_cast<unsigned char>(rgba >> 8), static_cast<unsigned char>(rgba)};
        }
        static Color Fade(Color color, float alpha);
        static int MeasureText(const std::string &text, int fontSize);
        static void DrawRectangleRounded(Rectangle rect, float roundness, int segments, Color color);
        static void DrawEllipse(int x, int y, float radiusX, float radiusY, Color color);
        static void DrawLineEx(Vector2 start, Vector2 end, float thickness, Color color);
        static void BeginScissorMode(int x, int y, int width, int height);
        static void EndScissorMode();
        static RenderTexture2D LoadRenderTexture(int width, int height);
        static void UnloadRenderTexture(RenderTexture2D &target);
        static void BeginTextureMode(const RenderTexture2D &target);
        static void EndTextureMode();
        static void SetTextureFilter(Texture2D &texture, TextureFilter filter);
        static void ClearBackground(Color color);
        static void DrawText(const std::string& text, int x, int y, int fontSize, Color color);
        static void DrawTextEx(const Font& font, const std::string& text, Vector2 position,
                               float fontSize, float spacing, Color color);
        static Vector2 MeasureTextEx(const Font& font, const std::string& text, float fontSize,
                                     float spacing = 0.0f);
        static void DrawTexture(const Texture2D& texture, int x, int y, Color tint = WHITE);
        static void DrawTextureRec(const Texture2D& texture, Rectangle source, Vector2 position,
                                   Color tint = WHITE);
        static void DrawTexturePro(const Texture2D& texture, Rectangle source, Rectangle dest,
                                   Vector2 origin, float rotation, Color tint = WHITE);
        static void DrawRectangle(int x, int y, int width, int height, Color color);
        static void DrawRectangleRec(Rectangle rect, Color color);
        static void DrawRectangleLinesEx(Rectangle rect, float lineThick, Color color);
        static void DrawCircle(int centerX, int centerY, int radius, Color color);
        static void DrawCircleV(Vector2 center, float radius, Color color);

        // 相机支持
        static void BeginMode2D(Camera2D camera);
        static void EndMode2D();
    };

} // namespace Feather2D

#endif //SUPERMARIO_RENDERER_H

//
// Created by Administrator on 2026/2/19.
//

#include "Renderer.h"
#include "raylib.h"

namespace Feather2D {
Color Renderer::Fade(Color color, float alpha) { return ::Fade(color, alpha); }
int Renderer::MeasureText(const std::string &text, int fontSize) {
    return ::MeasureText(text.c_str(), fontSize);
}
void Renderer::DrawRectangleRounded(Rectangle rect, float roundness, int segments, Color color) {
    ::DrawRectangleRounded(rect, roundness, segments, color);
}
void Renderer::DrawEllipse(int x, int y, float radiusX, float radiusY, Color color) {
    ::DrawEllipse(x, y, radiusX, radiusY, color);
}
void Renderer::DrawLineEx(Vector2 start, Vector2 end, float thickness, Color color) {
    ::DrawLineEx(start, end, thickness, color);
}
void Renderer::BeginScissorMode(int x, int y, int width, int height) {
    ::BeginScissorMode(x, y, width, height);
}
void Renderer::EndScissorMode() { ::EndScissorMode(); }
RenderTexture2D Renderer::LoadRenderTexture(int width, int height) {
    return ::LoadRenderTexture(width, height);
}
void Renderer::UnloadRenderTexture(RenderTexture2D &target) {
    if (target.id) ::UnloadRenderTexture(target);
    target = {};
}
void Renderer::BeginTextureMode(const RenderTexture2D &target) { ::BeginTextureMode(target); }
void Renderer::EndTextureMode() { ::EndTextureMode(); }
void Renderer::SetTextureFilter(Texture2D &texture, TextureFilter filter) {
    if (filter == TEXTURE_FILTER_TRILINEAR && texture.mipmaps <= 1)
        ::GenTextureMipmaps(&texture);
    ::SetTextureFilter(texture, filter);
}
} // namespace Feather2D

void Feather2D::Renderer::ClearBackground(Color color) {
    ::ClearBackground(color);
}

void Feather2D::Renderer::DrawText(const std::string &text, int x, int y, int fontSize, Color color) {
    ::DrawText(text.c_str(), x, y, fontSize, color);
}

void Feather2D::Renderer::DrawTextEx(const Font &font, const std::string &text, Vector2 position,
                                  float fontSize, float spacing, Color color) {
    ::DrawTextEx(font, text.c_str(), position, fontSize, spacing, color);
}

Vector2 Feather2D::Renderer::MeasureTextEx(const Font &font, const std::string &text,
                                           float fontSize, float spacing) {
    return ::MeasureTextEx(font, text.c_str(), fontSize, spacing);
}

void Feather2D::Renderer::DrawTexture(const Texture2D &texture, int x, int y, Color tint) {
    ::DrawTexture(texture, x, y, tint);
}

void Feather2D::Renderer::DrawTextureRec(const Texture2D &texture, Rectangle source, Vector2 position,
                                      Color tint) {
    ::DrawTextureRec(texture, source, position, tint);
}

void Feather2D::Renderer::DrawTexturePro(const Texture2D &texture, Rectangle source, Rectangle dest,
                                      Vector2 origin, float rotation, Color tint) {
    ::DrawTexturePro(texture, source, dest, origin, rotation, tint);
}

void Feather2D::Renderer::DrawRectangle(int x, int y, int width, int height, Color color) {
    ::DrawRectangle( x, y, width, height, color);
}

void Feather2D::Renderer::DrawRectangleRec(Rectangle rect, Color color) {
    ::DrawRectangleRec(rect, color);
}

void Feather2D::Renderer::DrawRectangleLinesEx(Rectangle rect, float lineThick, Color color) {
    ::DrawRectangleLinesEx(rect, lineThick, color);
}

void Feather2D::Renderer::DrawCircle(int centerX, int centerY, int radius, Color color) {
    ::DrawCircle( centerX, centerY, radius, color);
}

void Feather2D::Renderer::DrawCircleV(Vector2 center, float radius, Color color) {
    ::DrawCircleV(center, radius, color);
}

void Feather2D::Renderer::BeginMode2D(Camera2D camera) {
    ::BeginMode2D(camera);
}

void Feather2D::Renderer::EndMode2D() {
    ::EndMode2D();
}

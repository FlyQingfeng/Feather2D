//
// Created by Administrator on 2026/2/19.
//

#include "Renderer.h"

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

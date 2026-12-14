//
// Created by Administrator on 2026/2/19.
//

#include "Renderer.h"

void Engine::Renderer::ClearBackground(Color color) {
    ::ClearBackground(color);
}

void Engine::Renderer::DrawText(const std::string &text, int x, int y, int fontSize, Color color) {
    ::DrawText(text.c_str(), x, y, fontSize, color);
}

void Engine::Renderer::DrawTextEx(const Font &font, const std::string &text, Vector2 position,
                                  float fontSize, float spacing, Color color) {
    ::DrawTextEx(font, text.c_str(), position, fontSize, spacing, color);
}

void Engine::Renderer::DrawTexture(const Texture2D &texture, int x, int y, Color tint) {
    ::DrawTexture(texture, x, y, tint);
}

void Engine::Renderer::DrawTextureRec(const Texture2D &texture, Rectangle source, Vector2 position,
                                      Color tint) {
    ::DrawTextureRec(texture, source, position, tint);
}

void Engine::Renderer::DrawTexturePro(const Texture2D &texture, Rectangle source, Rectangle dest,
                                      Vector2 origin, float rotation, Color tint) {
    ::DrawTexturePro(texture, source, dest, origin, rotation, tint);
}

void Engine::Renderer::DrawRectangle(int x, int y, int width, int height, Color color) {
    ::DrawRectangle( x, y, width, height, color);
}

void Engine::Renderer::DrawRectangleRec(Rectangle rect, Color color) {
    ::DrawRectangleRec(rect, color);
}

void Engine::Renderer::DrawRectangleLinesEx(Rectangle rect, float lineThick, Color color) {
    ::DrawRectangleLinesEx(rect, lineThick, color);
}

void Engine::Renderer::DrawCircle(int centerX, int centerY, int radius, Color color) {
    ::DrawCircle( centerX, centerY, radius, color);
}

void Engine::Renderer::DrawCircleV(Vector2 center, float radius, Color color) {
    ::DrawCircleV(center, radius, color);
}

void Engine::Renderer::BeginMode2D(Camera2D camera) {
    ::BeginMode2D(camera);
}

void Engine::Renderer::EndMode2D() {
    ::EndMode2D();
}

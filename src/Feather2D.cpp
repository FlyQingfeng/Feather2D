//
// Created by Administrator on 2026/2/19.
//

#include "Feather2D.h"

#include "raylib.h"
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <numeric>

namespace Feather2D {
    GameEngine & GameEngine::getEngine() {
        static GameEngine instance;
        return instance;
    }

    MonitorInfo Window::currentMonitor() {
        const int index = ::GetCurrentMonitor();
        const auto origin = ::GetMonitorPosition(index);
        return {index, int(origin.x), int(origin.y), ::GetMonitorWidth(index), ::GetMonitorHeight(index)};
    }

    bool Window::isFocused() { return ::IsWindowFocused(); }
    void *Window::nativeHandle() { return ::GetWindowHandle(); }
    void Window::setCursor(int cursor) { ::SetMouseCursor(cursor); }
    bool Window::runsWhenMinimized() { return ::IsWindowState(FLAG_WINDOW_ALWAYS_RUN); }
    void Window::setRunWhenMinimized(bool enabled) {
        if (enabled)
            ::SetWindowState(FLAG_WINDOW_ALWAYS_RUN);
        else
            ::ClearWindowState(FLAG_WINDOW_ALWAYS_RUN);
    }

    double getTime() { return ::GetTime(); }
    int getFPS() { return ::GetFPS(); }

    bool GameEngine::initialize(const char *title, int width, int height, const WindowConfig &config) {
        if (!title || width <= 0 || height <= 0)
            return false;
        if (config.fit) {
            const auto &fit = *config.fit;
            if (fit.minWidth <= 0 || fit.minHeight <= 0 || fit.minWidth > width || fit.minHeight > height ||
                fit.marginX < 0 || fit.marginY < 0)
                return false;
        }
        unsigned flags = 0;
        if (config.resizable) flags |= FLAG_WINDOW_RESIZABLE;
        if (config.msaa4x) flags |= FLAG_MSAA_4X_HINT;
        if (config.hidden) flags |= FLAG_WINDOW_HIDDEN;
        ::SetConfigFlags(flags);
        ::InitWindow(width, height, title);
        if (!::IsWindowReady())
            return false;
        ::SetExitKey(config.exitKey.value_or(KEY_NULL));
        if (config.fit) {
            const auto &fit = *config.fit;
            const auto m = Window::currentMonitor();
            const int units = std::gcd(width, height);
            const int w = width / units, h = height / units;
            const int minUnits = std::max(1 + (fit.minWidth - 1) / w, 1 + (fit.minHeight - 1) / h);
            const int scale = std::clamp(std::min((m.width - fit.marginX) / w,
                                                  (m.height - fit.marginY) / h), minUnits, units);
            if (config.resizable)
                ::SetWindowMinSize(fit.minWidth, fit.minHeight);
            ::SetWindowSize(w * scale, h * scale);
            ::SetWindowPosition(m.x + (m.width - w * scale) / 2, m.y + (m.height - h * scale) / 2);
        }

#ifdef FEATHER2D_DEBUG
        setTraceLogLevel(LOG_DEBUG);
#else
        setTraceLogLevel(LOG_NONE);
#endif

        InputManager::Instance().Reset();
        SceneManager::Instance().ApplyPending();

        return true;
    }

    void GameEngine::shutdown() {
        SceneManager::Instance().ClearScenes();
        SceneManager::Instance().ApplyPending();
        ResourceManager::Instance().Prune();
        ::CloseWindow();
    }

    void GameEngine::update() {
        InputManager::Instance().Update();
        SceneManager::Instance().Update(static_cast<double>(::GetFrameTime()));
    }

    void GameEngine::render() {
        SceneManager::Instance().Render();
    }

    void GameEngine::beginDraw() {
        ::BeginDrawing();
    }

    void GameEngine::endDraw() {
        ::EndDrawing();
    }

    void GameEngine::setTargetFPS(int fps) {
        ::SetTargetFPS(fps);
    }

    float GameEngine::getDeltaTime() {
        return ::GetFrameTime();
    }

    int GameEngine::getScreenWidth() {
        return ::GetScreenWidth();
    }

    int GameEngine::getScreenHeight() {
        return ::GetScreenHeight();
    }

    // 初始化引擎
    bool initialize(const char* title, int width, int height, const WindowConfig &config) {
        return GameEngine::initialize(title, width, height, config);
    }

    // 关闭引擎
    void shutdown() {
        GameEngine::getEngine().shutdown();
    }

    // 是否应该关闭
    bool shouldClose() {
        return WindowShouldClose();
    }

    // 每帧调用
    void update() {
        GameEngine::getEngine().update();
    }

    // 渲染场景管理器中的场景
    void render() {
        GameEngine::getEngine().render();
    }

    // 开始绘制
    void beginDraw() {
        GameEngine::getEngine().beginDraw();
    }

    // 结束绘制
    void endDraw() {
        GameEngine::getEngine().endDraw();
    }

    // 设置目标帧率
    void setTargetFPS(int fps) {
        GameEngine::getEngine().setTargetFPS(fps);
    }

    // 获取 deltaTime
    float getDeltaTime() {
        return  GameEngine::getEngine().getDeltaTime();
    }

    // 获取屏幕宽度
    int getScreenWidth() {
        return GameEngine::getEngine().getScreenWidth();
    }

    // 获取屏幕高度
    int getScreenHeight() {
        return GameEngine::getEngine().getScreenHeight();
    }

    void setTraceLogLevel(int logLevel) {
        SetTraceLogLevel(logLevel);
    }

    void logMessage(int level, const char *format, ...) {
        char text[1024]{};
        std::va_list args;
        va_start(args, format);
        std::vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        ::TraceLog(level, "%s", text);
    }
}

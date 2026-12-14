//
// Created by Administrator on 2026/2/19.
//

#include "Feather2D.h"

#include "raylib.h"
namespace Feather2D {
    GameEngine & GameEngine::getEngine() {
        static GameEngine instance;
        return instance;
    }

    bool GameEngine::initialize(const char *title, int width, int height) {
        ::InitWindow( width, height, title);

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
    bool initialize(const char* title, int width, int height) {
        return GameEngine::getEngine().initialize(title, width, height);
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
}

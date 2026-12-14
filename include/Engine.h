//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIO_ENGINE_H
#define SUPERMARIO_ENGINE_H

// ============ 第三方基础库 ============
#include "raylib.h"
#include "raymath.h"
#include "cJSON.h"

// ============ 基础类型与日志 ============
#include "DefType.h"
#include "Logger.h"

// ============ 核心模块 ============
#include "Core/FixedTimestep.h"
#include "Core/Timer.h"
#include "Core/FileWatcher.h"
#include "Core/StateMachine.h"
#include "Core/Tween.h"
#include "Event/EventBus.h"
#include "Input/InputManager.h"
#include "Core/ObjectPool.h"
#include "Resource/ResourceManager.h"
#include "Component/Component.h"
#include "Animation/AnimationClip.h"
#include "Animation/Animator.h"
#include "Physics/PhysicsWorld2D.h"
#include "UI/UISystem.h"
#include "UI/UILayout.h"
#include "TileMap/TileMap.h"
#include "Particle/ParticleSystem.h"

// ============ 引擎模块 ============
#include "Actor/GameObject.h"
#include "Actor/Actor.h"
#include "Audio/AudioManager.h"
#include "Graphics/Renderer.h"
#include "Graphics/SpriteRenderer.h"
#include "Graphics/CameraUtils.h"
#include "Graphics/Camera2DFollow.h"
#include "Editor/SceneEditor.h"
#include "Utils/FileUtils.h"
#include "Scene/SceneBase.h"
#include "Scene/SceneManager.h"
#include "Scene/Prefab.h"

// ============ 引擎版本 ============
#define ENGINE_VERSION "2.1.0"


// ============ 引擎初始化 ============
namespace Engine {
    struct WindowInfo {
        int width;
        int height;
        std::string title;
    };
    struct EngineInfo {
        std::string version=ENGINE_VERSION;
        WindowInfo window;
    };

    class GameEngine {
    public:
        static GameEngine& getEngine();
        ~GameEngine()= default;

        static bool initialize(const char* title, int width, int height);
        static void shutdown();
        // 每帧调用：更新输入状态并驱动 SceneManager 单例。
        static void update();
        // 渲染 SceneManager 单例中的场景。
        static void render();
        static void beginDraw();
        static void endDraw();
        static void setTargetFPS(int fps);
        static float getDeltaTime();
        static int getScreenWidth();
        static int getScreenHeight();

    private:

    };


    // 初始化引擎
    bool initialize(const char* title, int width, int height);

    // 关闭引擎
    void shutdown();

    // 是否应该关闭
    bool shouldClose();

    // 每帧调用
    void update();

    // 渲染 SceneManager 单例中的场景
    void render();

    // 开始绘制
    void beginDraw();

    // 结束绘制
    void endDraw();

    // 设置目标帧率
    void setTargetFPS(int fps);

    // 获取 deltaTime
    float getDeltaTime();

    // 获取屏幕宽度
    int getScreenWidth();

    // 获取屏幕高度
    int getScreenHeight();

    void setTraceLogLevel(int logLevel);
}

// ============ 便捷导入 ============
// 音频
using Engine::AudioManager;

// 图形
using Engine::Renderer;

// 工具
using Engine::FileUtils;

// 场景
using Engine::SceneBase;
using Engine::SceneManager;

// 核心
using Engine::FixedTimestep;
using Engine::Timer;
using Engine::FileWatcher;
using Engine::Easing;
using Engine::ApplyEasing;
using Engine::Tween;
using Engine::TweenManager;
using Engine::EventBus;
using Engine::InputManager;
using Engine::ResourceManager;

template <typename StateId, typename Hash = std::hash<StateId>>
using StateMachine = Engine::StateMachine<StateId, Hash>;

// 组件 / 动画 / 物理
using Engine::Component;
using Engine::AnimationClip;
using Engine::AnimationFrame;
using Engine::Animator;
using Engine::SpriteRenderer;
using Engine::PhysicsWorld2D;
using Engine::CameraWorldToScreen;
using Engine::CameraScreenToWorld;
using Engine::CameraViewRect;
using Engine::Camera2DFollow;
using Engine::SceneEditor;
using Engine::EditorInput;
using Engine::PhysicsBody;
using Engine::RaycastHit2D;

// UI / 地图 / 粒子 / 对象池 / 预制体
using Engine::UIInput;
using Engine::UIElement;
using Engine::UIPanel;
using Engine::UIImage;
using Engine::UILabel;
using Engine::UIButton;
using Engine::UIScrollView;
using Engine::UICanvas;
using Engine::UILayout;
using Engine::UIFitTransform;
using Engine::ComputeUIFit;
using Engine::ScreenToUI;
using Engine::UIToScreen;
using Engine::TileMap;
using Engine::TileLayer;
using Engine::ParticleSystem;
using Engine::ParticleConfig;
using Engine::Particle;
using Engine::SpawnGameObjectFromJSON;
using Engine::LoadObjectsFromJSON;
using Engine::LoadSceneJSON;
using Engine::SerializeGameObjectToJSON;
using Engine::SerializeSceneToJSON;
using Engine::SaveSceneJSON;

template <typename T>
using ObjectPool = Engine::ObjectPool<T>;


#endif //SUPERMARIO_ENGINE_H

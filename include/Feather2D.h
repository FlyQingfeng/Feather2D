//
// Created by Administrator on 2026/2/19.
//

#ifndef FEATHER2D_H
#define FEATHER2D_H

// ============ 第三方基础库 ============
#include "FeatherTypes.h"
#include "cJSON.h"

// ============ 基础类型与日志 ============
#include "DefType.h"
#include "Logger.h"

// ============ 核心模块 ============
#include "Core/FixedTimestep.h"
#include "Core/Window.h"
#include "Core/Timer.h"
#include "Core/FileWatcher.h"
#include "Core/StateMachine.h"
#include "Core/Tween.h"
#include "Event/EventBus.h"
#include "Network/Network.h"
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
#include "Reflection/Reflection.h"
#include "Utils/FileUtils.h"
#include "Scene/SceneBase.h"
#include "Scene/SceneManager.h"
#include "Scene/Prefab.h"

// ============ 引擎版本 ============
#define FEATHER2D_VERSION "2.5.0"


// ============ 引擎初始化 ============
namespace Feather2D {
    struct WindowInfo {
        int width;
        int height;
        std::string title;
    };
    struct EngineInfo {
        std::string version=FEATHER2D_VERSION;
        WindowInfo window;
    };

    class GameEngine {
    public:
        static GameEngine& getEngine();
        ~GameEngine()= default;

        static bool initialize(const char* title, int width, int height, const WindowConfig &config = {});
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
    bool initialize(const char* title, int width, int height, const WindowConfig &config = {});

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

}

// ============ 便捷导入 ============
// 音频
using Feather2D::AudioManager;

// 图形
using Feather2D::Renderer;

// 工具
using Feather2D::FileUtils;

// 场景
using Feather2D::SceneBase;
using Feather2D::SceneManager;

// 核心
using Feather2D::FixedTimestep;
using Feather2D::Timer;
using Feather2D::FileWatcher;
using Feather2D::Easing;
using Feather2D::ApplyEasing;
using Feather2D::Tween;
using Feather2D::TweenManager;
using Feather2D::EventBus;
using Feather2D::InputManager;
using Feather2D::ResourceManager;

template <typename StateId, typename Hash = std::hash<StateId>>
using StateMachine = Feather2D::StateMachine<StateId, Hash>;

// 组件 / 动画 / 物理
using Feather2D::Component;
using Feather2D::AnimationClip;
using Feather2D::AnimationFrame;
using Feather2D::Animator;
using Feather2D::SpriteRenderer;
using Feather2D::PhysicsWorld2D;
using Feather2D::CameraWorldToScreen;
using Feather2D::CameraScreenToWorld;
using Feather2D::CameraViewRect;
using Feather2D::Camera2DFollow;
using Feather2D::SceneEditor;
using Feather2D::EditorInput;
using Feather2D::PhysicsBody;
using Feather2D::RaycastHit2D;

// UI / 地图 / 粒子 / 对象池 / 预制体
using Feather2D::UIInput;
using Feather2D::UIElement;
using Feather2D::UIPanel;
using Feather2D::UIImage;
using Feather2D::UILabel;
using Feather2D::UITextInput;
using Feather2D::UIButton;
using Feather2D::UIScrollView;
using Feather2D::UICanvas;
using Feather2D::UILayout;
using Feather2D::UIFitTransform;
using Feather2D::ComputeUIFit;
using Feather2D::ScreenToUI;
using Feather2D::UIToScreen;
using Feather2D::TileMap;
using Feather2D::TileLayer;
using Feather2D::ParticleSystem;
using Feather2D::ParticleConfig;
using Feather2D::Particle;
using Feather2D::SpawnGameObjectFromJSON;
using Feather2D::LoadObjectsFromJSON;
using Feather2D::LoadSceneJSON;
using Feather2D::SerializeGameObjectToJSON;
using Feather2D::SerializeSceneToJSON;
using Feather2D::SaveSceneJSON;

template <typename T>
using ObjectPool = Feather2D::ObjectPool<T>;


#endif //FEATHER2D_H

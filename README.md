# Feather2D

基于 **C++26 + raylib + cJSON + CMake** 的轻量级 2D 游戏引擎，以静态库目标 `Feather2D` 提供，供多个游戏项目复用的独立仓库。

当前版本：`2.4.0`

> 要求：CMake 3.25+，GCC 16+（使用 `-std=c++26 -freflection` 启用 C++26 反射）。
> CMake 目标 `Feather2D` 会通过 `PUBLIC` 编译选项自动向使用方传递 `-freflection`。

## 目录结构

```text
Feather2D
├── CMakeLists.txt
├── include                 公共入口头文件（Feather2D.h / DefType.h / Logger.h）
├── src
│   ├── Actor                GameObject / Actor / 组件系统 / 类工厂
│   ├── Animation            AnimationClip / Animator
│   ├── Audio                多线程 AudioManager
│   ├── Component            Component 基类与组件注册宏
│   ├── Core                 FixedTimestep / Timer / FileWatcher / StateMachine / Tween / ObjectPool
│   ├── Editor               SceneEditor 运行时场景编辑器
│   ├── Event                EventBus 事件总线
│   ├── Graphics             Renderer / CameraUtils / Camera2DFollow / SpriteRenderer
│   ├── Input                InputManager
│   ├── Particle             ParticleSystem
│   ├── Physics              PhysicsWorld2D
│   ├── Reflection           C++26 std::meta 反射工具与 JSON 序列化
│   ├── Resource             ResourceManager / ResourceCache
│   ├── Scene                SceneBase / SceneManager / Prefab
│   ├── TileMap              TileMap
│   ├── UI                   UICanvas / UIButton / UILabel / UIImage / UIScrollView / UILayout
│   └── Utils                FileUtils / Math / Util
├── tests                    Feather2DTests 引擎单元测试
└── libs                     raylib（Windows 预编译库）与 cJSON 源码
```

## 主要能力

- **核心**：固定时间步、定时器、文件监视、状态机、事件总线、对象池、补间动画（Tween + Easing）
- **对象与组件**：`GameObject` / `Actor`、组件生命周期、`DECLARE_COMPONENT_CLASS` 组件工厂、组件 JSON 序列化
- **场景**：`SceneBase` 自动对象调度、`SceneManager` 场景栈与延迟切换、`Prefab` JSON 场景加载/保存
- **图形**：`Renderer` 封装、`SpriteRenderer` 组件、2D 相机坐标工具、`Camera2DFollow` 跟随控制器
- **动画**：帧动画剪辑、播放控制、JSON 加载与保存、`Animator` 组件
- **物理 2D**：重力、AABB 扫掠碰撞、单向平台、图层掩码、触发器、射线检测
- **输入**：键盘/鼠标状态、命名动作绑定、JSON 绑定表、滚轮输入
- **资源**：纹理/字体弱引用缓存、原地热重载、`FileWatcher` 轮询
- **UI**：面板/文本/图片/按钮/滚动视图、通用拖拽、自动换行、布局计算、虚拟分辨率适配
- **地图**：多层瓦片地图、碰撞查询、坐标转换、视口裁剪渲染
- **特效**：粒子系统、对象池
- **编辑器**：运行时选择、拖拽、网格吸附、删除
- **音频**：独立音频线程、命令队列、音效/音乐、音量与静音
- **反射（C++26 std::meta）**：成员枚举、成员名查询、成员反射访问/遍历、基于反射的 JSON 序列化与反序列化
  - 字段类型：bool / 整数 / 浮点 / 枚举 / std::string
  - 复合类型：嵌套反射结构体、std::vector<T>、std::array<T, N>（可递归嵌套）
  - 注解：`FieldName("json_key")` 自定义 JSON 字段名，`Ignore{}` 跳过字段，`hasTypeAnnotation / getTypeAnnotation / hasMemberAnnotation / getMemberAnnotation` 支持自定义结构体注解

## 构建与测试（独立构建）

需要 CMake 3.25+ 与支持 C++26 反射的编译器（Windows 下为 MSYS2 UCRT64 GCC 16+，对应 `C:/msys64/ucrt64`）。

```powershell
cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_C_COMPILER=C:/msys64/ucrt64/bin/gcc.exe `
  -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/c++.exe
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure
```

`Feather2DTests` 覆盖核心、组件、动画、物理、UI、Tween、TileMap、粒子、对象池、Prefab、状态机、文件监视、相机、编辑器、C++26 反射与反射 JSON 序列化等逻辑。

## 在其他项目中引用

### 1. 同级目录 / 子模块（推荐）

```cmake
add_subdirectory(external/Feather2D)   # 或 ../Feather2D
add_executable(MyGame ...)
target_link_libraries(MyGame PRIVATE Feather2D)
```

推荐的仓库组织方式：

- **同级目录**：`SuperMario/` 与 `Feather2D/` 并列，`SuperMario` 的 CMake 自动查找 `../Feather2D`
- **Git 子模块**：
  ```powershell
  git submodule add https://github.com/<owner>/Feather2D.git external/Feather2D
  ```

`Feather2D` 的 `PUBLIC` 包含目录已经导出引擎头文件、raylib 与 cJSON 头文件，游戏项目只需链接 `Feather2D`（或 `Feather2D::Feather2D`），无需单独链接 raylib/cJSON。

### 2. CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(Feather2D
  GIT_REPOSITORY https://github.com/<owner>/Feather2D.git
  GIT_TAG main)
FetchContent_MakeAvailable(Feather2D)
target_link_libraries(MyGame PRIVATE Feather2D)
```

### 3. 使用示例

```cpp
#include "Feather2D.h"

int main() {
    if (!Feather2D::initialize("My Game", 1200, 600))
        return -1;
    Feather2D::setTargetFPS(60);

    while (!Feather2D::shouldClose()) {
        Feather2D::update();
        Feather2D::beginDraw();
        Feather2D::render();
        Feather2D::endDraw();
    }
    Feather2D::shutdown();
}
```

### 4. C++26 反射示例

```cpp
#include "Feather2D.h"

struct Stats {
    int attack = 0;
    float speed = 0.0f;
};

struct Card {
    [[= Feather2D::Reflection::FieldName("card_id")]] int id = 0;
    [[= Feather2D::Reflection::Ignore{}]] int internalCode = 0;
    std::string name;
    Stats stats;
    std::vector<int> tags;
    std::array<float, 3> values;
    std::vector<Stats> upgrades;
};

Card card;
card.id = 42;
card.name = "Fireball";
card.stats = {3, 4.5f};
card.tags = {1, 2, 3};
card.values = {0.5f, 1.5f, 2.5f};
card.upgrades = {{1, 1.5f}, {2, 2.5f}};

static_assert(Feather2D::Reflection::memberCount<Card>() == 7);
static_assert(Feather2D::Reflection::memberName<Card, 2>() == "name");

// 基于反射的 JSON 序列化：id 输出为 "card_id"，internalCode 被跳过；
// 嵌套结构体、vector 和 array 递归序列化。
cJSON *json = Feather2D::Reflection::toJSON(card);
Card parsed;
Feather2D::Reflection::fromJSON(parsed, json);
cJSON_Delete(json);
```

注解类型需要是 structural type；字符串注解可使用 `FieldName`（容量 64 字节）或自定义相同形式的 `consteval` 构造结构体。

更多模块用法示例可参考各模块头文件与下游项目（如 SuperMario）的接入代码。

## 第三方依赖

- [raylib](https://www.raylib.com)（zlib 许可），Windows 预编译库位于 `libs/raylib/`
- [cJSON](https://github.com/DaveGamble/cJSON)（MIT 许可），源码位于 `libs/cjson/`

详见 `THIRD_PARTY_NOTICES.md`。

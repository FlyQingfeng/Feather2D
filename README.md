# Feather2D

基于 **C++26、raylib、cJSON、Asio 和 CMake** 的轻量级 2D 游戏引擎，以静态库目标 `Feather2D` 提供，供多个游戏项目复用。

当前版本为 `2.5.0`。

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
│   ├── Core                 Window / FixedTimestep / Timer / FileWatcher / StateMachine / Tween / ObjectPool
│   ├── Editor               SceneEditor 运行时场景编辑器
│   ├── Event                EventBus 事件总线
│   ├── Graphics             Renderer / CameraUtils / Camera2DFollow / SpriteRenderer
│   ├── Input                InputManager
│   ├── Network              TcpServer / TcpClient / UdpSocket / MessageDispatcher
│   ├── Particle             ParticleSystem
│   ├── Physics              PhysicsWorld2D
│   ├── Reflection           C++26 std::meta 反射工具与 JSON 序列化
│   ├── Resource             ResourceManager / ResourceCache
│   ├── Scene                SceneBase / SceneManager / Prefab
│   ├── TileMap              TileMap
│   ├── UI                   UICanvas / UIButton / UILabel / UIImage / UIScrollView / UILayout
│   └── Utils                FileUtils / Math / Util
├── tests                    Feather2DTests 引擎单元测试
└── libs                     raylib（Windows 预编译库）、cJSON 与 standalone Asio 源码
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
- **网络** 支持非阻塞 IPv4 TCP 客户端与服务端、心跳、消息分发、UDP 数据报和本机地址枚举。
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

`NetworkTests` 使用本机回环地址和系统分配的临时端口，测试多连接、队列上限、拆包与粘包、空消息、异常帧、超时、重新连接及 UDP 收发。Asio 1.34.2 随仓库分发，CMake 校验 SHA-256 后解包到构建目录，配置时不需要联网。

## 网络编程

游戏链接 `Feather2D` 即可使用 `Feather2D::Net`。无窗口的服务端也可只链接 `Feather2D::Network` 并包含 `Network/Network.h`，无需初始化图形或音频。网络对象由调用线程独占，每帧调用 `poll()` 推进收发并取走事件，显示菜单时也要继续调用。

下面用一个进程演示两个端点。实际联机时，房主保留服务端，客机将连接地址换成房主的局域网 IPv4。

```cpp
#include "Network/Network.h"
#include <iostream>
#include <thread>

int main() {
    using namespace Feather2D::Net;
    using namespace std::chrono_literals;
    TcpServer host;
    TcpClient guest;
    if (!host.listen(0, 1, "127.0.0.1") || !guest.connect("127.0.0.1", host.port()))
        return 1;

    const auto deadline = std::chrono::steady_clock::now() + 5s;
    while (std::chrono::steady_clock::now() < deadline) {
        for (const auto &event : host.poll()) {
            if (event.type == EventType::Message && !host.send(event.peer, event.channel, event.data))
                return 1;
        }
        for (const auto &event : guest.poll()) {
            if (event.type == EventType::Connected && !guest.send(1, "hello"))
                return 1;
            if (event.type == EventType::Disconnected)
                return 1;
            if (event.type == EventType::Message) {
                std::cout << event.data << '\n';
                return 0;
            }
        }
        std::this_thread::sleep_for(1ms);
    }
    return 1;
}
```

- `listen(port, maxPeers, bindAddress)` 默认绑定全部网卡，容量为 32。端口填 0 时用 `port()` 获取分配结果。`localAddresses()` 可列出本机非回环 IPv4。
- `connect()` 返回成功表示开始尝试连接。收到 `Connected` 后才可发送。断开时从 `Disconnected` 事件读取原因，再按业务需要调用 `connect()`。默认空闲超时为 15 秒，双方应使用相同超时。连接恢复后的身份和对局恢复由游戏处理。
- TCP 帧头依次为大端 32 位负载长度和 16 位通道号。通道 0 保留给空心跳。通道 1–65535 支持 0–65536 字节的二进制消息。`MessageDispatcher::on` 注册通道回调，逐条调用 `dispatch(event)` 即可分发。
- `send()` 复制负载并返回是否入队。每条连接最多排队 256 帧、合计 1 MiB（含帧头）。超过限制时由调用方重试或放弃。`close()` 立即关闭，可能丢弃尚未发送的帧。
- `UdpSocket` 先调用 `bind()`，再用 `sendTo(address, port, data)` 发送原始数据报。`poll()` 每次最多返回 64 个数据报，每个带来源地址、端口与负载。UDP 负载上限为 65507 字节，业务层自行处理丢包与乱序。
- 当前传输为明文，适合可信局域网内的对局。游戏需在房主或服务端校验玩家身份、请求范围与回合顺序。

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

游戏项目只需链接 `Feather2D` 或 `Feather2D::Feather2D`。公共头保留 `Vector2`、`Color`、`Rectangle` 等类型以及键码和颜色常量。raylib 和 raymath 的全局函数只在引擎实现中使用。游戏通过 `Renderer` 绘图，使用 `AudioManager` 管理声音，使用 `ResourceManager` 加载纹理与字体。

### 2. CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(Feather2D
  GIT_REPOSITORY https://github.com/<owner>/Feather2D.git
  GIT_TAG main)
FetchContent_MakeAvailable(Feather2D)
target_link_libraries(MyGame PRIVATE Feather2D)
```

### 3. 窗口与主循环

原有的三参数 `initialize(title, width, height)` 仍然可用，默认按 Esc 退出。下面的配置将 Esc 留给游戏菜单，允许缩放窗口并请求 4 倍多重采样。

```cpp
#include "Feather2D.h"

int main() {
    const Feather2D::WindowConfig window{
        .resizable = true,
        .msaa4x = true,
        .exitKey = std::nullopt,
        .fit = Feather2D::MonitorFit{800, 500, 32, 96}
    };
    if (!Feather2D::initialize("My Game", 1280, 800, window))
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

`MonitorFit` 的四个值依次是最小宽度、最小高度、水平预留总宽度和垂直预留总高度。初始化时引擎按请求的宽高比计算窗口尺寸，并相对当前显示器的原点居中。需要自行管理窗口的项目可以省略 `fit`。

| 需求 | 接口 |
| --- | --- |
| 当前显示器编号、原点及尺寸 | `Feather2D::Window::currentMonitor()` |
| 窗口焦点、平台句柄 | `Feather2D::Window::isFocused()`、`Feather2D::Window::nativeHandle()` |
| 最小化时保持联机更新 | `Feather2D::Window::setRunWhenMinimized(true)` |
| 窗口尺寸 | `Feather2D::getScreenWidth()`、`Feather2D::getScreenHeight()` |
| 运行时间、帧间隔、帧率 | `Feather2D::getTime()`、`Feather2D::getDeltaTime()`、`Feather2D::getFPS()` |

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

#include "Feather2D.h"

#if defined(RAYLIB_FUNCTIONS_H) || defined(RAYMATH_H)
#error "Feather2D.h must not expose backend function declarations"
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

int failures = 0;

#define EXPECT(expr)                                                                                         \
    do {                                                                                                     \
        if (!(expr)) {                                                                                       \
            std::fprintf(stderr, "Check failed at line %d: %s\n", __LINE__, #expr);                          \
            ++failures;                                                                                      \
        }                                                                                                    \
    } while (false)

bool near(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) <= eps;
}

void testWindowConfig() {
    using namespace Feather2D;
    const WindowConfig defaults;
    EXPECT(defaults.exitKey == KEY_ESCAPE && !defaults.resizable && !defaults.msaa4x);
    EXPECT(!defaults.fit.has_value());
    // Invalid requests must be rejected before creating a native window.
    EXPECT(!initialize("test", 0, 800));
    EXPECT(!initialize("test", 1280, 800, {.fit = MonitorFit{1400, 500}}));
    EXPECT(!initialize("test", 1280, 800, {.fit = MonitorFit{800, 500, -1, 10}}));
    constexpr auto tint = Renderer::ColorFromRGBA(0x12345678);
    static_assert(tint.r == 0x12 && tint.g == 0x34 && tint.b == 0x56 && tint.a == 0x78);
}

enum class ReflectedRarity { Common = 0, Rare = 1, Epic = 2 };

struct ReflectedCard {
    int id = 0;
    float power = 0.0f;
    bool rare = false;
    std::string name;
    ReflectedRarity rarity = ReflectedRarity::Common;
};

struct TableAnnotation {
    std::array<char, 32> data{};
    std::size_t length = 0;
    consteval TableAnnotation() = default;
    consteval TableAnnotation(const char *text) : data{}, length(0) {
        while (text && text[length] && length < data.size()) {
            data[length] = text[length];
            ++length;
        }
    }
    constexpr std::string_view view() const { return {data.data(), length}; }
};

struct ReflectedStats {
    int attack = 0;
    float speed = 0.0f;
};

struct [[= TableAnnotation("cards")]] ReflectedNestedCard {
    [[= Feather2D::Reflection::FieldName("card_id")]] int id = 0;
    [[= Feather2D::Reflection::Ignore{}]] int internalCode = 0;
    ReflectedStats stats{};
    std::vector<int> tags;
    std::array<float, 3> values{};
    std::vector<ReflectedStats> upgrades;
};

// Test object that does not touch raylib drawing.
class AutoObject : public Feather2D::GameObject {
public:
    static constexpr std::string_view getStaticTypeName() { return "AutoObject"; }
    std::string_view getTypeName() const override { return "AutoObject"; }

    bool init() override {
        ++inits;
        return true;
    }
    void update(float dt) override {
        ++updates;
        lastDelta = dt;
        position_.x += dt;
        if (selfDestroy)
            markForDestroy();
    }
    void render() override { ++renders; }
    void destroy() override {
        ++destroys;
        GameObject::destroy();
    }

    int inits = 0;
    int updates = 0;
    int renders = 0;
    int destroys = 0;
    float lastDelta = 0.0f;
    bool selfDestroy = false;
};

class FactoryObject : public Feather2D::GameObject {
    DECLARE_GAMEOBJECT_CLASS_AS(FactoryObject, "FactoryObject")
public:
    using Feather2D::GameObject::GameObject;

    bool init() override {
        inited = true;
        return true;
    }
    void update(float) override {}
    void render() override {}

    bool inited = false;
};

struct ComponentCounters {
    int destroys = 0;
};

class CounterComponent : public Feather2D::Component {
public:
    explicit CounterComponent(bool failInit = false, bool selfRemove = false,
                              ComponentCounters *counters = nullptr)
        : failInit_(failInit), selfRemove_(selfRemove), counters_(counters) {}

    bool init() override {
        ++inits;
        return !failInit_;
    }
    void update(float dt) override {
        ++updates;
        total += dt;
        if (selfRemove_ && getOwner())
            getOwner()->removeComponent(this);
    }
    void render() override { ++renders; }
    void destroy() override {
        ++destroys;
        if (counters_)
            ++counters_->destroys;
    }

    int inits = 0;
    int updates = 0;
    int renders = 0;
    int destroys = 0;
    float total = 0.0f;

private:
    bool failInit_ = false;
    bool selfRemove_ = false;
    ComponentCounters *counters_ = nullptr;
};

class ComponentHost : public Feather2D::GameObject {
public:
    ComponentHost() = default;
};

void testGameObjectScale() {
    AutoObject obj;
    obj.setSize(100.0f, 50.0f);
    obj.scale(2.0f, 2.0f);
    auto bounds = obj.getBounds();
    EXPECT(near(bounds.width, 200.0) && near(bounds.height, 100.0));
    // Scaling again accumulates on scale without mutating the design size.
    obj.scale(0.5f, 0.5f);
    bounds = obj.getBounds();
    EXPECT(near(bounds.width, 100.0) && near(bounds.height, 50.0));
    EXPECT(near(obj.getSize().x, 100.0) && near(obj.getSize().y, 50.0));
    EXPECT(near(obj.getScale().x, 1.0) && near(obj.getScale().y, 1.0));

    obj.setScale(0.25f, 0.5f);
    bounds = obj.getBounds();
    EXPECT(near(bounds.width, 25.0) && near(bounds.height, 25.0));
}

void testSceneBaseObjects() {
    Feather2D::SceneBase scene;
    auto a = scene.createGameObject<AutoObject>("a");
    EXPECT(a != nullptr);
    EXPECT(scene.createGameObject<AutoObject>("a") == nullptr);
    EXPECT(scene.getGameObjectNum() == 1);
    EXPECT(scene.getGameObjectNum("AutoObject") == 1);
    EXPECT(scene.findGameObject("a") == a);
    EXPECT(scene.findGameObjectAs<AutoObject>("a") == a);

    scene.update(0.5);
    EXPECT(a->updates == 1);
    EXPECT(near(a->lastDelta, 0.5f));
    scene.render();
    EXPECT(a->renders == 1);

    // Inactive objects are skipped by update and render.
    a->setActive(false);
    scene.update(0.1);
    scene.render();
    EXPECT(a->updates == 1 && a->renders == 1);
    a->setActive(true);

    // Objects marked in update are destroyed after the update pass.
    a->selfDestroy = true;
    scene.update(0.1);
    EXPECT(a->updates == 2);
    EXPECT(scene.getGameObjectNum() == 0);
    EXPECT(scene.getGameObjectNum("AutoObject") == 0);
    EXPECT(a->destroys >= 1);
    EXPECT(a->isMarkedForDestroy());

    // Factory-created objects receive generated names and type counters.
    auto f1 = scene.createGameObjectByType("FactoryObject", "named_factory");
    EXPECT(f1 != nullptr);
    EXPECT(f1->getName() == "named_factory");
    EXPECT(scene.getGameObjectNum("FactoryObject") == 1);
    EXPECT(static_cast<FactoryObject *>(f1.get())->inited);

    auto f2 = scene.createGameObjectByType("FactoryObject");
    EXPECT(f2 != nullptr);
    EXPECT(f2->getName() == "FactoryObject1");
    EXPECT(scene.createGameObjectByType("MissingType") == nullptr);

    EXPECT(scene.destroyGameObject("named_factory"));
    EXPECT(scene.getGameObjectNum("FactoryObject") == 1);
    EXPECT(scene.destroyGameObject(f2));
    EXPECT(scene.getGameObjectNum() == 0);
    EXPECT(!scene.destroyGameObject("named_factory"));
}

struct SceneEvent {
    std::string tag;
};

class TestScene : public Feather2D::SceneBase {
public:
    TestScene(std::string sceneName, std::vector<std::string> &eventLog)
        : name(std::move(sceneName)), log(eventLog) {}

    bool init() override {
        log.push_back("init:" + name);
        return initResult;
    }
    void update(double) override {
        ++updates;
        log.push_back("update:" + name);
        if (onUpdate)
            onUpdate();
    }
    void render() override {
        ++renders;
        log.push_back("render:" + name);
    }
    void destroy() override {
        log.push_back("destroy:" + name);
        SceneBase::destroy();
    }

    std::string name;
    std::vector<std::string> &log;
    std::function<void()> onUpdate;
    bool initResult = true;
    int updates = 0;
    int renders = 0;
};

void testSceneManager() {
    std::vector<std::string> log;
    Feather2D::SceneManager manager;
    auto a = std::make_shared<TestScene>("A", log);
    auto b = std::make_shared<TestScene>("B", log);
    auto c = std::make_shared<TestScene>("C", log);

    manager.PushScene(a);
    EXPECT(manager.GetSceneCount() == 0);
    EXPECT(manager.HasPendingChanges());
    manager.Update(0.016);
    EXPECT(manager.GetSceneCount() == 1);
    EXPECT(manager.GetCurrentScene() == a);
    EXPECT(a->updates == 1);
    EXPECT(log.size() == 2 && log[0] == "init:A" && log[1] == "update:A");

    // Pushing from inside update is deferred until the next update.
    bool pushed = false;
    a->onUpdate = [&]() {
        if (!pushed) {
            pushed = true;
            manager.PushScene(b);
        }
    };
    manager.Update(0.016);
    EXPECT(manager.GetSceneCount() == 1);
    EXPECT(manager.GetCurrentScene() == a);
    manager.Update(0.016);
    EXPECT(manager.GetSceneCount() == 2);
    EXPECT(manager.GetCurrentScene() == b);
    EXPECT(a->updates == 2);
    EXPECT(b->updates == 1);

    // Rendering draws from bottom to top.
    log.clear();
    manager.Render();
    EXPECT(log.size() == 2 && log[0] == "render:A" && log[1] == "render:B");

    manager.PopScene();
    EXPECT(manager.GetSceneCount() == 2); // still deferred
    manager.ApplyPending();
    EXPECT(manager.GetSceneCount() == 1);
    EXPECT(manager.GetCurrentScene() == a);
    EXPECT(log.size() == 3 && log[2] == "destroy:B");

    log.clear();
    manager.ReplaceScene(c);
    manager.ApplyPending();
    EXPECT(manager.GetSceneCount() == 1);
    EXPECT(manager.GetCurrentScene() == c);
    EXPECT(log.size() == 2 && log[0] == "init:C" && log[1] == "destroy:A");

    // Failed init keeps the existing scene.
    log.clear();
    auto bad = std::make_shared<TestScene>("Bad", log);
    bad->initResult = false;
    manager.ReplaceScene(bad);
    manager.ApplyPending();
    EXPECT(manager.GetCurrentScene() == c);

    manager.ClearScenes();
    manager.ApplyPending();
    EXPECT(manager.IsEmpty());
    EXPECT(manager.GetCurrentScene() == nullptr);

    // Factory overload.
    manager.PushScene([&]() { return std::make_shared<TestScene>("F", log); });
    manager.ApplyPending();
    EXPECT(manager.GetSceneCount() == 1);
    auto factoryScene = std::dynamic_pointer_cast<TestScene>(manager.GetCurrentScene());
    EXPECT(factoryScene && factoryScene->name == "F");
}

void testFixedTimestep() {
    Feather2D::FixedTimestep timestep(0.01, 4);
    int steps = 0;
    double stepped = 0.0;
    auto step = [&](double dt) {
        ++steps;
        stepped += dt;
    };

    int ran = timestep.advance(0.025, step);
    EXPECT(ran == 2 && steps == 2);
    EXPECT(near(stepped, 0.02));
    EXPECT(near(timestep.getAccumulator(), 0.005));
    EXPECT(near(timestep.getAlpha(), 0.5));

    ran = timestep.advance(0.005, step);
    EXPECT(ran == 1 && steps == 3);
    EXPECT(near(timestep.getAlpha(), 0.0, 1e-5));

    // Huge frame delta is clamped to maxFrameDelta (0.25), then capped at 4 steps.
    timestep.reset();
    steps = 0;
    ran = timestep.advance(2.0, step);
    EXPECT(ran == 4 && steps == 4);
    EXPECT(timestep.getAccumulator() < timestep.getFixedDelta());

    // Negative delta is ignored.
    timestep.reset();
    ran = timestep.advance(-1.0, step);
    EXPECT(ran == 0);
    EXPECT(near(timestep.getAlpha(), 0.0));
}

void testTimer() {
    Feather2D::Timer timer(0.5, false);
    EXPECT(!timer.isRunning());
    EXPECT(!timer.update(1.0));
    timer.start(0.5, false);
    EXPECT(timer.isRunning());
    EXPECT(!timer.update(0.2));
    EXPECT(!timer.update(0.2));
    EXPECT(timer.update(0.1));
    EXPECT(!timer.isRunning());
    EXPECT(!timer.update(1.0));

    timer.start(0.25, true);
    EXPECT(timer.update(0.3));
    EXPECT(timer.isRunning());
    EXPECT(near(timer.getElapsed(), 0.05));
    EXPECT(!timer.update(0.1));
    EXPECT(timer.update(0.2)); // 0.05 + 0.2 == 0.25
    EXPECT(timer.isRunning());
    timer.stop();
    EXPECT(!timer.isRunning());
    EXPECT(!timer.update(0.5));
    timer.restart();
    EXPECT(timer.isRunning());
    EXPECT(near(timer.getElapsed(), 0.0));
    timer.reset();
    EXPECT(!timer.isRunning() && near(timer.getElapsed(), 0.0));
}

void testEventBus() {
    struct Evt {
        int value;
    };
    struct Other {
        int value;
    };

    Feather2D::EventBus bus;
    std::vector<int> seen;
    auto h1 = bus.Subscribe<Evt>([&](const Evt &e) { seen.push_back(e.value); });
    auto h2 = bus.Subscribe<Evt>([&](const Evt &e) {
        if (e.value == 1)
            bus.Unsubscribe<Evt>(h1);
        seen.push_back(e.value * 10);
    });
    auto other = bus.Subscribe<Other>([](const Other &) {});
    EXPECT(bus.handlerCount<Evt>() == 2);

    bus.Publish(Evt{1});
    bus.Publish(Evt{2});
    bus.Publish(Other{5});
    EXPECT(seen.size() == 3 && seen[0] == 1 && seen[1] == 10 && seen[2] == 20);
    EXPECT(bus.handlerCount<Evt>() == 1);
    EXPECT(bus.Unsubscribe<Evt>(h2));
    EXPECT(!bus.Unsubscribe<Evt>(h2));
    EXPECT(bus.handlerCount<Evt>() == 0);
    EXPECT(bus.Unsubscribe(other));
    EXPECT(bus.handlerCount<Other>() == 0);

    bus.Subscribe<Evt>([&](const Evt &e) { seen.push_back(e.value); });
    bus.clear();
    bus.Publish(Evt{9});
    EXPECT(seen.size() == 3);
}

void testInputManager() {
    Feather2D::InputManager input;
    EXPECT(Feather2D::InputManager::KeyFromName("space") == KEY_SPACE);
    EXPECT(Feather2D::InputManager::KeyFromName("W") == KEY_W);
    EXPECT(Feather2D::InputManager::KeyFromName("left") == KEY_LEFT);
    EXPECT(Feather2D::InputManager::KeyFromName("f3") == KEY_F3);
    EXPECT(Feather2D::InputManager::KeyFromName("9") == KEY_NINE);
    EXPECT(Feather2D::InputManager::KeyFromName("unknown") == 0);
    EXPECT(Feather2D::InputManager::MouseButtonFromName("mouse_left") == MOUSE_BUTTON_LEFT);

    std::set<int> keysDown;
    std::set<int> mouseDown;
    input.SetKeyStateProvider([&](int key) { return keysDown.count(key) > 0; });
    input.SetMouseButtonProvider([&](int button) { return mouseDown.count(button) > 0; });
    input.BindAction("jump", {KEY_SPACE, KEY_W});
    input.BindMouseButton("jump", MOUSE_BUTTON_LEFT);
    EXPECT(input.HasAction("jump") && input.HasAction("dash") == false);

    input.Update();
    EXPECT(!input.IsKeyDown(KEY_SPACE));
    EXPECT(!input.IsActionDown("jump"));

    keysDown.insert(KEY_SPACE);
    input.Update();
    EXPECT(input.IsKeyDown(KEY_SPACE));
    EXPECT(input.IsKeyPressed(KEY_SPACE));
    EXPECT(!input.IsKeyReleased(KEY_SPACE));
    EXPECT(input.IsActionDown("jump"));
    EXPECT(input.IsActionPressed("jump"));
    EXPECT(!input.IsActionReleased("jump"));

    input.Update();
    EXPECT(input.IsKeyDown(KEY_SPACE));
    EXPECT(!input.IsKeyPressed(KEY_SPACE));
    EXPECT(input.IsActionDown("jump"));
    EXPECT(!input.IsActionPressed("jump"));

    keysDown.erase(KEY_SPACE);
    keysDown.insert(KEY_W);
    input.Update();
    EXPECT(input.IsKeyReleased(KEY_SPACE));
    EXPECT(input.IsKeyPressed(KEY_W));
    EXPECT(input.IsActionPressed("jump"));
    EXPECT(input.IsActionReleased("jump"));

    // Mouse button binding also triggers the action.
    mouseDown.insert(MOUSE_BUTTON_LEFT);
    input.Update();
    EXPECT(input.IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    EXPECT(input.IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
    EXPECT(input.IsActionPressed("jump"));
    mouseDown.erase(MOUSE_BUTTON_LEFT);
    input.Update();
    EXPECT(input.IsMouseButtonReleased(MOUSE_BUTTON_LEFT));
    EXPECT(input.IsActionReleased("jump"));

    input.UnbindAction("jump");
    EXPECT(!input.HasAction("jump"));
    EXPECT(!input.IsActionDown("jump"));

    // JSON bindings file.
    const auto path = (std::filesystem::temp_directory_path() / "engine_input_bindings_test.json").string();
    EXPECT(Feather2D::FileUtils::WriteAllText(
        path, R"({"actions":{"move_left":["a","left"],"fire":["space","mouse_left"]}})"));
    Feather2D::InputManager jsonInput;
    EXPECT(jsonInput.LoadBindingsJSON(path));
    EXPECT(jsonInput.HasAction("move_left"));
    EXPECT(jsonInput.HasAction("fire"));
    EXPECT(!jsonInput.LoadBindingsJSON(path + ".missing"));
    std::error_code ec;
    std::filesystem::remove(path, ec);

    bool aDown = false;
    jsonInput.SetKeyStateProvider([&](int key) { return aDown && key == KEY_A; });
    jsonInput.SetMouseButtonProvider([](int) { return false; });
    jsonInput.Update();
    EXPECT(!jsonInput.IsActionDown("move_left"));
    aDown = true;
    jsonInput.Update();
    EXPECT(jsonInput.IsActionPressed("move_left"));
    jsonInput.Update();
    EXPECT(jsonInput.IsActionDown("move_left") && !jsonInput.IsActionPressed("move_left"));
}

void testComponents() {
    ComponentHost host;
    ComponentCounters counters;
    auto *counter = host.addComponent<CounterComponent>(false, false, &counters);
    EXPECT(counter != nullptr);
    EXPECT(counter->inits == 1);
    EXPECT(counter->getOwner() == &host);
    EXPECT(host.getComponentCount() == 1);
    EXPECT(host.getComponent<CounterComponent>() == counter);
    EXPECT(host.getComponents<CounterComponent>().size() == 1);
    EXPECT(host.hasComponent<CounterComponent>());
    EXPECT(!host.hasComponent<Feather2D::Animator>());

    host.update(0.5f);
    EXPECT(counter->updates == 1 && near(counter->total, 0.5f));

    counter->setEnabled(false);
    host.update(0.5f);
    host.renderComponents();
    EXPECT(counter->updates == 1 && counter->renders == 0);
    counter->setEnabled(true);
    host.renderComponents();
    EXPECT(counter->renders == 1);

    // Failing init cancels attachment.
    auto *failed = host.addComponent<CounterComponent>(true);
    EXPECT(failed == nullptr);
    EXPECT(host.getComponentCount() == 1);

    // Self-removal during update is safe; destroy() runs on removal.
    ComponentCounters tempCounters;
    auto *temp = host.addComponent<CounterComponent>(false, true, &tempCounters);
    EXPECT(temp != nullptr && host.getComponentCount() == 2);
    host.update(0.25f);
    EXPECT(host.getComponentCount() == 1);
    EXPECT(tempCounters.destroys == 1);
    EXPECT(host.getComponent<CounterComponent>() == counter);
    EXPECT(counter->updates == 2 && near(counter->total, 0.75f));

    EXPECT(host.removeComponent<CounterComponent>());
    EXPECT(host.getComponentCount() == 0);
    EXPECT(counters.destroys == 1);
    EXPECT(!host.removeComponent<CounterComponent>());
    EXPECT(!host.removeComponent(nullptr));

    // Destroying the owner destroys its components; destroy is idempotent.
    ComponentCounters ownerCounters;
    ComponentHost owner;
    owner.addComponent<CounterComponent>(false, false, &ownerCounters);
    EXPECT(owner.getComponentCount() == 1);
    owner.destroy();
    EXPECT(owner.isMarkedForDestroy());
    EXPECT(owner.getComponentCount() == 0);
    EXPECT(ownerCounters.destroys == 1);
    owner.destroy();
    EXPECT(ownerCounters.destroys == 1);
}

void testAnimation() {
    Feather2D::AnimationClip clip("walk", true, 0.1f);
    clip.addFrame({0, 0, 16, 16}, 0.1f);
    clip.addFrame({16, 0, 16, 16}, 0.2f);
    clip.addFrame({32, 0, 16, 16}, 0.1f);
    EXPECT(clip.getFrameCount() == 3);
    EXPECT(near(clip.getDuration(), 0.4));
    EXPECT(clip.getFrameIndexAt(0.0) == 0);
    EXPECT(clip.getFrameIndexAt(0.05) == 0);
    EXPECT(clip.getFrameIndexAt(0.1) == 1);
    EXPECT(clip.getFrameIndexAt(0.29) == 1);
    EXPECT(clip.getFrameIndexAt(0.3) == 2);
    EXPECT(clip.getFrameIndexAt(0.39) == 2);
    EXPECT(clip.getFrameIndexAt(0.4) == 0);
    EXPECT(clip.getFrameIndexAt(0.41) == 0);

    Feather2D::AnimationClip oneShot("hit", false, 0.1f);
    oneShot.addFrame({0, 0, 8, 8}, 0.2f);
    oneShot.addFrame({8, 0, 8, 8}, 0.2f);
    EXPECT(oneShot.getFrameIndexAt(0.0) == 0);
    EXPECT(oneShot.getFrameIndexAt(0.3) == 1);
    EXPECT(oneShot.getFrameIndexAt(10.0) == 1);
    Feather2D::AnimationClip empty;
    EXPECT(empty.empty() && empty.getFrameIndexAt(1.0) == -1);

    const auto path = (std::filesystem::temp_directory_path() / "engine_anim_test.json").string();
    const char *json = R"({
      "animations": {
        "idle": {
          "loop": true,
          "frameDuration": 0.25,
          "frames": [
            {"x": 0, "y": 0, "width": 16, "height": 16},
            {"x": 16, "y": 0, "width": 16, "height": 16, "duration": 0.5}
          ]
        },
        "attack": {
          "loop": false,
          "frames": [
            {"x": 0, "y": 16, "width": 16, "height": 16, "duration": 0.1}
          ]
        }
      }
    })";
    EXPECT(Feather2D::FileUtils::WriteAllText(path, json));
    std::unordered_map<std::string, Feather2D::AnimationClip> clips;
    EXPECT(Feather2D::LoadAnimationClipsJSON(path, clips));
    EXPECT(clips.size() == 2);
    EXPECT(clips["idle"].getFrameCount() == 2);
    EXPECT(near(clips["idle"].getDuration(), 0.75));
    EXPECT(clips["idle"].isLooping());
    EXPECT(!clips["attack"].isLooping());

    Feather2D::Animator animator;
    EXPECT(animator.loadClipsFromJSON(path));
    EXPECT(animator.getClipCount() == 2);
    EXPECT(animator.hasClip("idle") && animator.hasClip("attack"));
    EXPECT(!animator.play("missing"));
    std::vector<int> frameEvents;
    animator.setFrameChangedCallback([&](int frame) { frameEvents.push_back(frame); });
    EXPECT(animator.play("idle"));
    EXPECT(animator.isPlaying() && animator.getCurrentClipName() == "idle");
    EXPECT(animator.getCurrentFrameIndex() == 0);
    EXPECT(near(animator.getCurrentFrameRect().x, 0.0));
    animator.update(0.1f);
    EXPECT(animator.getCurrentFrameIndex() == 0);
    animator.update(0.2f);
    EXPECT(animator.getCurrentFrameIndex() == 1);
    EXPECT(near(animator.getCurrentFrameRect().x, 16.0));
    animator.update(0.2f);
    EXPECT(animator.getCurrentFrameIndex() == 1);
    animator.update(0.25f);
    EXPECT(animator.getCurrentFrameIndex() == 0);
    EXPECT(frameEvents.size() == 3 && frameEvents[0] == 0 && frameEvents[1] == 1 &&
           frameEvents[2] == 0);

    // Pause/resume and speed.
    animator.pause();
    animator.update(1.0f);
    EXPECT(near(animator.getCurrentTime(), 0.0));
    animator.setSpeed(2.0f);
    animator.resume();
    animator.update(0.1f);
    EXPECT(near(animator.getCurrentTime(), 0.2));

    // One-shot clip finishes and stops at the last frame.
    Feather2D::Animator attackAnimator;
    attackAnimator.addClip(clips["attack"]);
    EXPECT(attackAnimator.play("attack", true));
    attackAnimator.update(0.05f);
    EXPECT(attackAnimator.isPlaying() && !attackAnimator.isFinished());
    attackAnimator.update(0.1f);
    EXPECT(!attackAnimator.isPlaying());
    EXPECT(attackAnimator.isFinished());
    EXPECT(attackAnimator.getCurrentFrameIndex() == 0);
    EXPECT(near(attackAnimator.getCurrentTime(), 0.1));
    attackAnimator.update(0.5f);
    EXPECT(near(attackAnimator.getCurrentTime(), 0.1));
    // Replaying a finished one-shot clip restarts from frame 0.
    EXPECT(attackAnimator.play("attack"));
    EXPECT(attackAnimator.isPlaying());
    EXPECT(near(attackAnimator.getCurrentTime(), 0.0));
    EXPECT(attackAnimator.removeClip("attack"));
    EXPECT(!attackAnimator.hasClip("attack"));
    EXPECT(attackAnimator.getCurrentClip() == nullptr);

    // Animator works as a component driven by GameObject auto-update.
    ComponentHost host;
    auto *hostAnimator = host.addComponent<Feather2D::Animator>();
    EXPECT(hostAnimator != nullptr && hostAnimator->loadClipsFromJSON(path));
    EXPECT(hostAnimator->play("idle"));
    host.update(0.3f);
    EXPECT(hostAnimator->getCurrentFrameIndex() == 1);

    std::error_code ec;
    std::filesystem::remove(path, ec);
}

void testPhysicsWorld2D() {
    Feather2D::PhysicsWorld2D world({0.0f, 1000.0f});
    world.addBody({0, 100, 100, 10}, true);
    const int bodyId = world.addBody({10, 0, 10, 10});
    EXPECT(bodyId > 0);
    auto *body = world.getBody(bodyId);
    EXPECT(body != nullptr);
    for (int i = 0; i < 200; ++i)
        world.step(0.01f);
    body = world.getBody(bodyId);
    EXPECT(near(body->position.y, 90.0f, 0.01f));
    EXPECT(body->grounded);
    EXPECT(near(body->velocity.y, 0.0, 1e-4));
    EXPECT(!body->hitWall && !body->hitCeiling);

    // Horizontal wall collision.
    world.clear();
    world.addBody({30, 50, 10, 100}, true);
    const int moverId = world.addBody({10, 60, 10, 10});
    auto *mover = world.getBody(moverId);
    mover->gravityScale = 0.0f;
    mover->velocity.x = 200.0f;
    world.step(0.2f);
    EXPECT(near(mover->position.x, 20.0f, 0.01f));
    EXPECT(mover->hitWall);
    EXPECT(near(mover->velocity.x, 0.0));

    // Ceiling collision.
    world.clear();
    world.addBody({0, 20, 100, 10}, true);
    const int ceilingBody = world.addBody({10, 40, 10, 10});
    auto *riser = world.getBody(ceilingBody);
    riser->gravityScale = 0.0f;
    riser->velocity.y = -100.0f;
    world.step(0.2f);
    EXPECT(near(riser->position.y, 30.0f, 0.01f));
    EXPECT(riser->hitCeiling);
    EXPECT(near(riser->velocity.y, 0.0));

    // One-way platform: blocks falling from above, ignores rising from below.
    world.clear();
    const int platformId = world.addBody({0, 100, 100, 10}, true);
    world.getBody(platformId)->oneWay = true;
    const int fallerId = world.addBody({10, 50, 10, 10});
    auto *faller = world.getBody(fallerId);
    faller->gravityScale = 0.0f;
    faller->velocity.y = 100.0f;
    world.step(0.55f);
    EXPECT(near(faller->position.y, 90.0f, 0.01f));
    EXPECT(faller->grounded);
    const int underId = world.addBody({60, 130, 10, 10});
    auto *under = world.getBody(underId);
    under->gravityScale = 0.0f;
    under->velocity.y = -100.0f;
    world.step(0.35f);
    EXPECT(near(under->position.y, 95.0f, 0.01f));
    EXPECT(!under->grounded);

    // Layer/mask filtering: body mask excludes wall layer.
    world.clear();
    world.addBody({30, 50, 10, 10}, true, 2, Feather2D::kPhysicsLayerAll);
    const int ghostId = world.addBody({10, 50, 10, 10}, false, 1, 1);
    auto *ghost = world.getBody(ghostId);
    ghost->gravityScale = 0.0f;
    ghost->velocity.x = 200.0f;
    world.step(0.1f);
    EXPECT(near(ghost->position.x, 30.0f, 0.01f));
    EXPECT(!ghost->hitWall);

    // Triggers do not block movement but appear in overlap queries.
    world.clear();
    const int triggerId = world.addBody({0, 0, 50, 50}, true, 4, Feather2D::kPhysicsLayerAll);
    world.getBody(triggerId)->trigger = true;
    const int passerId = world.addBody({-10, 10, 20, 10});
    auto *passer = world.getBody(passerId);
    passer->gravityScale = 0.0f;
    passer->velocity.x = 100.0f;
    world.step(0.5f);
    EXPECT(near(passer->position.x, 40.0f, 0.01f));
    auto hits = world.queryOverlap({45, 15, 1, 1});
    EXPECT(hits.size() == 2);
    EXPECT(world.checkCollision({45, 15, 1, 1}));
    EXPECT(world.queryOverlap({45, 15, 1, 1}, 4).size() == 1);

    // Raycast against static boxes, nearest hit wins, mask filtering works.
    world.clear();
    const int boxId = world.addBody({100, 0, 20, 20}, true, 1);
    world.addBody({150, 0, 20, 20}, true, 1);
    Feather2D::RaycastHit2D hit;
    EXPECT(world.raycast({0, 10}, {1, 0}, 200.0f, hit));
    EXPECT(hit.hit && hit.bodyId == boxId);
    EXPECT(near(hit.distance, 100.0, 0.001));
    EXPECT(near(hit.point.x, 100.0, 0.001) && near(hit.point.y, 10.0, 0.001));
    EXPECT(near(hit.normal.x, -1.0) && near(hit.normal.y, 0.0));
    EXPECT(!world.raycast({0, 10}, {0, 1}, 5.0f, hit));
    Feather2D::RaycastHit2D masked;
    EXPECT(!world.raycast({0, 10}, {1, 0}, 200.0f, 2, masked));
    const int nearId = world.addBody({50, 0, 10, 20}, true, 1);
    EXPECT(world.raycast({0, 10}, {1, 0}, 200.0f, hit));
    EXPECT(hit.bodyId == nearId && near(hit.distance, 50.0, 0.001));
    EXPECT(world.removeBody(nearId));
    EXPECT(!world.removeBody(nearId));
    EXPECT(world.getBody(nearId) == nullptr);
    EXPECT(world.getBodyCount() == 2);
}

void testUI() {
    Feather2D::UICanvas canvas;
    auto button = canvas.addElement<Feather2D::UIButton>();
    button->bounds = {10, 10, 100, 30};
    int clicks = 0;
    button->onClick = [&]() { ++clicks; };

    Feather2D::UIInput press;
    press.mousePosition = {20, 20};
    press.mouseDown = true;
    press.mousePressed = true;
    canvas.update(press);
    EXPECT(button->isHovered());
    EXPECT(button->isPressed());
    EXPECT(clicks == 0);

    Feather2D::UIInput release;
    release.mousePosition = {20, 20};
    release.mouseDown = false;
    release.mouseReleased = true;
    canvas.update(release);
    EXPECT(clicks == 1);
    EXPECT(button->isHovered());
    EXPECT(!button->isPressed());

    Feather2D::UIInput outsidePress;
    outsidePress.mousePosition = {0, 0};
    outsidePress.mouseDown = true;
    outsidePress.mousePressed = true;
    canvas.update(outsidePress);
    EXPECT(!button->isHovered());
    Feather2D::UIInput outsideRelease;
    outsideRelease.mousePosition = {0, 0};
    outsideRelease.mouseReleased = true;
    canvas.update(outsideRelease);
    EXPECT(clicks == 1);

    // Press inside, release outside: no click and pressed state resets.
    canvas.update(press);
    EXPECT(button->isPressed());
    canvas.update(outsideRelease);
    EXPECT(!button->isPressed());
    EXPECT(clicks == 1);

    // Disabled buttons ignore input.
    button->enabled = false;
    canvas.update(press);
    EXPECT(!button->isHovered() && !button->isPressed());
    canvas.update(release);
    EXPECT(clicks == 1);
    button->enabled = true;

    // Topmost overlapping button receives the click; lower one is blocked.
    auto lower = canvas.addElement<Feather2D::UIButton>();
    lower->bounds = {200, 10, 100, 30};
    int lowerClicks = 0;
    lower->onClick = [&]() { ++lowerClicks; };
    auto upper = canvas.addElement<Feather2D::UIButton>();
    upper->bounds = {200, 10, 100, 30};
    int upperClicks = 0;
    upper->onClick = [&]() { ++upperClicks; };
    Feather2D::UIInput overlapPress;
    overlapPress.mousePosition = {220, 20};
    overlapPress.mouseDown = true;
    overlapPress.mousePressed = true;
    canvas.update(overlapPress);
    EXPECT(upper->isPressed());
    EXPECT(!lower->isHovered() && !lower->isPressed());
    Feather2D::UIInput overlapRelease;
    overlapRelease.mousePosition = {220, 20};
    overlapRelease.mouseReleased = true;
    canvas.update(overlapRelease);
    EXPECT(upperClicks == 1 && lowerClicks == 0);

    // A panel on top blocks a covered button.
    auto covered = canvas.addElement<Feather2D::UIButton>();
    covered->bounds = {300, 10, 100, 30};
    int coveredClicks = 0;
    covered->onClick = [&]() { ++coveredClicks; };
    auto panel = canvas.addElement<Feather2D::UIPanel>();
    panel->bounds = {300, 10, 100, 30};
    Feather2D::UIInput coveredPress;
    coveredPress.mousePosition = {320, 20};
    coveredPress.mouseDown = true;
    coveredPress.mousePressed = true;
    canvas.update(coveredPress);
    Feather2D::UIInput coveredRelease;
    coveredRelease.mousePosition = {320, 20};
    coveredRelease.mouseReleased = true;
    canvas.update(coveredRelease);
    EXPECT(coveredClicks == 0);
    EXPECT(panel->blocksPointer());

    // Labels never block pointer input.
    auto label = canvas.addElement<Feather2D::UILabel>();
    label->bounds = {400, 10, 100, 30};
    label->text = "hello";
    EXPECT(!label->blocksPointer());
    EXPECT(canvas.getElementCount() == 6);
    EXPECT(canvas.getElement(0) == button);
    EXPECT(canvas.removeElement(button.get()));
    EXPECT(canvas.getElementCount() == 5);
    EXPECT(!canvas.removeElement(nullptr));
    canvas.clear();
    EXPECT(canvas.getElementCount() == 0);

    // UIInput from InputManager.
    Feather2D::InputManager input;
    bool mouseDown = false;
    input.SetKeyStateProvider([](int) { return false; });
    input.SetMouseButtonProvider([&](int b) { return b == MOUSE_BUTTON_LEFT && mouseDown; });
    input.Update();
    auto ui = Feather2D::UIInput::FromInputManager(input);
    EXPECT(!ui.mouseDown && !ui.mousePressed && !ui.mouseReleased);
    mouseDown = true;
    input.Update();
    ui = Feather2D::UIInput::FromInputManager(input);
    EXPECT(ui.mouseDown && ui.mousePressed && !ui.mouseReleased);
    mouseDown = false;
    input.Update();
    ui = Feather2D::UIInput::FromInputManager(input);
    EXPECT(!ui.mouseDown && !ui.mousePressed && ui.mouseReleased);
}

void testTileMap() {
    const auto path = (std::filesystem::temp_directory_path() / "engine_tilemap_test.json").string();
    const char *json = R"({
      "width": 4, "height": 3,
      "tileWidth": 32, "tileHeight": 32,
      "tileset": {"tileWidth": 16, "tileHeight": 16, "columns": 4},
      "solidTiles": [1, 3],
      "layers": [
        {"name": "ground", "collide": true, "data": [
          1, 1, 0, 2,
          1, 0, 0, 2,
          1, 1, 1, 1
        ]},
        {"name": "decor", "collide": false, "data": [
          0, 0, 3, 0,
          0, 0, 0, 0,
          0, 0, 0, 0
        ]}
      ]
    })";
    EXPECT(Feather2D::FileUtils::WriteAllText(path, json));

    Feather2D::TileMap map;
    EXPECT(map.loadFromJSONFile(path));
    EXPECT(map.getWidth() == 4 && map.getHeight() == 3);
    EXPECT(near(map.getTileWidth(), 32.0) && near(map.getTileHeight(), 32.0));
    EXPECT(map.getTilesetTileWidth() == 16 && map.getTilesetTileHeight() == 16);
    EXPECT(map.getTilesetColumns() == 4);
    EXPECT(map.getLayerCount() == 2);
    EXPECT(map.getLayerIndex("ground") == 0);
    EXPECT(map.getLayerIndex("decor") == 1);
    EXPECT(map.getLayerIndex("missing") == -1);
    EXPECT(map.findLayer("ground") == map.getLayer(0));
    EXPECT(map.getLayer(0)->collide && !map.getLayer(1)->collide);
    EXPECT(map.getTile(0, 0, 0) == 1);
    EXPECT(map.getTile(0, 3, 0) == 2);
    EXPECT(map.getTile(1, 2, 0) == 3);
    EXPECT(map.getTile(0, 99, 0) == 0);
    EXPECT(map.getTile(99, 0, 0) == 0);

    EXPECT(map.isSolidTile(1) && !map.isSolidTile(2) && map.isSolidTile(3));
    EXPECT(!map.isSolidTile(0));
    EXPECT(map.isSolidAt(0, 0));
    EXPECT(!map.isSolidAt(2, 0)); // tile 0 in collide layer, decor layer non-colliding
    EXPECT(map.isSolidAt(2, 2));
    map.getLayer(1)->collide = true;
    EXPECT(map.isSolidAt(2, 0)); // decor tile 3 is solid and now collides
    map.getLayer(1)->collide = false;
    EXPECT(!map.isSolidAt(-1, 0) && !map.isSolidAt(4, 0));

    EXPECT(map.isSolidAtWorld(10, 10));
    EXPECT(!map.isSolidAtWorld(70, 10));
    EXPECT(map.isSolidAtWorld(0, 70));
    int tx = 0, ty = 0;
    map.worldToTile(33, 65, tx, ty);
    EXPECT(tx == 1 && ty == 2);
    auto pos = map.tileToWorld(2, 1);
    EXPECT(near(pos.x, 64.0) && near(pos.y, 32.0));
    auto rect = map.tileRect(1, 2);
    EXPECT(near(rect.x, 32.0) && near(rect.y, 64.0) && near(rect.width, 32.0) &&
           near(rect.height, 32.0));

    EXPECT(map.rectangleCollides({10, 10, 10, 10}));
    EXPECT(!map.rectangleCollides({70, 10, 10, 10}));
    EXPECT(map.rectangleCollides({0, 80, 128, 16}));
    EXPECT(!map.rectangleCollides({64, 0, 32, 32})); // empty cell + non-colliding decor
    EXPECT(map.rectangleCollides({0, 0, 1, 1}));
    EXPECT(!map.rectangleCollides({128, 0, 10, 10}));

    EXPECT(map.setTile(0, 1, 1, 1));
    EXPECT(map.getTile(0, 1, 1) == 1);
    EXPECT(map.isSolidAt(1, 1));
    EXPECT(!map.setTile(0, 99, 1, 1));
    EXPECT(!map.setTile(0, 1, 1, -1));
    EXPECT(map.addLayer("extra") == 2);
    EXPECT(map.getLayerCount() == 3);
    EXPECT(map.setTile(2, 3, 2, 1));
    EXPECT(map.isSolidAt(3, 2));

    // Invalid maps are rejected without corrupting the loaded map.
    EXPECT(Feather2D::FileUtils::WriteAllText(path, R"({"width":2,"height":2,"tileWidth":16,
        "tileHeight":16,"layers":[{"name":"bad","data":[1,2,3]}]})"));
    EXPECT(!map.loadFromJSONFile(path));
    EXPECT(map.getWidth() == 4);
    EXPECT(!map.loadFromJSONFile(path + ".missing"));

    std::error_code ec;
    std::filesystem::remove(path, ec);
}

void testParticles() {
    Feather2D::ParticleSystem particles(4);
    EXPECT(particles.getCapacity() == 4);
    EXPECT(particles.getActiveCount() == 0);

    Feather2D::ParticleConfig config;
    config.lifetimeMin = config.lifetimeMax = 1.0f;
    config.speedMin = config.speedMax = 100.0f;
    config.angleMin = config.angleMax = 0.0f;
    config.gravity = {0.0f, 0.0f};
    config.startSize = 4.0f;
    config.endSize = 2.0f;
    config.startColor = {255, 0, 0, 255};
    config.endColor = {0, 0, 255, 0};
    config.burstCount = 2;

    particles.emit({5.0f, 6.0f}, config);
    EXPECT(particles.getActiveCount() == 2);
    const auto &list = particles.getParticles();
    const Feather2D::Particle *first = nullptr;
    for (const auto &p : list) {
        if (p.active) {
            first = &p;
            break;
        }
    }
    EXPECT(first != nullptr);
    EXPECT(near(first->position.x, 5.0) && near(first->position.y, 6.0));
    EXPECT(near(first->velocity.x, 100.0) && near(first->velocity.y, 0.0));
    EXPECT(near(first->size, 4.0));
    EXPECT(first->color.r == 255 && first->color.b == 0 && first->color.a == 255);

    particles.update(0.5f);
    EXPECT(near(first->position.x, 55.0, 0.01)); // 5 + 100 * 0.5
    EXPECT(near(first->size, 3.0, 0.01));
    EXPECT(first->color.r >= 126 && first->color.r <= 129);
    EXPECT(first->color.b >= 126 && first->color.b <= 129);
    EXPECT(first->color.a >= 126 && first->color.a <= 129);

    particles.update(0.6f);
    EXPECT(particles.getActiveCount() == 0);

    // Gravity/acceleration moves the particle; lifetime expiry removes it.
    particles.clear();
    config.startSize = config.endSize = 2.0f;
    config.lifetimeMin = config.lifetimeMax = 2.0f;
    config.speedMin = config.speedMax = 0.0f;
    config.gravity = {0.0f, 100.0f};
    particles.emit({0.0f, 0.0f}, config, 1);
    particles.update(1.0f);
    const auto &one = particles.getParticles();
    bool found = false;
    for (const auto &p : one) {
        if (p.active) {
            found = true;
            EXPECT(near(p.position.x, 0.0, 0.01));
            EXPECT(near(p.position.y, 100.0, 0.01));
            EXPECT(near(p.velocity.y, 100.0, 0.01));
        }
    }
    EXPECT(found);

    // Capacity is respected: overflowing emits recycle slots.
    particles.clear();
    config.gravity = {0.0f, 0.0f};
    config.lifetimeMin = config.lifetimeMax = 10.0f;
    particles.emit({0.0f, 0.0f}, config, 10);
    EXPECT(particles.getActiveCount() == 4);
    particles.update(0.01f);
    EXPECT(particles.getActiveCount() == 4);
    particles.clear();
    EXPECT(particles.getActiveCount() == 0);
    EXPECT(!particles.getParticles()[0].active);

    // Deterministic random stream with the same seed.
    Feather2D::ParticleSystem a(8), b(8);
    a.setSeed(12345);
    b.setSeed(12345);
    Feather2D::ParticleConfig randomConfig;
    randomConfig.lifetimeMin = 0.5f;
    randomConfig.lifetimeMax = 1.5f;
    randomConfig.speedMin = 10.0f;
    randomConfig.speedMax = 100.0f;
    randomConfig.angleMin = 0.0f;
    randomConfig.angleMax = 6.28f;
    a.emit({0, 0}, randomConfig, 5);
    b.emit({0, 0}, randomConfig, 5);
    for (std::size_t i = 0; i < a.getParticles().size(); ++i) {
        const auto &pa = a.getParticles()[i];
        const auto &pb = b.getParticles()[i];
        EXPECT(pa.active == pb.active);
        EXPECT(near(pa.velocity.x, pb.velocity.x, 1e-4));
        EXPECT(near(pa.velocity.y, pb.velocity.y, 1e-4));
        EXPECT(near(pa.lifetime, pb.lifetime, 1e-4));
    }
}

void testObjectPool() {
    struct PoolItem {
        int value = 0;
        int resets = 0;
    };
    int created = 0;
    Feather2D::ObjectPool<PoolItem> pool(
        [&]() {
            ++created;
            auto item = std::make_unique<PoolItem>();
            item->value = created;
            return item;
        },
        2, [](PoolItem &item) { ++item.resets; });
    EXPECT(pool.getTotalCount() == 2);
    EXPECT(pool.getAvailableCount() == 2);
    EXPECT(pool.getInUseCount() == 0);

    PoolItem *a = pool.acquire();
    PoolItem *b = pool.acquire();
    EXPECT(a != nullptr && b != nullptr && a != b);
    EXPECT(pool.getInUseCount() == 2 && pool.getAvailableCount() == 0);
    a->value = 42;

    PoolItem *c = pool.acquire();
    EXPECT(c != nullptr && pool.getTotalCount() == 3 && created == 3);
    EXPECT(pool.getInUseCount() == 3 && pool.getAvailableCount() == 0);

    EXPECT(pool.release(a));
    EXPECT(pool.getInUseCount() == 2 && pool.getAvailableCount() == 1);
    EXPECT(!pool.release(a)); // double release rejected
    EXPECT(a->resets == 1);
    EXPECT(!pool.release(nullptr));
    PoolItem foreign;
    EXPECT(!pool.release(&foreign));

    PoolItem *reused = pool.acquire();
    EXPECT(reused == a);
    EXPECT(pool.getInUseCount() == 3 && pool.getAvailableCount() == 0);
    EXPECT(pool.getTotalCount() == 3);

    pool.clear();
    EXPECT(pool.getTotalCount() == 0 && pool.getInUseCount() == 0 &&
           pool.getAvailableCount() == 0);
}

void testPrefab() {
    const auto dir = std::filesystem::temp_directory_path();
    const auto scenePath = (dir / "engine_prefab_scene.json").string();
    const auto savePath = (dir / "engine_prefab_save.json").string();
    const auto animPath = (dir / "engine_prefab_anim.json").string();
    const auto animScenePath = (dir / "engine_prefab_anim_scene.json").string();
    const auto compScenePath = (dir / "engine_prefab_components.json").string();
    const auto compSavePath = (dir / "engine_prefab_components_save.json").string();
    const char *json = R"({
      "objects": [
        {"type": "FactoryObject", "name": "hero", "x": 100, "y": 50,
         "width": 32, "height": 48, "scaleX": 2, "scaleY": 3,
         "rotation": 0.5, "active": false, "color": [10, 20, 30, 128]},
        {"type": "FactoryObject", "x": 200, "y": 60, "scale": 1.5}
      ]
    })";
    EXPECT(Feather2D::FileUtils::WriteAllText(scenePath, json));

    Feather2D::SceneBase scene;
    EXPECT(Feather2D::LoadSceneJSON(scene, scenePath) == 2);
    EXPECT(scene.getGameObjectNum() == 2);
    EXPECT(scene.getGameObjectNum("FactoryObject") == 2);
    auto hero = scene.findGameObject("hero");
    EXPECT(hero != nullptr);
    EXPECT(near(hero->getPosition().x, 100.0) && near(hero->getPosition().y, 50.0));
    EXPECT(near(hero->getSize().x, 32.0) && near(hero->getSize().y, 48.0));
    EXPECT(near(hero->getScale().x, 2.0) && near(hero->getScale().y, 3.0));
    EXPECT(near(hero->getRotation(), 0.5));
    EXPECT(!hero->isActive());
    EXPECT(hero->getColor().r == 10 && hero->getColor().g == 20 &&
           hero->getColor().b == 30 && hero->getColor().a == 128);

    auto autoNamed = scene.findGameObject("FactoryObject1");
    EXPECT(autoNamed != nullptr);
    EXPECT(near(autoNamed->getPosition().x, 200.0) && near(autoNamed->getPosition().y, 60.0));
    EXPECT(near(autoNamed->getScale().x, 1.5) && near(autoNamed->getScale().y, 1.5));
    EXPECT(autoNamed->isActive());

    // Single-object spawn and error handling.
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> missingType(
        cJSON_Parse(R"({"x": 1})"), cJSON_Delete);
    EXPECT(Feather2D::SpawnGameObjectFromJSON(scene, missingType.get()) == nullptr);
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> duplicate(
        cJSON_Parse(R"({"type": "FactoryObject", "name": "hero"})"), cJSON_Delete);
    EXPECT(Feather2D::SpawnGameObjectFromJSON(scene, duplicate.get()) == nullptr);
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> invalidRoot(
        cJSON_Parse("42"), cJSON_Delete);
    EXPECT(Feather2D::LoadObjectsFromJSON(scene, invalidRoot.get()) == -1);
    EXPECT(Feather2D::LoadSceneJSON(scene, scenePath + ".missing") == -1);

    Feather2D::SceneBase spawnScene;
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> single(
        cJSON_Parse(R"({"type": "FactoryObject", "x": 7, "y": 8})"), cJSON_Delete);
    std::string spawnedName;
    auto spawned = Feather2D::SpawnGameObjectFromJSON(spawnScene, single.get(), &spawnedName);
    EXPECT(spawned != nullptr && spawnedName == "FactoryObject1");
    EXPECT(near(spawned->getPosition().x, 7.0) && near(spawned->getPosition().y, 8.0));

    // Round-trip serialization preserves base GameObject properties.
    EXPECT(Feather2D::SaveSceneJSON(scene, savePath));
    Feather2D::SceneBase reloaded;
    EXPECT(Feather2D::LoadSceneJSON(reloaded, savePath) == 2);
    auto hero2 = reloaded.findGameObject("hero");
    EXPECT(hero2 != nullptr);
    EXPECT(near(hero2->getPosition().x, 100.0) && near(hero2->getPosition().y, 50.0));
    EXPECT(near(hero2->getSize().x, 32.0) && near(hero2->getSize().y, 48.0));
    EXPECT(near(hero2->getScale().x, 2.0) && near(hero2->getScale().y, 3.0));
    EXPECT(near(hero2->getRotation(), 0.5));
    EXPECT(!hero2->isActive());
    EXPECT(hero2->getColor().r == 10 && hero2->getColor().a == 128);

    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> serialized(
        Feather2D::SerializeGameObjectToJSON(*hero2), cJSON_Delete);
    const cJSON *type = cJSON_GetObjectItem(serialized.get(), "type");
    const cJSON *name = cJSON_GetObjectItem(serialized.get(), "name");
    EXPECT(cJSON_IsString(type) && std::string(type->valuestring) == "FactoryObject");
    EXPECT(cJSON_IsString(name) && std::string(name->valuestring) == "hero");

    // Prefab can attach an Animator from a clip file or inline clips.
    EXPECT(Feather2D::FileUtils::WriteAllText(
        animPath,
        R"({"animations":{"idle":{"loop":true,"frameDuration":0.1,"frames":[
           {"x":0,"y":0,"width":16,"height":16},
           {"x":16,"y":0,"width":16,"height":16}]}}})"));
    const std::string animGeneric = Feather2D::FileUtils::ToPath(animPath).generic_string();
    const std::string animSceneJson =
        std::string(R"({"objects":[
          {"type":"FactoryObject","name":"animated","animator":{
            "clipsFile":")") +
        animGeneric + R"(","play":"idle","speed":2}},
          {"type":"FactoryObject","name":"inline","animator":{
            "play":"blink","clips":{"blink":{"loop":true,"frameDuration":0.1,"frames":[
              {"x":0,"y":0,"width":8,"height":8},
              {"x":8,"y":0,"width":8,"height":8}]}}}}
        ]})";
    EXPECT(Feather2D::FileUtils::WriteAllText(animScenePath, animSceneJson));
    Feather2D::SceneBase animScene;
    EXPECT(Feather2D::LoadSceneJSON(animScene, animScenePath) == 2);
    auto animated = animScene.findGameObject("animated");
    auto *animator = animated ? animated->getComponent<Feather2D::Animator>() : nullptr;
    EXPECT(animator != nullptr);
    EXPECT(animator->isPlaying());
    EXPECT(animator->getCurrentClipName() == "idle");
    EXPECT(near(animator->getSpeed(), 2.0));
    animator->update(0.05f); // 0.05 * 2 = 0.1 -> second frame
    EXPECT(animator->getCurrentFrameIndex() == 1);
    EXPECT(near(animator->getCurrentFrameRect().x, 16.0));

    auto inlineObj = animScene.findGameObject("inline");
    auto *inlineAnimator = inlineObj ? inlineObj->getComponent<Feather2D::Animator>() : nullptr;
    EXPECT(inlineAnimator != nullptr);
    EXPECT(inlineAnimator->isPlaying());
    EXPECT(inlineAnimator->hasClip("blink"));
    EXPECT(inlineAnimator->getClip("blink")->getFrameCount() == 2);

    // Generic component factory + JSON component serialization.
    const char *compJson = R"({"objects":[
      {"type":"FactoryObject","name":"withComponents","x":10,"y":20,"components":[
        {"type":"Animator","properties":{
          "speed":2,
          "clips":{"walk":{"loop":true,"frameDuration":0.1,"frames":[
            {"x":0,"y":0,"width":8,"height":8},
            {"x":8,"y":0,"width":8,"height":8}]}},
          "play":"walk"}},
        {"type":"SpriteRenderer","properties":{
          "source":[1,2,3,4],"origin":[2,3],"tint":[10,20,30,40],
          "flipX":true,"flipY":false}}
      ]},
      {"type":"FactoryObject","name":"unknownComp","components":[
        {"type":"DoesNotExist","properties":{}}
      ]}
    ]})";
    EXPECT(Feather2D::FileUtils::WriteAllText(compScenePath, compJson));
    Feather2D::SceneBase compScene;
    EXPECT(Feather2D::LoadSceneJSON(compScene, compScenePath) == 2);
    auto withComponents = compScene.findGameObject("withComponents");
    EXPECT(withComponents != nullptr);
    EXPECT(withComponents->getComponentCount() == 2);
    auto *compAnimator = withComponents->getComponent<Feather2D::Animator>();
    auto *spriteRenderer = withComponents->getComponent<Feather2D::SpriteRenderer>();
    EXPECT(compAnimator != nullptr && spriteRenderer != nullptr);
    EXPECT(compAnimator->isPlaying() && compAnimator->getCurrentClipName() == "walk");
    EXPECT(near(compAnimator->getSpeed(), 2.0));
    EXPECT(compAnimator->getClip("walk") != nullptr);
    EXPECT(compAnimator->getClip("walk")->getFrameCount() == 2);
    EXPECT(near(spriteRenderer->getSourceRect().x, 1.0) &&
           near(spriteRenderer->getSourceRect().y, 2.0) &&
           near(spriteRenderer->getSourceRect().width, 3.0) &&
           near(spriteRenderer->getSourceRect().height, 4.0));
    EXPECT(near(spriteRenderer->getOrigin().x, 2.0) &&
           near(spriteRenderer->getOrigin().y, 3.0));
    EXPECT(spriteRenderer->getTint().r == 10 && spriteRenderer->getTint().g == 20 &&
           spriteRenderer->getTint().b == 30 && spriteRenderer->getTint().a == 40);
    EXPECT(spriteRenderer->isFlipX() && !spriteRenderer->isFlipY());
    EXPECT(spriteRenderer->getTexture() == nullptr);
    auto unknownComp = compScene.findGameObject("unknownComp");
    EXPECT(unknownComp != nullptr && unknownComp->getComponentCount() == 0);

    // Serializable scene round trip including component properties.
    EXPECT(Feather2D::SaveSceneJSON(compScene, compSavePath));
    Feather2D::SceneBase compReloaded;
    EXPECT(Feather2D::LoadSceneJSON(compReloaded, compSavePath) == 2);
    auto reloadedObj = compReloaded.findGameObject("withComponents");
    EXPECT(reloadedObj != nullptr && reloadedObj->getComponentCount() == 2);
    auto *reloadedAnimator = reloadedObj->getComponent<Feather2D::Animator>();
    auto *reloadedSprite = reloadedObj->getComponent<Feather2D::SpriteRenderer>();
    EXPECT(reloadedAnimator != nullptr && reloadedSprite != nullptr);
    EXPECT(reloadedAnimator->isPlaying() &&
           reloadedAnimator->getCurrentClipName() == "walk");
    EXPECT(near(reloadedAnimator->getSpeed(), 2.0));
    auto *walkClip = reloadedAnimator->getClip("walk");
    EXPECT(walkClip != nullptr && walkClip->getFrameCount() == 2);
    EXPECT(near(walkClip->getDuration(), 0.2));
    EXPECT(near(walkClip->getFrames()[1].source.x, 8.0));
    EXPECT(near(reloadedSprite->getSourceRect().x, 1.0) &&
           near(reloadedSprite->getSourceRect().width, 3.0));
    EXPECT(near(reloadedSprite->getOrigin().x, 2.0) &&
           near(reloadedSprite->getOrigin().y, 3.0));
    EXPECT(reloadedSprite->getTint().r == 10 && reloadedSprite->getTint().a == 40);
    EXPECT(reloadedSprite->isFlipX() && !reloadedSprite->isFlipY());

    // Paused animation state survives serialization as well.
    compAnimator->pause();
    EXPECT(Feather2D::SaveSceneJSON(compScene, compSavePath));
    Feather2D::SceneBase pausedReload;
    EXPECT(Feather2D::LoadSceneJSON(pausedReload, compSavePath) == 2);
    auto pausedObj = pausedReload.findGameObject("withComponents");
    auto *pausedAnimator =
        pausedObj ? pausedObj->getComponent<Feather2D::Animator>() : nullptr;
    EXPECT(pausedAnimator != nullptr);
    EXPECT(!pausedAnimator->isPlaying());
    EXPECT(pausedAnimator->getCurrentClipName() == "walk");

    std::error_code ec;
    std::filesystem::remove(scenePath, ec);
    std::filesystem::remove(savePath, ec);
    std::filesystem::remove(animPath, ec);
    std::filesystem::remove(animScenePath, ec);
    std::filesystem::remove(compScenePath, ec);
    std::filesystem::remove(compSavePath, ec);
}

void testFileWatcher() {
    const auto dir = std::filesystem::temp_directory_path();
    const auto path = (dir / "engine_watcher_test.txt").string();
    const auto missingPath = (dir / "engine_watcher_missing.txt").string();
    std::error_code ec;
    std::filesystem::remove(Feather2D::FileUtils::ToPath(path), ec);
    std::filesystem::remove(Feather2D::FileUtils::ToPath(missingPath), ec);

    EXPECT(Feather2D::FileUtils::WriteAllText(path, "v1"));
    std::vector<std::string> callbacks;
    Feather2D::FileWatcher watcher([&](const std::string &changed) {
        callbacks.push_back(changed);
    });
    const std::string normalized = Feather2D::FileWatcher::NormalizePath(path);
    watcher.watch(path);
    watcher.watch(path); // duplicate watch ignored
    EXPECT(watcher.isWatching(path));
    EXPECT(watcher.getWatchCount() == 1);
    EXPECT(watcher.poll().empty());
    EXPECT(callbacks.empty());

    // Touch modification time into the future so change detection is deterministic.
    std::filesystem::last_write_time(
        Feather2D::FileUtils::ToPath(path),
        std::filesystem::file_time_type::clock::now() + std::chrono::seconds(5), ec);
    EXPECT(!ec);
    auto changed = watcher.poll();
    EXPECT(changed.size() == 1 && changed[0] == normalized);
    EXPECT(callbacks.size() == 1 && callbacks[0] == normalized);
    EXPECT(watcher.poll().empty());

    // Deletion is reported once; recreation is reported once.
    std::filesystem::remove(Feather2D::FileUtils::ToPath(path), ec);
    changed = watcher.poll();
    EXPECT(changed.size() == 1 && changed[0] == normalized);
    EXPECT(callbacks.size() == 2);
    EXPECT(Feather2D::FileUtils::WriteAllText(path, "v2"));
    changed = watcher.poll();
    EXPECT(changed.size() == 1 && callbacks.size() == 3);

    // Watching a file that does not exist yet reports when it appears.
    Feather2D::FileWatcher missingWatcher;
    missingWatcher.watch(missingPath);
    EXPECT(missingWatcher.poll().empty());
    EXPECT(Feather2D::FileUtils::WriteAllText(missingPath, "x"));
    changed = missingWatcher.poll();
    EXPECT(changed.size() == 1);

    watcher.unwatch(path);
    EXPECT(!watcher.isWatching(path));
    EXPECT(watcher.getWatchCount() == 0);
    watcher.watch(path);
    watcher.clear();
    EXPECT(watcher.getWatchCount() == 0);
    EXPECT(watcher.poll().empty());

    std::filesystem::remove(Feather2D::FileUtils::ToPath(path), ec);
    std::filesystem::remove(Feather2D::FileUtils::ToPath(missingPath), ec);
}

void testStateMachine() {
    Feather2D::StateMachine<std::string> machine;
    std::vector<std::string> log;
    bool switchDuringUpdate = false;

    machine.addState("idle", [&]() { log.push_back("enter:idle"); },
                     [&](float dt) {
                         log.push_back("update:idle:" + std::to_string(int(dt * 100.0f)));
                     },
                     [&]() { log.push_back("exit:idle"); });
    machine.addState("run", [&]() { log.push_back("enter:run"); },
                     [&](float) {
                         log.push_back("update:run");
                         if (switchDuringUpdate) {
                             switchDuringUpdate = false;
                             machine.changeState("jump");
                         }
                     },
                     [&]() { log.push_back("exit:run"); });
    machine.addState("jump", [&]() { log.push_back("enter:jump"); },
                     [&](float) { log.push_back("update:jump"); },
                     [&]() { log.push_back("exit:jump"); });

    EXPECT(!machine.isRunning());
    EXPECT(!machine.getCurrentState().has_value());
    EXPECT(!machine.start("missing"));
    EXPECT(machine.start("idle"));
    EXPECT(machine.isRunning());
    EXPECT(machine.isInState("idle"));
    EXPECT(machine.getCurrentState() == std::optional<std::string>("idle"));
    EXPECT(machine.hasState("run") && !machine.hasState("missing"));

    machine.update(0.5f);
    EXPECT(log.size() == 2 && log[0] == "enter:idle" && log[1] == "update:idle:50");

    EXPECT(machine.changeState("run"));
    EXPECT(machine.isInState("run"));
    EXPECT(!machine.changeState("run")); // same state is a no-op
    EXPECT(!machine.changeState("missing"));
    EXPECT(machine.isInState("run"));

    // Changing state from inside onUpdate is safe.
    log.clear();
    switchDuringUpdate = true;
    machine.update(0.1f);
    EXPECT(log.size() == 3 && log[0] == "update:run" && log[1] == "exit:run" &&
           log[2] == "enter:jump");
    EXPECT(machine.isInState("jump"));
    log.clear();
    machine.update(0.2f);
    EXPECT(log.size() == 1 && log[0] == "update:jump");

    // Starting another state while running exits the previous one.
    log.clear();
    EXPECT(machine.start("idle"));
    EXPECT(log.size() == 2 && log[0] == "exit:jump" && log[1] == "enter:idle");
    log.clear();
    EXPECT(machine.start("idle"));
    EXPECT(log.empty());

    machine.stop();
    EXPECT(!machine.isRunning());
    EXPECT(!machine.getCurrentState().has_value());
    EXPECT(log.size() == 1 && log[0] == "exit:idle");
    log.clear();
    machine.update(1.0f);
    EXPECT(log.empty());

    // Removing the active state stops the machine.
    EXPECT(machine.start("run"));
    log.clear();
    EXPECT(machine.removeState("run"));
    EXPECT(log.size() == 1 && log[0] == "exit:run");
    EXPECT(!machine.hasState("run"));
    EXPECT(!machine.start("run"));
}

void testSpriteRenderer() {
    ComponentHost host;
    host.setPosition(10.0f, 20.0f);
    host.setSize(32.0f, 48.0f);
    host.setScale(2.0f, 2.0f);
    host.setRotation(0.25f);

    auto *sprite = host.addComponent<Feather2D::SpriteRenderer>();
    EXPECT(sprite != nullptr);
    auto texture = std::make_shared<Texture2D>(Texture2D{1, 64, 32, 1, 7});
    sprite->setTexture(texture);
    EXPECT(sprite->getTexture() == texture);

    auto source = sprite->getCurrentSourceRect();
    EXPECT(near(source.x, 0.0) && near(source.y, 0.0) && near(source.width, 64.0) &&
           near(source.height, 32.0));
    auto dest = sprite->getDestinationRect();
    EXPECT(near(dest.x, 10.0) && near(dest.y, 20.0) && near(dest.width, 64.0) &&
           near(dest.height, 96.0));

    sprite->setFlipX(true);
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.width, -64.0) && near(source.height, 32.0));
    sprite->setFlipY(true);
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.width, -64.0) && near(source.height, -32.0));
    sprite->setFlipX(false);
    sprite->setFlipY(false);

    sprite->setSourceRect({4, 8, 16, 16});
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.x, 4.0) && near(source.y, 8.0) && near(source.width, 16.0) &&
           near(source.height, 16.0));
    sprite->clearSourceRect();

    // Animator drives the source frame when no manual source rect is set.
    auto *animator = host.addComponent<Feather2D::Animator>();
    Feather2D::AnimationClip clip("walk", true, 0.1f);
    clip.addFrame({0, 0, 16, 16}, 0.1f);
    clip.addFrame({16, 0, 16, 16}, 0.1f);
    animator->addClip(clip);
    EXPECT(animator->play("walk"));
    host.update(0.15f);
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.x, 16.0) && near(source.width, 16.0) && near(source.height, 16.0));

    // Manual source rect takes precedence over the animator.
    sprite->setSourceRect({0, 0, 8, 8});
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.x, 0.0) && near(source.width, 8.0));
    sprite->clearSourceRect();
    source = sprite->getCurrentSourceRect();
    EXPECT(near(source.x, 16.0) && near(source.width, 16.0));

    sprite->setOrigin({8, 8});
    EXPECT(near(sprite->getOrigin().x, 8.0) && near(sprite->getOrigin().y, 8.0));
    Color tint{10, 20, 30, 40};
    sprite->setTint(tint);
    EXPECT(sprite->getTint().r == 10 && sprite->getTint().a == 40);
    EXPECT(!sprite->isFlipX() && !sprite->isFlipY());
}

void testCameraUtils() {
    Camera2D simple{{0, 0}, {100, 50}, 0.0f, 2.0f};
    const Vector2 center = Feather2D::CameraWorldToScreen({100, 50}, simple, 800, 600);
    EXPECT(near(center.x, 400.0) && near(center.y, 300.0));
    const Vector2 topLeft = Feather2D::CameraScreenToWorld({0, 0}, simple, 800, 600);
    EXPECT(near(topLeft.x, -100.0) && near(topLeft.y, -100.0));
    const Rectangle view = Feather2D::CameraViewRect(simple, 800, 600);
    EXPECT(near(view.x, -100.0) && near(view.y, -100.0));
    EXPECT(near(view.width, 400.0) && near(view.height, 300.0));

    // Offset shifts the world point at screen center.
    Camera2D offsetCamera{{10, -20}, {100, 50}, 0.0f, 2.0f};
    const Vector2 centerWorld =
        Feather2D::CameraScreenToWorld({400, 300}, offsetCamera, 800, 600);
    EXPECT(near(centerWorld.x, 95.0) && near(centerWorld.y, 60.0));

    // Rotation + zoom round trip.
    Camera2D rotated{{10, -20}, {100, 50}, 30.0f, 2.0f};
    const Vector2 point{150, 80};
    const Vector2 screen = Feather2D::CameraWorldToScreen(point, rotated, 800, 600);
    const Vector2 back = Feather2D::CameraScreenToWorld(screen, rotated, 800, 600);
    EXPECT(near(back.x, point.x, 1e-3) && near(back.y, point.y, 1e-3));
    const Rectangle rotatedView = Feather2D::CameraViewRect(rotated, 800, 600);
    EXPECT(rotatedView.width > 0.0f && rotatedView.height > 0.0f);
}

void testCamera2DFollow() {
    Camera2D camera{{0, 0}, {0, 0}, 0.0f, 1.0f};
    Feather2D::Camera2DFollow follow(camera);
    follow.setViewportSize(800, 600);
    EXPECT(follow.getViewportWidth() == 800 && follow.getViewportHeight() == 600);
    EXPECT(near(follow.getCamera().zoom, 1.0));

    follow.setBounds({0, 0, 2000, 600});
    EXPECT(follow.hasBounds());
    follow.snapTo({100, 100});
    // Width clamp left to half view (400); height equals view so centered at 300.
    EXPECT(near(follow.getCamera().target.x, 400.0));
    EXPECT(near(follow.getCamera().target.y, 300.0));

    follow.setBounds({0, 0, 2000, 1600});
    follow.snapTo({5000, 5000});
    EXPECT(near(follow.getCamera().target.x, 1600.0));
    EXPECT(near(follow.getCamera().target.y, 1300.0));
    follow.setFollowSharpness(0.0f);
    follow.follow({1500, 500}, 0.016f);
    EXPECT(near(follow.getCamera().target.x, 1500.0));
    EXPECT(near(follow.getCamera().target.y, 500.0));

    // Deadzone: target can move inside the zone without moving the camera.
    follow.clearBounds();
    EXPECT(!follow.hasBounds());
    follow.setDeadzoneSize({100, 100});
    EXPECT(near(follow.getDeadzoneSize().x, 100.0) &&
           near(follow.getDeadzoneSize().y, 100.0));
    follow.snapTo({0, 0});
    follow.follow({30, 30}, 0.1f);
    EXPECT(near(follow.getCamera().target.x, 0.0) &&
           near(follow.getCamera().target.y, 0.0));
    follow.follow({80, 0}, 0.1f);
    EXPECT(near(follow.getCamera().target.x, 30.0) &&
           near(follow.getCamera().target.y, 0.0));
    follow.follow({80, 100}, 0.1f);
    EXPECT(near(follow.getCamera().target.x, 30.0) &&
           near(follow.getCamera().target.y, 50.0));

    // Smoothing follows exponential interpolation.
    follow.setDeadzoneSize({0, 0});
    follow.setFollowSharpness(10.0f);
    EXPECT(near(follow.getFollowSharpness(), 10.0));
    follow.snapTo({0, 0});
    const float alpha = 1.0f - std::exp(-10.0f * 0.1f);
    follow.follow({100, 0}, 0.1f);
    EXPECT(near(follow.getCamera().target.x, 100.0 * alpha, 1e-3));
    follow.follow({100, 0}, 0.1f);
    const float second = 100.0f * alpha + (100.0f - 100.0f * alpha) * alpha;
    EXPECT(near(follow.getCamera().target.x, second, 1e-3));
    follow.setFollowSharpness(-5.0f);
    EXPECT(near(follow.getFollowSharpness(), 0.0));
    follow.follow({100, 0}, 0.1f);
    EXPECT(near(follow.getCamera().target.x, 100.0));

    // Zoom affects the clamped view extents.
    follow.getCameraMutable().zoom = 2.0f;
    follow.setBounds({0, 0, 1000, 600});
    follow.snapTo({0, 0});
    EXPECT(near(follow.getCamera().target.x, 200.0));
    EXPECT(near(follow.getCamera().target.y, 150.0));
    const Rectangle view = follow.getViewRect();
    EXPECT(near(view.x, 0.0) && near(view.y, 0.0));
    EXPECT(near(view.width, 400.0) && near(view.height, 300.0));
}

void testSceneEditor() {
    Feather2D::SceneBase scene;
    auto a = scene.createGameObjectByType("FactoryObject", "a");
    auto b = scene.createGameObjectByType("FactoryObject", "b");
    EXPECT(a != nullptr && b != nullptr);
    a->setPosition({10, 20});
    a->setSize({32, 32});
    b->setPosition({100, 100});
    b->setSize({32, 32});

    Feather2D::SceneEditor editor(&scene);
    editor.setViewportSize(800, 600);
    editor.setCamera({{0, 0}, {0, 0}, 0.0f, 1.0f});
    editor.setGridSize(10.0f);
    editor.setSnapEnabled(true);
    EXPECT(editor.getScene() == &scene);
    EXPECT(editor.getViewportWidth() == 800 && editor.getViewportHeight() == 600);
    EXPECT(near(editor.getGridSize(), 10.0));
    EXPECT(editor.isSnapEnabled());

    Feather2D::EditorInput press;
    press.mouseScreen = {420, 330}; // world (20, 30), inside a
    press.leftDown = true;
    press.leftPressed = true;
    editor.update(press);
    EXPECT(editor.getSelectedName() == "a");
    EXPECT(editor.getSelectedObject() == a.get());
    EXPECT(editor.isDragging());
    EXPECT(near(editor.getMouseWorld().x, 20.0) && near(editor.getMouseWorld().y, 30.0));
    EXPECT(near(a->getPosition().x, 10.0) && near(a->getPosition().y, 20.0));

    Feather2D::EditorInput drag;
    drag.mouseScreen = {447, 358}; // world (47, 58)
    drag.leftDown = true;
    editor.update(drag);
    EXPECT(editor.isDragging());
    // Drag offset (10, 10) -> target (37, 48) snapped to grid 10 -> (40, 50).
    EXPECT(near(a->getPosition().x, 40.0) && near(a->getPosition().y, 50.0));
    EXPECT(near(editor.getMouseWorld().x, 47.0) && near(editor.getMouseWorld().y, 58.0));

    Feather2D::EditorInput release;
    release.mouseScreen = drag.mouseScreen;
    release.leftReleased = true;
    editor.update(release);
    EXPECT(!editor.isDragging());
    EXPECT(editor.getSelectedName() == "a");

    Feather2D::EditorInput hoverMove;
    hoverMove.mouseScreen = {500, 400};
    hoverMove.leftDown = true;
    editor.update(hoverMove);
    EXPECT(near(a->getPosition().x, 40.0) && near(a->getPosition().y, 50.0));

    // Clicking empty space clears the selection.
    Feather2D::EditorInput emptyPress;
    emptyPress.mouseScreen = {400, 300}; // world (0, 0)
    emptyPress.leftDown = true;
    emptyPress.leftPressed = true;
    editor.update(emptyPress);
    EXPECT(editor.getSelectedName().empty());
    EXPECT(editor.getSelectedObject() == nullptr);
    EXPECT(!editor.isDragging());

    // Drag b with snapping disabled.
    Feather2D::EditorInput pressB;
    pressB.mouseScreen = {510, 410}; // world (110, 110)
    pressB.leftDown = true;
    pressB.leftPressed = true;
    editor.update(pressB);
    EXPECT(editor.getSelectedName() == "b");
    editor.setSnapEnabled(false);
    EXPECT(!editor.isSnapEnabled());
    Feather2D::EditorInput dragB;
    dragB.mouseScreen = {523, 417}; // world (123, 117)
    dragB.leftDown = true;
    editor.update(dragB);
    EXPECT(near(b->getPosition().x, 113.0) && near(b->getPosition().y, 107.0));
    Feather2D::EditorInput releaseB;
    releaseB.mouseScreen = dragB.mouseScreen;
    releaseB.leftReleased = true;
    editor.update(releaseB);
    EXPECT(!editor.isDragging());

    // Programmatic move/set respects snapping.
    editor.selectGameObject("a");
    EXPECT(editor.getSelectedName() == "a");
    editor.setSnapEnabled(true);
    EXPECT(editor.moveSelected(12.4f, -7.6f)); // (52.4, 42.4) -> (50, 40)
    EXPECT(near(a->getPosition().x, 50.0) && near(a->getPosition().y, 40.0));
    EXPECT(editor.setSelectedPosition({96, 104})); // -> (100, 100)
    EXPECT(near(a->getPosition().x, 100.0) && near(a->getPosition().y, 100.0));
    editor.setSnapEnabled(false);
    EXPECT(editor.setSelectedPosition({96, 104}));
    EXPECT(near(a->getPosition().x, 96.0) && near(a->getPosition().y, 104.0));

    Feather2D::EditorInput deselect;
    deselect.deselectPressed = true;
    editor.update(deselect);
    EXPECT(editor.getSelectedName().empty());
    EXPECT(!editor.moveSelected(1, 1));
    EXPECT(!editor.setSelectedPosition({0, 0}));
    EXPECT(!editor.deleteSelected());

    // Delete selected via input.
    editor.selectGameObject("b");
    EXPECT(editor.getSelectedName() == "b");
    Feather2D::EditorInput del;
    del.deletePressed = true;
    editor.update(del);
    EXPECT(editor.getSelectedObject() == nullptr);
    EXPECT(editor.getSelectedName().empty());
    EXPECT(scene.getGameObjectNum() == 1);
    EXPECT(scene.findGameObject("b") == nullptr);

    editor.selectGameObject("missing");
    EXPECT(editor.getSelectedName().empty());

    // Switching scene clears selection.
    editor.selectGameObject("a");
    Feather2D::SceneBase other;
    editor.setScene(&other);
    EXPECT(editor.getScene() == &other);
    EXPECT(editor.getSelectedName().empty());
    editor.render(); // no selection: no-op
}

void testTween() {
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::Linear, 0.5f), 0.5));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInQuad, 0.5f), 0.25));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutQuad, 0.5f), 0.75));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInOutQuad, 0.25f), 0.125));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInCubic, 0.5f), 0.125));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutCubic, 0.5f), 0.875));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInOutCubic, 0.5f), 0.5));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInSine, 0.5f), 1.0 - std::cos(3.14159265f * 0.25f)));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutSine, 0.5f), std::sin(3.14159265f * 0.25f)));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseInOutSine, 0.5f), 0.5));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutBack, 0.0f), 0.0));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutBack, 1.0f), 1.0, 1e-4));
    EXPECT(Feather2D::ApplyEasing(Feather2D::Easing::EaseOutBack, 0.7f) > 1.0f);
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::Linear, -1.0f), 0.0));
    EXPECT(near(Feather2D::ApplyEasing(Feather2D::Easing::Linear, 2.0f), 1.0));

    EXPECT(near(Feather2D::LerpValue(0.0f, 10.0f, 0.25f), 2.5));
    const Vector2 v = Feather2D::LerpValue(Vector2{0, 0}, Vector2{10, 20}, 0.5f);
    EXPECT(near(v.x, 5.0) && near(v.y, 10.0));
    const Color color =
        Feather2D::LerpValue(Color{255, 0, 0, 255}, Color{0, 0, 255, 0}, 0.5f);
    EXPECT(color.r == 128 && color.g == 0 && color.b == 128 && color.a == 128);

    float last = -1.0f;
    int updates = 0;
    int completed = 0;
    Feather2D::Tween<float> tween(0.0f, 10.0f, 1.0f,
                               [&](const float &value) {
                                   last = value;
                                   ++updates;
                               });
    tween.setOnComplete([&]() { ++completed; });
    tween.update(0.5f);
    EXPECT(near(last, 5.0) && near(tween.getProgress(), 0.5));
    EXPECT(!tween.isFinished() && completed == 0);
    tween.update(0.5f);
    EXPECT(near(last, 10.0) && tween.isFinished() && completed == 1);
    tween.update(0.5f);
    EXPECT(updates == 2 && completed == 1);

    Feather2D::Tween<float> pausedTween(0.0f, 10.0f, 1.0f);
    pausedTween.update(0.5f);
    EXPECT(near(pausedTween.getValue(), 5.0));
    pausedTween.pause();
    pausedTween.update(1.0f);
    EXPECT(near(pausedTween.getValue(), 5.0) && pausedTween.isPaused());
    pausedTween.resume();
    pausedTween.update(0.5f);
    EXPECT(pausedTween.isFinished() && near(pausedTween.getValue(), 10.0));
    pausedTween.restart();
    EXPECT(!pausedTween.isFinished() && near(pausedTween.getValue(), 0.0));
    pausedTween.update(0.25f);
    EXPECT(near(pausedTween.getValue(), 2.5));

    float delayedValue = 0.0f;
    int delayedUpdates = 0;
    Feather2D::Tween<float> delayed(0.0f, 100.0f, 1.0f,
                                 [&](const float &value) {
                                     delayedValue = value;
                                     ++delayedUpdates;
                                 });
    delayed.setDelay(0.5f);
    delayed.update(0.4f);
    EXPECT(delayedUpdates == 0);
    delayed.update(0.3f); // delay(0.1) + 0.2 progress
    EXPECT(near(delayedValue, 20.0, 1e-3) && delayedUpdates == 1);

    float loopValue = 0.0f;
    int loopUpdates = 0;
    Feather2D::Tween<float> loopTween(
        0.0f, 100.0f, 1.0f,
        [&](const float &value) {
            loopValue = value;
            ++loopUpdates;
        },
        Feather2D::Easing::Linear, true, true);
    loopTween.update(0.75f);
    EXPECT(near(loopValue, 75.0) && !loopTween.isFinished());
    loopTween.update(0.5f); // elapsed 1.25, yoyo cycle -> 75
    EXPECT(near(loopValue, 75.0));
    loopTween.update(0.25f); // elapsed 1.5 -> 50
    EXPECT(near(loopValue, 50.0));
    loopTween.stop();
    EXPECT(loopTween.isFinished());
    const int beforeStop = loopUpdates;
    loopTween.update(0.1f);
    EXPECT(loopUpdates == beforeStop);

    float easedValue = 0.0f;
    Feather2D::Tween<float> easedTween(0.0f, 100.0f, 1.0f,
                                    [&](const float &value) { easedValue = value; },
                                    Feather2D::Easing::EaseOutQuad);
    easedTween.update(0.5f);
    EXPECT(near(easedValue, 75.0));

    Vector2 vectorValue{0, 0};
    Feather2D::Tween<Vector2> vectorTween(
        Vector2{0, 0}, Vector2{100, 50}, 1.0f,
        [&](const Vector2 &value) { vectorValue = value; });
    vectorTween.update(0.5f);
    EXPECT(near(vectorValue.x, 50.0) && near(vectorValue.y, 25.0));

    Feather2D::TweenManager manager;
    float managedFloat = -1.0f;
    float managedVectorX = -1.0f;
    const int id1 = manager.to<float>(0.0f, 10.0f, 1.0f,
                                      [&](const float &value) { managedFloat = value; });
    const int id2 = manager.to<Vector2>(
        Vector2{0, 0}, Vector2{10, 10}, 2.0f,
        [&](const Vector2 &value) { managedVectorX = value.x; });
    EXPECT(id1 > 0 && id2 > 0 && id1 != id2);
    EXPECT(manager.getActiveCount() == 2 && manager.hasTween(id1) &&
           manager.hasTween(id2));
    manager.update(0.5f);
    EXPECT(near(managedFloat, 5.0) && near(managedVectorX, 2.5));
    manager.update(0.5f);
    EXPECT(near(managedFloat, 10.0) && near(managedVectorX, 5.0));
    EXPECT(!manager.hasTween(id1) && manager.hasTween(id2));
    EXPECT(manager.getActiveCount() == 1);
    EXPECT(manager.cancel(id2));
    EXPECT(!manager.hasTween(id2) && manager.getActiveCount() == 0);
    EXPECT(!manager.cancel(id2));

    int completeCount = 0;
    auto completeTween = std::make_shared<Feather2D::Tween<float>>(0.0f, 1.0f, 0.1f);
    completeTween->setOnComplete([&]() { ++completeCount; });
    const int id3 = manager.add(completeTween);
    manager.update(0.2f);
    EXPECT(completeCount == 1 && !manager.hasTween(id3));

    int addedDuringCallback = 0;
    auto addingTween = std::make_shared<Feather2D::Tween<float>>(0.0f, 1.0f, 0.1f);
    addingTween->setOnComplete([&]() {
        addedDuringCallback =
            manager.to<float>(0.0f, 1.0f, 1.0f, [](const float &) {});
    });
    manager.add(addingTween);
    manager.update(0.2f);
    EXPECT(addedDuringCallback > 0 && manager.hasTween(addedDuringCallback));
    manager.update(0.5f);
    EXPECT(manager.hasTween(addedDuringCallback));
    manager.clear();
    EXPECT(manager.getActiveCount() == 0);
}

void testUIExtensions() {
    Feather2D::UIImage image;
    image.bounds = {0, 0, 100, 50};
    image.texture = std::make_shared<Texture2D>(Texture2D{1, 64, 32, 1, 7});
    auto source = image.getCurrentSourceRect();
    EXPECT(near(source.width, 64.0) && near(source.height, 32.0));
    image.flipX = true;
    source = image.getCurrentSourceRect();
    EXPECT(near(source.width, -64.0));
    image.flipY = true;
    source = image.getCurrentSourceRect();
    EXPECT(near(source.height, -32.0));
    image.flipX = false;
    image.flipY = false;
    image.sourceRect = {4, 5, 10, 12};
    source = image.getCurrentSourceRect();
    EXPECT(near(source.x, 4.0) && near(source.y, 5.0) && near(source.width, 10.0) &&
           near(source.height, 12.0));

    // Generic drag support on UI elements via canvas.
    Feather2D::UICanvas canvas;
    auto draggable = canvas.addElement<Feather2D::UIImage>();
    draggable->bounds = {10, 10, 50, 50};
    draggable->draggable = true;
    std::vector<std::string> dragLog;
    Vector2 lastDelta{0, 0};
    draggable->onDragStart = [&](Vector2) { dragLog.push_back("start"); };
    draggable->onDrag = [&](Vector2, Vector2 delta) {
        dragLog.push_back("drag");
        lastDelta = delta;
    };
    draggable->onDragEnd = [&](Vector2) { dragLog.push_back("end"); };

    Feather2D::UIInput press;
    press.mousePosition = {20, 20};
    press.mouseDown = true;
    press.mousePressed = true;
    canvas.update(press);
    EXPECT(draggable->isDragging());
    EXPECT(near(draggable->bounds.x, 10.0) && near(draggable->bounds.y, 10.0));
    EXPECT(near(draggable->getDragOffset().x, 10.0) &&
           near(draggable->getDragOffset().y, 10.0));
    EXPECT(dragLog.size() == 1 && dragLog[0] == "start");

    Feather2D::UIInput move;
    move.mousePosition = {35, 50};
    move.mouseDown = true;
    canvas.update(move);
    EXPECT(draggable->isDragging());
    EXPECT(near(draggable->bounds.x, 25.0) && near(draggable->bounds.y, 40.0));
    EXPECT(near(lastDelta.x, 15.0) && near(lastDelta.y, 30.0));

    Feather2D::UIInput release;
    release.mousePosition = {35, 50};
    release.mouseReleased = true;
    canvas.update(release);
    EXPECT(!draggable->isDragging());
    EXPECT(dragLog.back() == "end");

    // Scroll view: clamping, wheel and drag scrolling.
    Feather2D::UIScrollView scroll;
    scroll.bounds = {0, 0, 200, 100};
    scroll.setContentSize({200, 300});
    scroll.scrollSpeed = 50.0f;
    EXPECT(near(scroll.getMaxScroll().x, 0.0) && near(scroll.getMaxScroll().y, 200.0));
    scroll.setScrollOffset({0, 999});
    EXPECT(near(scroll.scrollOffset.x, 0.0) && near(scroll.scrollOffset.y, 200.0));
    auto contentRect = scroll.getContentRect();
    EXPECT(near(contentRect.x, 0.0) && near(contentRect.y, -200.0) &&
           near(contentRect.width, 200.0) && near(contentRect.height, 300.0));
    scroll.scrollBy({10, -50});
    EXPECT(near(scroll.scrollOffset.x, 0.0) && near(scroll.scrollOffset.y, 150.0));
    scroll.setScrollOffset({0, 0});

    Feather2D::UIInput wheel;
    wheel.mousePosition = {50, 50};
    wheel.mouseWheel = -2.0f; // negative wheel scrolls content down
    scroll.update(wheel);
    EXPECT(near(scroll.scrollOffset.y, 100.0));
    Feather2D::UIInput blockedWheel = wheel;
    blockedWheel.pointerBlocked = true;
    scroll.update(blockedWheel);
    EXPECT(near(scroll.scrollOffset.y, 100.0));
    scroll.setScrollOffset({0, 0});

    Feather2D::UIInput scrollPress;
    scrollPress.mousePosition = {50, 50};
    scrollPress.mouseDown = true;
    scrollPress.mousePressed = true;
    scroll.update(scrollPress);
    EXPECT(scroll.isScrolling());
    EXPECT(near(scroll.scrollOffset.y, 0.0));
    Feather2D::UIInput scrollDrag;
    scrollDrag.mousePosition = {50, 30};
    scrollDrag.mouseDown = true;
    scroll.update(scrollDrag);
    EXPECT(near(scroll.scrollOffset.y, 20.0));
    Feather2D::UIInput scrollRelease;
    scrollRelease.mousePosition = {50, 30};
    scrollRelease.mouseReleased = true;
    scroll.update(scrollRelease);
    EXPECT(!scroll.isScrolling());
    scroll.dragToScroll = false;
    scroll.setScrollOffset({0, 0});
    scroll.update(scrollPress);
    EXPECT(!scroll.isScrolling());

    // Layouts.
    const auto row = Feather2D::UILayout::Row({0, 0, 300, 100}, 3, 15.0f);
    EXPECT(row.size() == 3);
    EXPECT(near(row[0].x, 0.0) && near(row[0].width, 90.0) &&
           near(row[0].height, 100.0));
    EXPECT(near(row[1].x, 105.0) && near(row[2].x, 210.0));
    EXPECT(Feather2D::UILayout::Row({0, 0, 100, 100}, 0).empty());

    const auto column = Feather2D::UILayout::Column({10, 20, 100, 300}, 3, 15.0f);
    EXPECT(column.size() == 3);
    EXPECT(near(column[0].x, 10.0) && near(column[0].y, 20.0) &&
           near(column[0].height, 90.0) && near(column[0].width, 100.0));
    EXPECT(near(column[1].y, 125.0) && near(column[2].y, 230.0));
    EXPECT(Feather2D::UILayout::Column({0, 0, 100, 100}, -1).empty());

    const auto grid = Feather2D::UILayout::Grid({0, 0, 300, 220}, 3, 5, {10.0f, 20.0f});
    EXPECT(grid.size() == 5);
    EXPECT(near(grid[0].x, 0.0) && near(grid[0].y, 0.0));
    EXPECT(near(grid[0].width, 280.0 / 3.0, 1e-3) && near(grid[0].height, 100.0));
    EXPECT(near(grid[3].x, 0.0) && near(grid[3].y, 120.0));
    EXPECT(near(grid[4].x, 10.0 + 280.0 / 3.0, 1e-3) && near(grid[4].y, 120.0));
    EXPECT(Feather2D::UILayout::Grid({0, 0, 100, 100}, 0, 4).empty());

    const auto hand = Feather2D::UILayout::CenteredRow(200.0f, 100.0f, 40.0f, 60.0f, 4, 10.0f);
    EXPECT(hand.size() == 4);
    EXPECT(near(hand[0].x, 105.0) && near(hand[0].y, 100.0));
    EXPECT(near(hand[1].x, 155.0) && near(hand[3].x, 255.0));
    EXPECT(near(hand[0].width, 40.0) && near(hand[0].height, 60.0));

    const Rectangle centered = Feather2D::UILayout::CenterIn({0, 0, 400, 200}, 100, 50);
    EXPECT(near(centered.x, 150.0) && near(centered.y, 75.0));

    // Virtual resolution fit.
    const auto fit = Feather2D::ComputeUIFit({400, 200}, {1200, 600});
    EXPECT(near(fit.scale, 3.0) && near(fit.offset.x, 0.0) && near(fit.offset.y, 0.0));
    const Vector2 screen = Feather2D::UIToScreen({100, 50}, fit);
    EXPECT(near(screen.x, 300.0) && near(screen.y, 150.0));
    const Vector2 ui = Feather2D::ScreenToUI(screen, fit);
    EXPECT(near(ui.x, 100.0) && near(ui.y, 50.0));
    const auto fit2 = Feather2D::ComputeUIFit({400, 200}, {800, 600});
    EXPECT(near(fit2.scale, 2.0) && near(fit2.offset.x, 0.0) && near(fit2.offset.y, 100.0));
    const Vector2 letterboxed = Feather2D::UIToScreen({0, 0}, fit2);
    EXPECT(near(letterboxed.x, 0.0) && near(letterboxed.y, 100.0));
    const Vector2 centerUI = Feather2D::ScreenToUI({400, 300}, fit2);
    EXPECT(near(centerUI.x, 200.0) && near(centerUI.y, 100.0));
    const auto invalid = Feather2D::ComputeUIFit({0, 0}, {800, 600});
    EXPECT(near(invalid.scale, 1.0));
}

void testUITextInput() {
    using namespace Feather2D;
    UICanvas canvas;
    auto input = canvas.addElement<UITextInput>();
    input->bounds = {10, 10, 200, 40};
    input->maxLength = 8;
    std::string lastChange;
    std::string submittedText;
    input->onChange = [&](const std::string &value) { lastChange = value; };
    input->onSubmit = [&](const std::string &value) { submittedText = value; };

    UIInput click;
    click.mousePosition = {20, 20};
    click.mousePressed = true;
    click.mouseDown = true;
    canvas.update(click);
    EXPECT(input->focused);

    UIInput typing;
    typing.textInput = "abc";
    canvas.update(typing);
    EXPECT(input->text == "abc" && lastChange == "abc");

    UIInput overflow;
    overflow.textInput = "defgh";
    canvas.update(overflow);
    EXPECT(input->text == "abcdefgh" && lastChange == "abcdefgh");

    UIInput backspace;
    backspace.backspacePressed = true;
    canvas.update(backspace);
    EXPECT(input->text == "abcdefg");

    UIInput enter;
    enter.enterPressed = true;
    canvas.update(enter);
    EXPECT(submittedText == "abcdefg");

    input->password = true;
    input->setText("xyz");
    EXPECT(input->text == "xyz" && lastChange == "xyz");
    input->clear();
    EXPECT(input->text.empty());

    UIInput outside;
    outside.mousePosition = {300, 300};
    outside.mousePressed = true;
    outside.mouseDown = true;
    canvas.update(outside);
    EXPECT(!input->focused);
    UIInput ignored;
    ignored.textInput = "no";
    canvas.update(ignored);
    EXPECT(input->text.empty());

    const auto codepoints = ResourceManager::CollectCodepoints("A中中 a\n");
    EXPECT(std::find(codepoints.begin(), codepoints.end(), 'A') != codepoints.end());
    EXPECT(std::find(codepoints.begin(), codepoints.end(), ' ') != codepoints.end());
    EXPECT(std::count(codepoints.begin(), codepoints.end(), 0x4E2D) == 1);
}

void testReflection() {
    using namespace Feather2D::Reflection;
    EXPECT(memberCount<ReflectedCard>() == 5);
    EXPECT((memberName<ReflectedCard, 0>() == "id"));
    EXPECT((memberName<ReflectedCard, 1>() == "power"));
    EXPECT((memberName<ReflectedCard, 2>() == "rare"));
    EXPECT((memberName<ReflectedCard, 3>() == "name"));
    EXPECT((memberName<ReflectedCard, 4>() == "rarity"));
    EXPECT(hasMember<ReflectedCard>("name"));
    EXPECT(!hasMember<ReflectedCard>("missing"));

    constexpr auto infos = memberInfos<ReflectedCard>();
    EXPECT(infos.size() == 5);
    EXPECT(std::meta::identifier_of(infos[0]) == "id");
    EXPECT(std::meta::identifier_of(infos[4]) == "rarity");

    ReflectedCard card{7, 3.5f, true, "Fireball", ReflectedRarity::Epic};
    EXPECT((getMember<ReflectedCard, 0>(card) == 7));
    getMember<ReflectedCard, 0>(card) = 42;
    EXPECT(card.id == 42);
    const ReflectedCard &constCard = card;
    EXPECT((getMember<ReflectedCard, 0>(constCard) == 42));

    std::vector<std::string> names;
    forEachMember(card, [&](std::string_view name, const auto &) {
        names.emplace_back(name);
    });
    EXPECT(names.size() == 5 && names[3] == "name");

    int intSum = 0;
    forEachMember(card, [&](std::string_view, auto &value) {
        if constexpr (std::is_same_v<std::remove_cvref_t<decltype(value)>, int>)
            intSum += value;
    });
    EXPECT(intSum == 42);

    cJSON *json = toJSON(card);
    EXPECT(json != nullptr);
    const cJSON *idJson = cJSON_GetObjectItem(json, "id");
    const cJSON *powerJson = cJSON_GetObjectItem(json, "power");
    const cJSON *rareJson = cJSON_GetObjectItem(json, "rare");
    const cJSON *nameJson = cJSON_GetObjectItem(json, "name");
    const cJSON *rarityJson = cJSON_GetObjectItem(json, "rarity");
    EXPECT(cJSON_IsNumber(idJson) && near(idJson->valuedouble, 42.0));
    EXPECT(cJSON_IsNumber(powerJson) && near(powerJson->valuedouble, 3.5, 1e-4));
    EXPECT(cJSON_IsBool(rareJson) && cJSON_IsTrue(rareJson));
    EXPECT(cJSON_IsString(nameJson) && std::string(nameJson->valuestring) == "Fireball");
    EXPECT(cJSON_IsNumber(rarityJson) && near(rarityJson->valuedouble, 2.0));

    ReflectedCard parsed;
    EXPECT(fromJSON(parsed, json));
    EXPECT(parsed.id == 42);
    EXPECT(near(parsed.power, 3.5, 1e-4));
    EXPECT(parsed.rare);
    EXPECT(parsed.name == "Fireball");
    EXPECT(parsed.rarity == ReflectedRarity::Epic);
    cJSON_Delete(json);

    // Missing fields keep their existing values.
    cJSON *partial = cJSON_Parse(R"({"id":9,"rare":false})");
    ReflectedCard kept{1, 2.5f, true, "Keep", ReflectedRarity::Rare};
    EXPECT(fromJSON(kept, partial));
    EXPECT(kept.id == 9);
    EXPECT(near(kept.power, 2.5, 1e-4));
    EXPECT(!kept.rare);
    EXPECT(kept.name == "Keep");
    EXPECT(kept.rarity == ReflectedRarity::Rare);
    cJSON_Delete(partial);

    // Invalid JSON / wrong field types are rejected.
    cJSON *wrongType = cJSON_Parse(R"({"id":"bad"})");
    ReflectedCard unchanged;
    EXPECT(!fromJSON(unchanged, wrongType));
    EXPECT(unchanged.id == 0);
    cJSON_Delete(wrongType);
    cJSON *notObject = cJSON_Parse("[1,2]");
    EXPECT(!fromJSON(unchanged, notObject));
    cJSON_Delete(notObject);
}

void testReflectionNestedAndAnnotations() {
    using namespace Feather2D::Reflection;

    EXPECT((hasTypeAnnotation<ReflectedNestedCard, TableAnnotation>()));
    EXPECT((!hasTypeAnnotation<ReflectedCard, TableAnnotation>()));
    EXPECT((getTypeAnnotation<ReflectedNestedCard, TableAnnotation>().view() == "cards"));

    EXPECT((hasMemberAnnotation<ReflectedNestedCard, 0, FieldName>()));
    EXPECT((!hasMemberAnnotation<ReflectedNestedCard, 0, Ignore>()));
    EXPECT((hasMemberAnnotation<ReflectedNestedCard, 1, Ignore>()));
    EXPECT((!hasMemberAnnotation<ReflectedNestedCard, 2, Ignore>()));
    EXPECT((getMemberAnnotation<ReflectedNestedCard, 0, FieldName>().view() == "card_id"));
    EXPECT((jsonKey<ReflectedNestedCard, 0>().view() == "card_id"));
    EXPECT((jsonKey<ReflectedNestedCard, 2>().view() == "stats"));
    EXPECT((isJsonIgnored<ReflectedNestedCard, 1>()));
    EXPECT((!isJsonIgnored<ReflectedNestedCard, 0>()));

    ReflectedNestedCard card;
    card.id = 12;
    card.internalCode = 99;
    card.stats = {3, 4.5f};
    card.tags = {1, 2, 3};
    card.values = {0.5f, 1.5f, 2.5f};
    card.upgrades = {{1, 1.5f}, {2, 2.5f}};

    cJSON *json = toJSON(card);
    EXPECT(json != nullptr);
    const cJSON *idJson = cJSON_GetObjectItem(json, "card_id");
    EXPECT(cJSON_IsNumber(idJson) && near(idJson->valuedouble, 12.0));
    EXPECT(cJSON_GetObjectItem(json, "id") == nullptr);
    EXPECT(cJSON_GetObjectItem(json, "internalCode") == nullptr);

    const cJSON *statsJson = cJSON_GetObjectItem(json, "stats");
    EXPECT(cJSON_IsObject(statsJson));
    const cJSON *attackJson = cJSON_GetObjectItem(statsJson, "attack");
    const cJSON *speedJson = cJSON_GetObjectItem(statsJson, "speed");
    EXPECT(cJSON_IsNumber(attackJson) && near(attackJson->valuedouble, 3.0));
    EXPECT(cJSON_IsNumber(speedJson) && near(speedJson->valuedouble, 4.5, 1e-4));

    const cJSON *tagsJson = cJSON_GetObjectItem(json, "tags");
    EXPECT(cJSON_IsArray(tagsJson) && cJSON_GetArraySize(tagsJson) == 3);
    const cJSON *tag1 = cJSON_GetArrayItem(tagsJson, 1);
    EXPECT(cJSON_IsNumber(tag1) && near(tag1->valuedouble, 2.0));

    const cJSON *valuesJson = cJSON_GetObjectItem(json, "values");
    EXPECT(cJSON_IsArray(valuesJson) && cJSON_GetArraySize(valuesJson) == 3);
    const cJSON *value2 = cJSON_GetArrayItem(valuesJson, 2);
    EXPECT(cJSON_IsNumber(value2) && near(value2->valuedouble, 2.5, 1e-4));

    const cJSON *upgradesJson = cJSON_GetObjectItem(json, "upgrades");
    EXPECT(cJSON_IsArray(upgradesJson) && cJSON_GetArraySize(upgradesJson) == 2);
    const cJSON *upgrade1 = cJSON_GetArrayItem(upgradesJson, 1);
    EXPECT(cJSON_IsObject(upgrade1));
    const cJSON *upAttack = cJSON_GetObjectItem(upgrade1, "attack");
    const cJSON *upSpeed = cJSON_GetObjectItem(upgrade1, "speed");
    EXPECT(cJSON_IsNumber(upAttack) && near(upAttack->valuedouble, 2.0));
    EXPECT(cJSON_IsNumber(upSpeed) && near(upSpeed->valuedouble, 2.5, 1e-4));

    ReflectedNestedCard parsed;
    parsed.internalCode = 7; // ignored field is left untouched
    EXPECT(fromJSON(parsed, json));
    EXPECT(parsed.id == 12);
    EXPECT(parsed.internalCode == 7);
    EXPECT(parsed.stats.attack == 3);
    EXPECT(near(parsed.stats.speed, 4.5, 1e-4));
    EXPECT(parsed.tags.size() == 3 && parsed.tags[1] == 2 && parsed.tags[2] == 3);
    EXPECT(near(parsed.values[0], 0.5, 1e-4) && near(parsed.values[2], 2.5, 1e-4));
    EXPECT(parsed.upgrades.size() == 2 && parsed.upgrades[1].attack == 2);
    EXPECT(near(parsed.upgrades[1].speed, 2.5, 1e-4));

    // Wrong array length / element type / nested field type fail.
    ReflectedNestedCard rejected;
    cJSON *badArray = cJSON_Parse(R"({"values":[1,2]})");
    EXPECT(!fromJSON(rejected, badArray));
    cJSON_Delete(badArray);
    cJSON *badVector = cJSON_Parse(R"({"tags":[1,"no"]})");
    EXPECT(!fromJSON(rejected, badVector));
    cJSON_Delete(badVector);
    cJSON *badNested = cJSON_Parse(R"({"stats":{"attack":"no"}})");
    EXPECT(!fromJSON(rejected, badNested));
    cJSON_Delete(badNested);

    // Missing nested/vector/array fields keep existing values.
    cJSON *partial = cJSON_Parse(R"({"card_id":5})");
    ReflectedNestedCard kept;
    kept.tags = {9};
    kept.values = {1.0f, 2.0f, 3.0f};
    kept.stats = {8, 9.0f};
    EXPECT(fromJSON(kept, partial));
    EXPECT(kept.id == 5 && kept.tags.size() == 1 && kept.tags[0] == 9);
    EXPECT(kept.stats.attack == 8 && near(kept.stats.speed, 9.0, 1e-4));
    cJSON_Delete(partial);

    cJSON_Delete(json);
}

void testResourceCache() {
    Feather2D::ResourceCache<int> cache;
    int created = 0;
    int destroyed = 0;
    auto factory = [&](const std::string &key) {
        ++created;
        const int seed = key == "a" ? 42 : 0;
        return std::shared_ptr<int>(new int(seed), [&](int *p) {
            ++destroyed;
            delete p;
        });
    };

    {
        auto first = cache.Get("a", factory);
        EXPECT(first && *first == 42);
        EXPECT(created == 1 && cache.MissCount() == 1 && cache.HitCount() == 0);
        auto second = cache.Get("a", factory);
        EXPECT(second == first);
        EXPECT(created == 1 && cache.MissCount() == 1 && cache.HitCount() == 1);
        EXPECT(cache.Find("a") == first);
        EXPECT(cache.Find("missing") == nullptr);
        cache.Prune();
        EXPECT(cache.EntryCount() == 1);
    }
    EXPECT(destroyed == 1);
    EXPECT(cache.Find("a") == nullptr); // expired entry is pruned
    auto third = cache.Get("a", factory);
    EXPECT(third && created == 2);
    EXPECT(cache.EntryCount() == 1);
    auto missing = cache.Get("bad", [](const std::string &) {
        return std::shared_ptr<int>();
    });
    EXPECT(!missing);
    auto manual = std::make_shared<int>(7);
    cache.Put("manual", manual);
    EXPECT(cache.Find("manual") == manual);
    cache.Put("manual", nullptr);
    EXPECT(cache.Find("manual") == nullptr);
    cache.Clear();
    EXPECT(cache.EntryCount() == 0);
    cache.ResetStats();
    EXPECT(cache.HitCount() == 0 && cache.MissCount() == 0);

    EXPECT(Feather2D::ResourceManager::NormalizePath("assets\\data/../x.png") == "assets/x.png");
    EXPECT(Feather2D::ResourceManager::NormalizePath("assets/resources/a.png") == "assets/resources/a.png");
}

} // namespace

int main() {
    Feather2D::setTraceLogLevel(LOG_ERROR);
    testWindowConfig();
    testGameObjectScale();
    testSceneBaseObjects();
    testSceneManager();
    testFixedTimestep();
    testTimer();
    testEventBus();
    testInputManager();
    testComponents();
    testAnimation();
    testPhysicsWorld2D();
    testUI();
    testTileMap();
    testParticles();
    testObjectPool();
    testPrefab();
    testFileWatcher();
    testStateMachine();
    testSpriteRenderer();
    testCameraUtils();
    testCamera2DFollow();
    testSceneEditor();
    testTween();
    testUIExtensions();
    testUITextInput();
    testReflection();
    testReflectionNestedAndAnnotations();
    testResourceCache();
    if (failures == 0)
        std::printf("All engine checks passed\n");
    return failures == 0 ? 0 : 1;
}

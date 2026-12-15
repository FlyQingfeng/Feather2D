//
// Unified keyboard/mouse input wrapper with named action bindings.
// Call Update() once per frame before querying edge-triggered states.
//

#ifndef FEATHER2D_INPUTMANAGER_H
#define FEATHER2D_INPUTMANAGER_H

#include <functional>
#include <initializer_list>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    class InputManager {
    public:
        static InputManager &Instance();

        InputManager() = default;

        // Latches current key/mouse states and computes pressed/released edges.
        void Update();

        // Raw key queries (latched by Update()).
        bool IsKeyDown(int key) const;
        bool IsKeyPressed(int key) const;
        bool IsKeyReleased(int key) const;

        // Raw mouse button queries (latched by Update()).
        bool IsMouseButtonDown(int button) const;
        bool IsMouseButtonPressed(int button) const;
        bool IsMouseButtonReleased(int button) const;

        Vector2 GetMousePosition() const { return mousePosition_; }
        Vector2 GetMouseDelta() const { return mouseDelta_; }
        float GetMouseWheelMove() const { return mouseWheel_; }

        // UTF-8 text entered this frame (from raylib GetCharPressed()).
        const std::string &GetTextInput() const { return textInput_; }

        // Named actions. An action can contain several keys and mouse buttons.
        void BindAction(const std::string &action, std::vector<int> keys);
        void BindAction(const std::string &action, std::initializer_list<int> keys);
        void BindMouseButton(const std::string &action, int button);
        void UnbindAction(const std::string &action);
        void ClearActions();
        bool HasAction(const std::string &action) const;

        bool IsActionDown(const std::string &action) const;
        bool IsActionPressed(const std::string &action) const;
        bool IsActionReleased(const std::string &action) const;

        // JSON format:
        // { "actions": { "jump": ["space", "w", "up"], "shoot": ["mouse_left"] } }
        bool LoadBindingsJSON(const std::string &path);

        // Clears all latched state and restores raylib providers.
        void Reset();

        // Optional state providers (used by tests or custom backends).
        // When not set, states are read from raylib.
        void SetKeyStateProvider(std::function<bool(int)> provider);
        void SetMouseButtonProvider(std::function<bool(int)> provider);

        static int KeyFromName(const std::string &name);
        static int MouseButtonFromName(const std::string &name);

    private:
        struct ActionBinding {
            std::vector<int> keys;
            std::vector<int> mouseButtons;
        };

        std::unordered_map<std::string, ActionBinding> actions_;
        std::unordered_set<int> keysDown_;
        std::unordered_set<int> keysPrev_;
        std::unordered_set<int> mouseDown_;
        std::unordered_set<int> mousePrev_;

        Vector2 mousePosition_{0, 0};
        Vector2 mouseDelta_{0, 0};
        float mouseWheel_ = 0.0f;
        std::string textInput_;

        std::function<bool(int)> keyProvider_;
        std::function<bool(int)> mouseProvider_;
    };

} // namespace Feather2D

#endif // FEATHER2D_INPUTMANAGER_H

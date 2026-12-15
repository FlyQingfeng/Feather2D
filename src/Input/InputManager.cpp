#include "InputManager.h"
#include "raylib.h"

#include <algorithm>
#include <cctype>

#include "Utils/FileUtils.h"
#include "cJSON.h"

namespace Feather2D {

namespace {
constexpr int kMaxKeyboardKey = 512; // Matches raylib's MAX_KEYBOARD_KEYS
constexpr int kMouseButtonCount = 7;

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

void AppendCodepointUtf8(std::string &out, int codepoint) {
    if (codepoint <= 0)
        return;
    if (codepoint <= 0x7F) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((codepoint >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((codepoint >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | ((codepoint >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}
} // namespace

InputManager &InputManager::Instance() {
    static InputManager instance;
    return instance;
}

void InputManager::Update() {
    textInput_.clear();
    if (!keyProvider_) {
        for (int codepoint = ::GetCharPressed(); codepoint != 0;
             codepoint = ::GetCharPressed())
            AppendCodepointUtf8(textInput_, codepoint);
    }

    keysPrev_ = std::move(keysDown_);
    keysDown_.clear();
    for (int key = 0; key < kMaxKeyboardKey; ++key) {
        const bool down = keyProvider_ ? keyProvider_(key) : ::IsKeyDown(key);
        if (down)
            keysDown_.insert(key);
    }

    mousePrev_ = std::move(mouseDown_);
    mouseDown_.clear();
    for (int button = 0; button < kMouseButtonCount; ++button) {
        const bool down = mouseProvider_ ? mouseProvider_(button) : ::IsMouseButtonDown(button);
        if (down)
            mouseDown_.insert(button);
    }

    if (!mouseProvider_) {
        mousePosition_ = ::GetMousePosition();
        mouseDelta_ = ::GetMouseDelta();
        mouseWheel_ = ::GetMouseWheelMove();
    }
}

bool InputManager::IsKeyDown(int key) const {
    return keysDown_.find(key) != keysDown_.end();
}

bool InputManager::IsKeyPressed(int key) const {
    return IsKeyDown(key) && keysPrev_.find(key) == keysPrev_.end();
}

bool InputManager::IsKeyReleased(int key) const {
    return !IsKeyDown(key) && keysPrev_.find(key) != keysPrev_.end();
}

bool InputManager::IsMouseButtonDown(int button) const {
    return mouseDown_.find(button) != mouseDown_.end();
}

bool InputManager::IsMouseButtonPressed(int button) const {
    return IsMouseButtonDown(button) && mousePrev_.find(button) == mousePrev_.end();
}

bool InputManager::IsMouseButtonReleased(int button) const {
    return !IsMouseButtonDown(button) && mousePrev_.find(button) != mousePrev_.end();
}

void InputManager::BindAction(const std::string &action, std::vector<int> keys) {
    if (action.empty())
        return;
    actions_[action].keys = std::move(keys);
}

void InputManager::BindAction(const std::string &action, std::initializer_list<int> keys) {
    BindAction(action, std::vector<int>(keys));
}

void InputManager::BindMouseButton(const std::string &action, int button) {
    if (action.empty())
        return;
    auto &buttons = actions_[action].mouseButtons;
    if (std::find(buttons.begin(), buttons.end(), button) == buttons.end())
        buttons.push_back(button);
}

void InputManager::UnbindAction(const std::string &action) {
    actions_.erase(action);
}

void InputManager::ClearActions() {
    actions_.clear();
}

bool InputManager::HasAction(const std::string &action) const {
    return actions_.find(action) != actions_.end();
}

bool InputManager::IsActionDown(const std::string &action) const {
    const auto it = actions_.find(action);
    if (it == actions_.end())
        return false;
    for (int key : it->second.keys) {
        if (IsKeyDown(key))
            return true;
    }
    for (int button : it->second.mouseButtons) {
        if (IsMouseButtonDown(button))
            return true;
    }
    return false;
}

bool InputManager::IsActionPressed(const std::string &action) const {
    const auto it = actions_.find(action);
    if (it == actions_.end())
        return false;
    for (int key : it->second.keys) {
        if (IsKeyPressed(key))
            return true;
    }
    for (int button : it->second.mouseButtons) {
        if (IsMouseButtonPressed(button))
            return true;
    }
    return false;
}

bool InputManager::IsActionReleased(const std::string &action) const {
    const auto it = actions_.find(action);
    if (it == actions_.end())
        return false;
    for (int key : it->second.keys) {
        if (IsKeyReleased(key))
            return true;
    }
    for (int button : it->second.mouseButtons) {
        if (IsMouseButtonReleased(button))
            return true;
    }
    return false;
}

bool InputManager::LoadBindingsJSON(const std::string &path) {
    cJSON *root = FileUtils::LoadJSON(path);
    if (!root)
        return false;
    cJSON *actions = cJSON_GetObjectItem(root, "actions");
    if (!cJSON_IsObject(actions)) {
        cJSON_Delete(root);
        return false;
    }
    bool ok = true;
    cJSON *item = nullptr;
    cJSON_ArrayForEach(item, actions) {
        if (!item->string || !cJSON_IsArray(item)) {
            ok = false;
            continue;
        }
        const std::string name = item->string;
        ActionBinding binding;
        cJSON *entry = nullptr;
        cJSON_ArrayForEach(entry, item) {
            if (!cJSON_IsString(entry) || !entry->valuestring) {
                ok = false;
                continue;
            }
            const std::string value = entry->valuestring;
            const int mouse = MouseButtonFromName(value);
            if (mouse >= 0) {
                if (std::find(binding.mouseButtons.begin(), binding.mouseButtons.end(), mouse) ==
                    binding.mouseButtons.end())
                    binding.mouseButtons.push_back(mouse);
                continue;
            }
            const int key = KeyFromName(value);
            if (key == 0) {
                ok = false;
                continue;
            }
            if (std::find(binding.keys.begin(), binding.keys.end(), key) == binding.keys.end())
                binding.keys.push_back(key);
        }
        actions_[name] = std::move(binding);
    }
    cJSON_Delete(root);
    return ok;
}

void InputManager::Reset() {
    actions_.clear();
    keysDown_.clear();
    keysPrev_.clear();
    mouseDown_.clear();
    mousePrev_.clear();
    mousePosition_ = {0, 0};
    mouseDelta_ = {0, 0};
    mouseWheel_ = 0.0f;
    textInput_.clear();
    keyProvider_ = nullptr;
    mouseProvider_ = nullptr;
}

void InputManager::SetKeyStateProvider(std::function<bool(int)> provider) {
    keyProvider_ = std::move(provider);
    keysDown_.clear();
    keysPrev_.clear();
}

void InputManager::SetMouseButtonProvider(std::function<bool(int)> provider) {
    mouseProvider_ = std::move(provider);
    mouseDown_.clear();
    mousePrev_.clear();
}

int InputManager::MouseButtonFromName(const std::string &name) {
    const std::string key = Lower(name);
    if (key == "mouse_left" || key == "mouse_button_left")
        return MOUSE_BUTTON_LEFT;
    if (key == "mouse_right" || key == "mouse_button_right")
        return MOUSE_BUTTON_RIGHT;
    if (key == "mouse_middle" || key == "mouse_button_middle")
        return MOUSE_BUTTON_MIDDLE;
    if (key == "mouse_side")
        return MOUSE_BUTTON_SIDE;
    if (key == "mouse_extra")
        return MOUSE_BUTTON_EXTRA;
    if (key == "mouse_forward")
        return MOUSE_BUTTON_FORWARD;
    if (key == "mouse_back")
        return MOUSE_BUTTON_BACK;
    return -1;
}

int InputManager::KeyFromName(const std::string &name) {
    const std::string key = Lower(name);
    if (key.size() == 1) {
        const char c = key[0];
        if (c >= 'a' && c <= 'z')
            return KEY_A + (c - 'a');
        if (c >= '0' && c <= '9')
            return KEY_ZERO + (c - '0');
        if (c == ' ')
            return KEY_SPACE;
        if (c == '-')
            return KEY_MINUS;
        if (c == '=')
            return KEY_EQUAL;
        if (c == ',')
            return KEY_COMMA;
        if (c == '.')
            return KEY_PERIOD;
        if (c == '/')
            return KEY_SLASH;
        if (c == ';')
            return KEY_SEMICOLON;
        if (c == '\'')
            return KEY_APOSTROPHE;
        if (c == '[')
            return KEY_LEFT_BRACKET;
        if (c == ']')
            return KEY_RIGHT_BRACKET;
        if (c == '\\')
            return KEY_BACKSLASH;
        if (c == '`')
            return KEY_GRAVE;
    }

    static const std::unordered_map<std::string, int> names = {
        {"space", KEY_SPACE},          {"enter", KEY_ENTER},
        {"return", KEY_ENTER},         {"escape", KEY_ESCAPE},
        {"esc", KEY_ESCAPE},           {"tab", KEY_TAB},
        {"backspace", KEY_BACKSPACE},  {"insert", KEY_INSERT},
        {"delete", KEY_DELETE},        {"up", KEY_UP},
        {"down", KEY_DOWN},            {"left", KEY_LEFT},
        {"right", KEY_RIGHT},          {"pageup", KEY_PAGE_UP},
        {"pagedown", KEY_PAGE_DOWN},   {"home", KEY_HOME},
        {"end", KEY_END},              {"left_shift", KEY_LEFT_SHIFT},
        {"right_shift", KEY_RIGHT_SHIFT}, {"shift", KEY_LEFT_SHIFT},
        {"left_control", KEY_LEFT_CONTROL}, {"right_control", KEY_RIGHT_CONTROL},
        {"control", KEY_LEFT_CONTROL}, {"left_alt", KEY_LEFT_ALT},
        {"right_alt", KEY_RIGHT_ALT},  {"alt", KEY_LEFT_ALT},
        {"minus", KEY_MINUS},          {"equal", KEY_EQUAL},
        {"comma", KEY_COMMA},          {"period", KEY_PERIOD},
        {"slash", KEY_SLASH},          {"semicolon", KEY_SEMICOLON},
        {"apostrophe", KEY_APOSTROPHE}, {"left_bracket", KEY_LEFT_BRACKET},
        {"right_bracket", KEY_RIGHT_BRACKET}, {"backslash", KEY_BACKSLASH},
        {"grave", KEY_GRAVE},          {"f1", KEY_F1},
        {"f2", KEY_F2},                {"f3", KEY_F3},
        {"f4", KEY_F4},                {"f5", KEY_F5},
        {"f6", KEY_F6},                {"f7", KEY_F7},
        {"f8", KEY_F8},                {"f9", KEY_F9},
        {"f10", KEY_F10},              {"f11", KEY_F11},
        {"f12", KEY_F12},              {"kp_0", KEY_KP_0},
        {"kp_1", KEY_KP_1},            {"kp_2", KEY_KP_2},
        {"kp_3", KEY_KP_3},            {"kp_4", KEY_KP_4},
        {"kp_5", KEY_KP_5},            {"kp_6", KEY_KP_6},
        {"kp_7", KEY_KP_7},            {"kp_8", KEY_KP_8},
        {"kp_9", KEY_KP_9},            {"kp_decimal", KEY_KP_DECIMAL},
        {"kp_divide", KEY_KP_DIVIDE},  {"kp_multiply", KEY_KP_MULTIPLY},
        {"kp_subtract", KEY_KP_SUBTRACT}, {"kp_add", KEY_KP_ADD},
        {"kp_enter", KEY_KP_ENTER},    {"kp_equal", KEY_KP_EQUAL},
    };
    const auto it = names.find(key);
    return it == names.end() ? 0 : it->second;
}

} // namespace Feather2D

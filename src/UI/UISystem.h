//
// Lightweight retained-mode UI: elements, button, label, panel, image,
// scroll view and canvas. Input state is decoupled from rendering.
//

#ifndef FEATHER2D_UISYSTEM_H
#define FEATHER2D_UISYSTEM_H

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    class InputManager;

    struct UIInput {
        Vector2 mousePosition{0, 0};
        bool mouseDown = false;
        bool mousePressed = false;
        bool mouseReleased = false;
        float mouseWheel = 0.0f;
        // UTF-8 text entered this frame and edge-triggered keyboard actions.
        std::string textInput;
        bool backspacePressed = false;
        bool enterPressed = false;
        bool tabPressed = false;
        bool escapePressed = false;
        // Set by UICanvas when a higher element blocks the pointer.
        bool pointerBlocked = false;

        static UIInput FromInputManager(InputManager &input);
    };

    inline bool PointInRect(Vector2 point, const Rectangle &rect) {
        return point.x >= rect.x && point.x <= rect.x + rect.width &&
               point.y >= rect.y && point.y <= rect.y + rect.height;
    }

    // Virtual-resolution fit helpers (letterbox): map screen <-> UI coordinates.
    struct UIFitTransform {
        float scale = 1.0f;
        Vector2 offset{0, 0};
    };
    UIFitTransform ComputeUIFit(Vector2 virtualSize, Vector2 screenSize);
    Vector2 ScreenToUI(Vector2 screenPosition, const UIFitTransform &fit);
    Vector2 UIToScreen(Vector2 uiPosition, const UIFitTransform &fit);

    class UIElement {
    public:
        virtual ~UIElement() = default;

        Rectangle bounds{0, 0, 0, 0};
        bool visible = true;
        bool enabled = true;

        // Generic drag support. Elements that do not override update() (panel,
        // label, image, custom elements) automatically support dragging.
        bool draggable = false;
        bool dragMovesBounds = true;
        std::function<void(Vector2 mousePosition)> onDragStart;
        std::function<void(Vector2 mousePosition, Vector2 delta)> onDrag;
        std::function<void(Vector2 mousePosition)> onDragEnd;

        // Default implementation handles drag state.
        virtual void update(const UIInput &input);
        virtual void render() const {}
        virtual bool blocksPointer() const { return true; }

        bool hitTest(Vector2 point) const { return PointInRect(point, bounds); }
        bool isDragging() const { return dragging_; }
        Vector2 getDragOffset() const { return dragOffset_; }

    private:
        bool dragging_ = false;
        Vector2 dragOffset_{0, 0};
        Vector2 lastMouse_{0, 0};
    };

    class UIPanel : public UIElement {
    public:
        Color color{40, 45, 65, 230};
        Color borderColor{255, 255, 255, 80};
        float borderThickness = 1.0f;

        void render() const override;
    };

    class UIImage : public UIElement {
    public:
        std::shared_ptr<Texture2D> texture;
        // Zero width/height uses the full texture.
        Rectangle sourceRect{0, 0, 0, 0};
        Color tint{255, 255, 255, 255};
        bool flipX = false;
        bool flipY = false;

        void setTexture(std::shared_ptr<Texture2D> tex) { texture = std::move(tex); }
        bool setTexture(const std::string &path);
        Rectangle getCurrentSourceRect() const;
        void render() const override;
    };

    class UILabel : public UIElement {
    public:
        std::string text;
        int fontSize = 20;
        Color color{255, 255, 255, 255};
        bool centered = false;
        bool wrap = false;
        std::shared_ptr<Font> font; // optional custom font (UTF-8 support)

        bool blocksPointer() const override { return false; }
        void render() const override;
    };

    class UIButton : public UIElement {
    public:
        std::string text;
        int fontSize = 20;
        Color normalColor{54, 65, 106, 255};
        Color hoverColor{255, 232, 148, 255};
        Color pressedColor{220, 190, 100, 255};
        Color disabledColor{80, 80, 90, 255};
        Color textColor{255, 255, 255, 255};
        Color activeTextColor{23, 19, 40, 255};
        std::function<void()> onClick;
        std::shared_ptr<Font> font;

        bool isHovered() const { return hovered_; }
        bool isPressed() const { return pressed_; }

        void update(const UIInput &input) override;
        void render() const override;

    private:
        bool hovered_ = false;
        bool pressed_ = false;
    };

    // Scroll state helper for lists: wheel scrolling and drag-to-scroll.
    // Render clipped content yourself using getContentRect() / scrollOffset.
    class UIScrollView : public UIElement {
    public:
        Vector2 contentSize{0, 0};
        Vector2 scrollOffset{0, 0};
        float scrollSpeed = 50.0f;
        bool dragToScroll = true;

        void setContentSize(Vector2 size);
        Vector2 getContentSize() const { return contentSize; }
        void scrollBy(Vector2 delta);
        void setScrollOffset(Vector2 offset);
        Vector2 getMaxScroll() const;
        Rectangle getContentRect() const;
        bool isScrolling() const { return scrolling_; }

        void update(const UIInput &input) override;

    private:
        bool scrolling_ = false;
        Vector2 lastMouse_{0, 0};
        void clampScroll();
    };

    class UITextInput : public UIElement {
    public:
        std::string text;
        std::string placeholder;
        bool password = false;
        int maxLength = 32;
        int fontSize = 20;
        std::shared_ptr<Font> font;
        Color backgroundColor{255, 255, 255, 255};
        Color borderColor{140, 120, 95, 255};
        Color focusedBorderColor{70, 130, 220, 255};
        Color textColor{35, 35, 45, 255};
        Color placeholderColor{150, 145, 140, 255};
        bool focused = false;
        std::function<void(const std::string &)> onChange;
        std::function<void(const std::string &)> onSubmit;

        void setText(const std::string &value);
        void clear() { setText(""); }
        const std::string &getText() const { return text; }
        void update(const UIInput &input) override;
        void render() const override;
    };

    class UICanvas {
    public:
        template <typename T, typename... Args>
        std::shared_ptr<T> addElement(Args &&...args) {
            auto element = std::make_shared<T>(std::forward<Args>(args)...);
            elements_.push_back(element);
            return element;
        }

        void addElement(std::shared_ptr<UIElement> element);
        bool removeElement(UIElement *element);
        void clear() { elements_.clear(); }
        std::size_t getElementCount() const { return elements_.size(); }
        std::shared_ptr<UIElement> getElement(std::size_t index) const;

        void update(const UIInput &input);
        void updateFromInput();
        void render() const;

    private:
        std::vector<std::shared_ptr<UIElement>> elements_;
    };

} // namespace Feather2D

#endif // FEATHER2D_UISYSTEM_H

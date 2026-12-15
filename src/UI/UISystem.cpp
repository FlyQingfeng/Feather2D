#include "UISystem.h"
#include "raylib.h"

#include <algorithm>
#include <cmath>

#include "Graphics/Renderer.h"
#include "Input/InputManager.h"
#include "Resource/ResourceManager.h"

namespace Feather2D {

namespace {
float measureText(const std::shared_ptr<Font> &font, const std::string &text, int fontSize,
                  float spacing) {
    if (text.empty())
        return 0.0f;
    if (font)
        return ::MeasureTextEx(*font, text.c_str(), static_cast<float>(fontSize), spacing).x;
    return static_cast<float>(::MeasureText(text.c_str(), fontSize));
}

std::size_t utf8CodepointLength(const std::string &text, std::size_t index) {
    const unsigned char c = static_cast<unsigned char>(text[index]);
    std::size_t length = 1;
    if ((c & 0x80u) == 0)
        length = 1;
    else if ((c & 0xE0u) == 0xC0u)
        length = 2;
    else if ((c & 0xF0u) == 0xE0u)
        length = 3;
    else if ((c & 0xF8u) == 0xF0u)
        length = 4;
    return std::min(length, text.size() - index);
}

std::vector<std::string> wrapText(const std::string &text, const std::shared_ptr<Font> &font,
                                  int fontSize, float maxWidth) {
    std::vector<std::string> lines;
    auto appendParagraph = [&](const std::string &paragraph) {
        std::string line;
        for (std::size_t i = 0; i < paragraph.size();) {
            const std::size_t length = utf8CodepointLength(paragraph, i);
            const std::string glyph = paragraph.substr(i, length);
            const std::string candidate = line + glyph;
            if (!line.empty() &&
                measureText(font, candidate, fontSize, 0.0f) > maxWidth) {
                lines.push_back(line);
                line = glyph;
            } else {
                line = candidate;
            }
            i += length;
        }
        lines.push_back(line);
    };

    std::size_t start = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == '\n') {
            appendParagraph(text.substr(start, i - start));
            start = i + 1;
        }
    }
    if (lines.empty())
        lines.push_back("");
    return lines;
}
} // namespace

UIFitTransform ComputeUIFit(Vector2 virtualSize, Vector2 screenSize) {
    UIFitTransform result;
    if (!(virtualSize.x > 0.0f) || !(virtualSize.y > 0.0f) || !(screenSize.x > 0.0f) ||
        !(screenSize.y > 0.0f))
        return result;
    result.scale = std::min(screenSize.x / virtualSize.x, screenSize.y / virtualSize.y);
    result.offset = {(screenSize.x - virtualSize.x * result.scale) * 0.5f,
                     (screenSize.y - virtualSize.y * result.scale) * 0.5f};
    return result;
}

Vector2 ScreenToUI(Vector2 screenPosition, const UIFitTransform &fit) {
    const float scale = fit.scale > 0.0f ? fit.scale : 1.0f;
    return {(screenPosition.x - fit.offset.x) / scale,
            (screenPosition.y - fit.offset.y) / scale};
}

Vector2 UIToScreen(Vector2 uiPosition, const UIFitTransform &fit) {
    const float scale = fit.scale > 0.0f ? fit.scale : 1.0f;
    return {uiPosition.x * scale + fit.offset.x, uiPosition.y * scale + fit.offset.y};
}

UIInput UIInput::FromInputManager(InputManager &input) {
    UIInput result;
    result.mousePosition = input.GetMousePosition();
    result.mouseDown = input.IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    result.mousePressed = input.IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    result.mouseReleased = input.IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    result.mouseWheel = input.GetMouseWheelMove();
    result.textInput = input.GetTextInput();
    result.backspacePressed = input.IsKeyPressed(KEY_BACKSPACE);
    result.enterPressed =
        input.IsKeyPressed(KEY_ENTER) || input.IsKeyPressed(KEY_KP_ENTER);
    result.tabPressed = input.IsKeyPressed(KEY_TAB);
    result.escapePressed = input.IsKeyPressed(KEY_ESCAPE);
    return result;
}

void UIElement::update(const UIInput &input) {
    if (!visible || !enabled) {
        dragging_ = false;
        return;
    }
    if (!draggable) {
        dragging_ = false;
        return;
    }
    if (!dragging_) {
        if (!input.pointerBlocked && input.mousePressed && hitTest(input.mousePosition)) {
            dragging_ = true;
            dragOffset_ = {input.mousePosition.x - bounds.x, input.mousePosition.y - bounds.y};
            lastMouse_ = input.mousePosition;
            if (onDragStart)
                onDragStart(input.mousePosition);
        }
        return;
    }

    const Vector2 delta{input.mousePosition.x - lastMouse_.x,
                        input.mousePosition.y - lastMouse_.y};
    lastMouse_ = input.mousePosition;
    if (dragMovesBounds) {
        bounds.x += delta.x;
        bounds.y += delta.y;
    }
    if (onDrag)
        onDrag(input.mousePosition, delta);
    if (input.mouseReleased || !input.mouseDown) {
        dragging_ = false;
        if (onDragEnd)
            onDragEnd(input.mousePosition);
    }
}

void UIPanel::render() const {
    if (!visible)
        return;
    Renderer::DrawRectangleRec(bounds, color);
    if (borderThickness > 0.0f && borderColor.a > 0)
        Renderer::DrawRectangleLinesEx(bounds, borderThickness, borderColor);
}

bool UIImage::setTexture(const std::string &path) {
    auto loaded = ResourceManager::Instance().LoadTexture(path);
    if (!loaded)
        return false;
    texture = std::move(loaded);
    return true;
}

Rectangle UIImage::getCurrentSourceRect() const {
    Rectangle source = sourceRect;
    if ((source.width <= 0.0f || source.height <= 0.0f) && texture) {
        source = {0.0f, 0.0f, static_cast<float>(texture->width),
                  static_cast<float>(texture->height)};
    }
    if (flipX)
        source.width = -source.width;
    if (flipY)
        source.height = -source.height;
    return source;
}

void UIImage::render() const {
    if (!visible || !texture || texture->id == 0)
        return;
    const Rectangle source = getCurrentSourceRect();
    if (source.width == 0.0f || source.height == 0.0f)
        return;
    Renderer::DrawTexturePro(*texture, source, bounds, {0, 0}, 0.0f, tint);
}

void UILabel::render() const {
    if (!visible || text.empty())
        return;

    auto drawLine = [&](const std::string &line, float x, float y) {
        if (font) {
            Renderer::DrawTextEx(*font, line, {x, y}, static_cast<float>(fontSize), 0.0f, color);
        } else {
            Renderer::DrawText(line, static_cast<int>(x), static_cast<int>(y), fontSize, color);
        }
    };

    if (wrap && bounds.width > 0.0f) {
        const auto lines = wrapText(text, font, fontSize, bounds.width);
        const float lineHeight = static_cast<float>(fontSize) * 1.25f;
        float startY = bounds.y;
        if (centered)
            startY += (bounds.height - lineHeight * static_cast<float>(lines.size())) * 0.5f;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const float width = measureText(font, lines[i], fontSize, 0.0f);
            float x = bounds.x;
            if (centered)
                x += (bounds.width - width) * 0.5f;
            drawLine(lines[i], x, startY + static_cast<float>(i) * lineHeight);
        }
        return;
    }

    if (font) {
        const Vector2 textSize =
            ::MeasureTextEx(*font, text.c_str(), static_cast<float>(fontSize), 0.0f);
        float x = bounds.x;
        float y = bounds.y;
        if (centered) {
            x += (bounds.width - textSize.x) * 0.5f;
            y += (bounds.height - textSize.y) * 0.5f;
        }
        drawLine(text, x, y);
        return;
    }
    const int width = static_cast<int>(measureText(font, text, fontSize, 0.0f));
    int x = static_cast<int>(bounds.x);
    int y = static_cast<int>(bounds.y);
    if (centered) {
        x += static_cast<int>((bounds.width - width) * 0.5f);
        y += static_cast<int>((bounds.height - fontSize) * 0.5f);
    }
    drawLine(text, static_cast<float>(x), static_cast<float>(y));
}

void UIButton::update(const UIInput &input) {
    hovered_ = enabled && visible && !input.pointerBlocked && hitTest(input.mousePosition);
    if (!enabled || !visible) {
        hovered_ = false;
        pressed_ = false;
        return;
    }
    if (hovered_ && input.mousePressed)
        pressed_ = true;
    if (pressed_) {
        if (input.mouseReleased) {
            const bool clicked = hovered_;
            pressed_ = false;
            if (clicked && onClick)
                onClick();
        } else if (!input.mouseDown) {
            pressed_ = false;
        }
    }
}

void UIButton::render() const {
    if (!visible)
        return;
    Color face = normalColor;
    if (!enabled)
        face = disabledColor;
    else if (pressed_)
        face = pressedColor;
    else if (hovered_)
        face = hoverColor;

    Renderer::DrawRectangleRec(bounds, face);
    Renderer::DrawRectangleLinesEx(bounds, 1.0f,
                                   (enabled && (hovered_ || pressed_)) ? WHITE : Fade(WHITE, 0.32f));

    const Color textDrawColor =
        (enabled && (hovered_ || pressed_)) ? activeTextColor : textColor;
    if (font) {
        const Vector2 textSize =
            ::MeasureTextEx(*font, text.c_str(), static_cast<float>(fontSize), 0.0f);
        const Vector2 pos{bounds.x + (bounds.width - textSize.x) * 0.5f,
                          bounds.y + (bounds.height - textSize.y) * 0.5f};
        Renderer::DrawTextEx(*font, text, pos, static_cast<float>(fontSize), 0.0f, textDrawColor);
        return;
    }
    const int textWidth = ::MeasureText(text.c_str(), fontSize);
    const int x = static_cast<int>(bounds.x + (bounds.width - textWidth) * 0.5f);
    const int y = static_cast<int>(bounds.y + (bounds.height - fontSize) * 0.5f);
    Renderer::DrawText(text, x, y, fontSize, textDrawColor);
}

void UIScrollView::setContentSize(Vector2 size) {
    contentSize = {std::max(0.0f, size.x), std::max(0.0f, size.y)};
    clampScroll();
}

void UIScrollView::clampScroll() {
    const Vector2 maxScroll = getMaxScroll();
    scrollOffset.x = std::clamp(scrollOffset.x, 0.0f, maxScroll.x);
    scrollOffset.y = std::clamp(scrollOffset.y, 0.0f, maxScroll.y);
}

void UIScrollView::scrollBy(Vector2 delta) {
    scrollOffset.x += delta.x;
    scrollOffset.y += delta.y;
    clampScroll();
}

void UIScrollView::setScrollOffset(Vector2 offset) {
    scrollOffset = offset;
    clampScroll();
}

Vector2 UIScrollView::getMaxScroll() const {
    return {std::max(0.0f, contentSize.x - bounds.width),
            std::max(0.0f, contentSize.y - bounds.height)};
}

Rectangle UIScrollView::getContentRect() const {
    return {bounds.x - scrollOffset.x, bounds.y - scrollOffset.y, contentSize.x,
            contentSize.y};
}

void UIScrollView::update(const UIInput &input) {
    if (!visible || !enabled) {
        scrolling_ = false;
        return;
    }
    const bool hovered = !input.pointerBlocked && hitTest(input.mousePosition);
    if (hovered && input.mouseWheel != 0.0f)
        scrollBy({0.0f, -input.mouseWheel * scrollSpeed});
    if (!dragToScroll)
        return;
    if (!scrolling_) {
        if (hovered && input.mousePressed) {
            scrolling_ = true;
            lastMouse_ = input.mousePosition;
        }
        return;
    }
    if (input.mouseDown) {
        const Vector2 delta{input.mousePosition.x - lastMouse_.x,
                            input.mousePosition.y - lastMouse_.y};
        lastMouse_ = input.mousePosition;
        scrollBy({-delta.x, -delta.y});
    }
    if (input.mouseReleased || !input.mouseDown)
        scrolling_ = false;
}

void UITextInput::setText(const std::string &value) {
    text = value;
    if (maxLength >= 0 && text.size() > static_cast<std::size_t>(maxLength))
        text.resize(static_cast<std::size_t>(maxLength));
    if (onChange)
        onChange(text);
}

void UITextInput::update(const UIInput &input) {
    if (!visible || !enabled) {
        focused = false;
        return;
    }
    if (input.mousePressed)
        focused = !input.pointerBlocked && hitTest(input.mousePosition);
    if (!focused)
        return;

    bool changed = false;
    for (std::size_t i = 0; i < input.textInput.size();) {
        const std::size_t length = utf8CodepointLength(input.textInput, i);
        const unsigned char c = static_cast<unsigned char>(input.textInput[i]);
        if (c >= 32 && c != 127 &&
            (maxLength < 0 ||
             text.size() + length <= static_cast<std::size_t>(maxLength))) {
            text.append(input.textInput, i, length);
            changed = true;
        }
        i += length;
    }
    if (input.backspacePressed && !text.empty()) {
        std::size_t cut = text.size() - 1;
        while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0u) == 0x80u)
            --cut;
        text.erase(cut);
        changed = true;
    }
    if (changed && onChange)
        onChange(text);
    if (input.enterPressed && onSubmit)
        onSubmit(text);
}

void UITextInput::render() const {
    if (!visible)
        return;
    Renderer::DrawRectangleRec(bounds, backgroundColor);
    Renderer::DrawRectangleLinesEx(bounds, focused ? 2.0f : 1.0f,
                                   focused ? focusedBorderColor : borderColor);
    const std::string display =
        password ? std::string(text.size() > 0 ? text.size() : 0, '*') : text;
    const float padding = 10.0f;
    const float x = bounds.x + padding;
    const float y = bounds.y +
                    (bounds.height - static_cast<float>(fontSize)) * 0.5f;
    if (!display.empty()) {
        if (font)
            Renderer::DrawTextEx(*font, display, {x, y}, static_cast<float>(fontSize), 0.0f,
                                 textColor);
        else
            Renderer::DrawText(display, static_cast<int>(x), static_cast<int>(y), fontSize,
                               textColor);
    } else if (!placeholder.empty()) {
        if (font)
            Renderer::DrawTextEx(*font, placeholder, {x, y}, static_cast<float>(fontSize),
                                 0.0f, placeholderColor);
        else
            Renderer::DrawText(placeholder, static_cast<int>(x), static_cast<int>(y),
                               fontSize, placeholderColor);
    }
    if (focused && std::fmod(static_cast<float>(::GetTime()), 1.0f) < 0.55f) {
        const float textWidth = measureText(font, display, fontSize, 0.0f);
        const float cursorX = x + textWidth + 2.0f;
        Renderer::DrawRectangle(static_cast<int>(cursorX), static_cast<int>(y),
                                2, fontSize, textColor);
    }
}

void UICanvas::addElement(std::shared_ptr<UIElement> element) {
    if (element)
        elements_.push_back(std::move(element));
}

bool UICanvas::removeElement(UIElement *element) {
    if (!element)
        return false;
    for (auto it = elements_.begin(); it != elements_.end(); ++it) {
        if (it->get() == element) {
            elements_.erase(it);
            return true;
        }
    }
    return false;
}

std::shared_ptr<UIElement> UICanvas::getElement(std::size_t index) const {
    if (index >= elements_.size())
        return nullptr;
    return elements_[index];
}

void UICanvas::update(const UIInput &input) {
    int topIndex = -1;
    for (int i = static_cast<int>(elements_.size()) - 1; i >= 0; --i) {
        const auto &element = elements_[static_cast<std::size_t>(i)];
        if (!element || !element->visible || !element->enabled || !element->blocksPointer())
            continue;
        if (element->hitTest(input.mousePosition)) {
            topIndex = i;
            break;
        }
    }
    for (int i = 0; i < static_cast<int>(elements_.size()); ++i) {
        auto &element = elements_[static_cast<std::size_t>(i)];
        if (!element)
            continue;
        UIInput local = input;
        local.pointerBlocked = (topIndex >= 0 && i < topIndex);
        element->update(local);
    }
}

void UICanvas::updateFromInput() {
    update(UIInput::FromInputManager(InputManager::Instance()));
}

void UICanvas::render() const {
    for (const auto &element : elements_) {
        if (element && element->visible)
            element->render();
    }
}

} // namespace Feather2D

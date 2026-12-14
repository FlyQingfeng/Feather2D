#include "Tween.h"

#include <algorithm>

namespace Feather2D {

float ApplyEasing(Easing easing, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    constexpr float pi = 3.14159265358979323846f;
    switch (easing) {
    case Easing::Linear:
        return t;
    case Easing::EaseInQuad:
        return t * t;
    case Easing::EaseOutQuad:
        return 1.0f - (1.0f - t) * (1.0f - t);
    case Easing::EaseInOutQuad:
        return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f;
    case Easing::EaseInCubic:
        return t * t * t;
    case Easing::EaseOutCubic: {
        const float inv = 1.0f - t;
        return 1.0f - inv * inv * inv;
    }
    case Easing::EaseInOutCubic:
        return t < 0.5f ? 4.0f * t * t * t
                        : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
    case Easing::EaseInSine:
        return 1.0f - std::cos(t * pi * 0.5f);
    case Easing::EaseOutSine:
        return std::sin(t * pi * 0.5f);
    case Easing::EaseInOutSine:
        return -(std::cos(pi * t) - 1.0f) * 0.5f;
    case Easing::EaseOutBack: {
        constexpr float c1 = 1.70158f;
        constexpr float c3 = c1 + 1.0f;
        const float u = t - 1.0f;
        return 1.0f + c3 * u * u * u + c1 * u * u;
    }
    }
    return t;
}

float LerpValue(float from, float to, float t) {
    return from + (to - from) * t;
}

Vector2 LerpValue(const Vector2 &from, const Vector2 &to, float t) {
    return {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t};
}

Color LerpValue(const Color &from, const Color &to, float t) {
    auto channel = [t](unsigned char a, unsigned char b) {
        const float value = static_cast<float>(a) +
                            (static_cast<float>(b) - static_cast<float>(a)) * t;
        return static_cast<unsigned char>(std::clamp(std::lround(value), 0L, 255L));
    };
    return {channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b),
            channel(from.a, to.a)};
}

bool TweenManager::cancel(int id) {
    for (auto it = entries_.begin(); it != entries_.end(); ++it) {
        if (it->id == id) {
            if (it->tween)
                it->tween->stop();
            entries_.erase(it);
            return true;
        }
    }
    return false;
}

void TweenManager::clear() {
    for (auto &entry : entries_) {
        if (entry.tween)
            entry.tween->stop();
    }
    entries_.clear();
}

void TweenManager::update(float deltaTime) {
    // Snapshot: callbacks may add/cancel tweens during the update.
    const auto snapshot = entries_;
    for (const auto &entry : snapshot) {
        if (entry.tween)
            entry.tween->update(deltaTime);
    }
    entries_.erase(
        std::remove_if(entries_.begin(), entries_.end(),
                       [](const Entry &entry) {
                           return !entry.tween || entry.tween->isFinished();
                       }),
        entries_.end());
}

bool TweenManager::hasTween(int id) const {
    for (const auto &entry : entries_) {
        if (entry.id == id)
            return true;
    }
    return false;
}

} // namespace Feather2D

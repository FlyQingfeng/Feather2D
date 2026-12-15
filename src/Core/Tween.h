//
// Value tweening with easing, delay, looping and a manager for UI/gameplay animation.
//

#ifndef FEATHER2D_TWEEN_H
#define FEATHER2D_TWEEN_H

#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    enum class Easing {
        Linear,
        EaseInQuad,
        EaseOutQuad,
        EaseInOutQuad,
        EaseInCubic,
        EaseOutCubic,
        EaseInOutCubic,
        EaseInSine,
        EaseOutSine,
        EaseInOutSine,
        EaseOutBack
    };

    float ApplyEasing(Easing easing, float t);

    float LerpValue(float from, float to, float t);
    Vector2 LerpValue(const Vector2 &from, const Vector2 &to, float t);
    Color LerpValue(const Color &from, const Color &to, float t);

    class ITween {
    public:
        virtual ~ITween() = default;
        virtual void update(float deltaTime) = 0;
        virtual bool isFinished() const = 0;
        virtual bool isPaused() const = 0;
        virtual float getProgress() const = 0;
        virtual void pause() = 0;
        virtual void resume() = 0;
        virtual void stop() = 0;
        virtual void restart() = 0;
    };

    template <typename T>
    class Tween : public ITween {
    public:
        using Callback = std::function<void(const T &)>;

        Tween(T from, T to, float duration, Callback onUpdate = nullptr,
              Easing easing = Easing::Linear, bool loop = false, bool yoyo = false)
            : from_(std::move(from)),
              to_(std::move(to)),
              value_(from_),
              duration_(duration > 0.0f ? duration : 0.0f),
              onUpdate_(std::move(onUpdate)),
              easing_(easing),
              loop_(loop),
              yoyo_(yoyo) {}

        Tween &setDelay(float delay) {
            delay_ = delay > 0.0f ? delay : 0.0f;
            delayRemaining_ = delay_;
            return *this;
        }

        Tween &setOnComplete(std::function<void()> callback) {
            onComplete_ = std::move(callback);
            return *this;
        }

        Tween &setLoop(bool loop, bool yoyo = false) {
            loop_ = loop;
            yoyo_ = yoyo;
            return *this;
        }

        void update(float deltaTime) override {
            if (finished_ || stopped_ || paused_ || !(deltaTime > 0.0f))
                return;
            if (delayRemaining_ > 0.0f) {
                if (deltaTime <= delayRemaining_) {
                    delayRemaining_ -= deltaTime;
                    return;
                }
                deltaTime -= delayRemaining_;
                delayRemaining_ = 0.0f;
            }

            elapsed_ += deltaTime;
            float t = 0.0f;
            bool completed = false;
            if (loop_) {
                if (duration_ <= 0.0f) {
                    t = 1.0f;
                } else {
                    const float cycles = elapsed_ / duration_;
                    t = std::fmod(elapsed_, duration_) / duration_;
                    if (yoyo_ && (static_cast<long long>(cycles) & 1LL) != 0)
                        t = 1.0f - t;
                }
            } else if (duration_ <= 0.0f || elapsed_ >= duration_) {
                t = 1.0f;
                completed = true;
            } else {
                t = elapsed_ / duration_;
            }

            progress_ = t;
            const float eased = ApplyEasing(easing_, t);
            value_ = LerpValue(from_, to_, eased);
            if (onUpdate_)
                onUpdate_(value_);

            if (completed) {
                finished_ = true;
                if (onComplete_) {
                    auto callback = std::move(onComplete_);
                    callback();
                }
            }
        }

        bool isFinished() const override { return finished_ || stopped_; }
        bool isPaused() const override { return paused_; }
        float getProgress() const override { return progress_; }
        void pause() override { paused_ = true; }
        void resume() override { paused_ = false; }
        void stop() override {
            stopped_ = true;
            finished_ = true;
        }
        void restart() override {
            elapsed_ = 0.0f;
            delayRemaining_ = delay_;
            progress_ = 0.0f;
            value_ = from_;
            finished_ = false;
            stopped_ = false;
            paused_ = false;
        }

        const T &getValue() const { return value_; }
        float getDuration() const { return duration_; }
        float getElapsed() const { return elapsed_; }
        bool isLooping() const { return loop_; }

    private:
        T from_;
        T to_;
        T value_;
        float duration_ = 0.0f;
        float elapsed_ = 0.0f;
        float delay_ = 0.0f;
        float delayRemaining_ = 0.0f;
        float progress_ = 0.0f;
        Callback onUpdate_;
        std::function<void()> onComplete_;
        Easing easing_ = Easing::Linear;
        bool loop_ = false;
        bool yoyo_ = false;
        bool paused_ = false;
        bool finished_ = false;
        bool stopped_ = false;
    };

    class TweenManager {
    public:
        template <typename T>
        int add(std::shared_ptr<Tween<T>> tween) {
            if (!tween)
                return 0;
            const int id = nextId_++;
            entries_.push_back({id, std::move(tween)});
            return id;
        }

        template <typename T>
        int add(Tween<T> tween) {
            return add(std::make_shared<Tween<T>>(std::move(tween)));
        }

        template <typename T>
        int to(const T &from, const T &to, float duration,
               std::function<void(const T &)> onUpdate,
               Easing easing = Easing::Linear, bool loop = false, bool yoyo = false) {
            return add(std::make_shared<Tween<T>>(from, to, duration, std::move(onUpdate),
                                                   easing, loop, yoyo));
        }

        bool cancel(int id);
        void clear();
        void update(float deltaTime);
        bool hasTween(int id) const;
        std::size_t getActiveCount() const { return entries_.size(); }

    private:
        struct Entry {
            int id = 0;
            std::shared_ptr<ITween> tween;
        };
        std::vector<Entry> entries_;
        int nextId_ = 1;
    };

} // namespace Feather2D

#endif // FEATHER2D_TWEEN_H

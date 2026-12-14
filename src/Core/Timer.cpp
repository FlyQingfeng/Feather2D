#include "Timer.h"

#include <cmath>

namespace Feather2D {

Timer::Timer(double duration, bool repeating)
    : duration_(duration > 0.0 ? duration : 0.0), repeating_(repeating) {}

void Timer::start(double duration, bool repeating) {
    duration_ = duration > 0.0 ? duration : 0.0;
    repeating_ = repeating;
    elapsed_ = 0.0;
    running_ = duration_ > 0.0;
}

void Timer::restart() {
    elapsed_ = 0.0;
    running_ = duration_ > 0.0;
}

void Timer::stop() {
    running_ = false;
}

void Timer::reset() {
    elapsed_ = 0.0;
    running_ = false;
}

bool Timer::update(double deltaTime) {
    if (!running_ || duration_ <= 0.0)
        return false;
    if (deltaTime < 0.0)
        deltaTime = 0.0;
    elapsed_ += deltaTime;
    if (elapsed_ + duration_ * 1e-9 < duration_)
        return false;
    if (repeating_) {
        elapsed_ = std::fmod(elapsed_, duration_);
        if (elapsed_ < 0.0)
            elapsed_ = 0.0;
    } else {
        elapsed_ = duration_;
        running_ = false;
    }
    return true;
}

double Timer::getRemaining() const {
    if (duration_ <= 0.0)
        return 0.0;
    const double remaining = duration_ - elapsed_;
    return remaining > 0.0 ? remaining : 0.0;
}

} // namespace Feather2D

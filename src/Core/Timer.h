//
// Lightweight countdown / repeating timer.
//

#ifndef FEATHER2D_TIMER_H
#define FEATHER2D_TIMER_H

namespace Feather2D {

    class Timer {
    public:
        explicit Timer(double duration = 0.0, bool repeating = false);

        void start(double duration, bool repeating = false);
        void restart();
        void stop();
        void reset();

        // Advances the timer and returns true when it reaches its duration.
        // A repeating timer wraps around, keeping the remainder of the frame delta.
        bool update(double deltaTime);

        bool isRunning() const { return running_; }
        bool isRepeating() const { return repeating_; }
        void setRepeating(bool repeating) { repeating_ = repeating; }

        double getDuration() const { return duration_; }
        double getElapsed() const { return elapsed_; }
        double getRemaining() const;

    private:
        double duration_ = 0.0;
        double elapsed_ = 0.0;
        bool running_ = false;
        bool repeating_ = false;
    };

} // namespace Feather2D

#endif // FEATHER2D_TIMER_H

//
// Fixed timestep accumulator: decouples render frame rate from fixed physics ticks.
//

#ifndef FEATHER2D_FIXEDTIMESTEP_H
#define FEATHER2D_FIXEDTIMESTEP_H

#include <algorithm>
#include <cmath>

namespace Feather2D {

    class FixedTimestep {
    public:
        explicit FixedTimestep(double fixedDelta = 1.0 / 120.0, int maxStepsPerFrame = 8,
                               double maxFrameDelta = 0.25)
            : fixedDelta_(fixedDelta > 0.0 ? fixedDelta : 1.0 / 120.0),
              maxStepsPerFrame_(maxStepsPerFrame > 0 ? maxStepsPerFrame : 1),
              maxFrameDelta_(maxFrameDelta > 0.0 ? maxFrameDelta : 0.25) {}

        void setFixedDelta(double fixedDelta) {
            if (fixedDelta > 0.0)
                fixedDelta_ = fixedDelta;
        }
        double getFixedDelta() const { return fixedDelta_; }

        void setMaxStepsPerFrame(int maxSteps) {
            if (maxSteps > 0)
                maxStepsPerFrame_ = maxSteps;
        }
        int getMaxStepsPerFrame() const { return maxStepsPerFrame_; }

        void setMaxFrameDelta(double maxFrameDelta) {
            if (maxFrameDelta > 0.0)
                maxFrameDelta_ = maxFrameDelta;
        }
        double getMaxFrameDelta() const { return maxFrameDelta_; }

        // Accumulates frame time and invokes step(fixedDelta) for each due tick.
        // Returns the number of ticks executed. Excess backlog beyond maxStepsPerFrame
        // is dropped so slow frames cannot spiral.
        template <typename StepFn>
        int advance(double frameDelta, StepFn &&step) {
            if (!(frameDelta > 0.0))
                frameDelta = 0.0;
            if (frameDelta > maxFrameDelta_)
                frameDelta = maxFrameDelta_;
            accumulator_ += frameDelta;

            int steps = 0;
            // Small epsilon absorbs binary floating-point drift for exact multiples.
            const double epsilon = fixedDelta_ * 1e-9;
            while (accumulator_ + epsilon >= fixedDelta_ && steps < maxStepsPerFrame_) {
                step(fixedDelta_);
                accumulator_ -= fixedDelta_;
                ++steps;
            }
            if (accumulator_ < 0.0)
                accumulator_ = 0.0;
            if (accumulator_ + epsilon >= fixedDelta_) {
                // Backlog exceeded the per-frame budget; discard whole ticks.
                accumulator_ = std::fmod(accumulator_, fixedDelta_);
                if (accumulator_ < 0.0)
                    accumulator_ = 0.0;
            }
            return steps;
        }

        // Fraction [0, 1) of the next tick already accumulated, for render interpolation.
        double getAlpha() const {
            if (fixedDelta_ <= 0.0)
                return 0.0;
            return std::clamp(accumulator_ / fixedDelta_, 0.0, 1.0);
        }

        double getAccumulator() const { return accumulator_; }

        void reset() { accumulator_ = 0.0; }

    private:
        double fixedDelta_;
        int maxStepsPerFrame_;
        double maxFrameDelta_;
        double accumulator_ = 0.0;
    };

} // namespace Feather2D

#endif // FEATHER2D_FIXEDTIMESTEP_H

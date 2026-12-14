//
// Generic finite state machine with enter/update/exit callbacks.
//

#ifndef FEATHER2D_STATEMACHINE_H
#define FEATHER2D_STATEMACHINE_H

#include <functional>
#include <optional>
#include <unordered_map>
#include <utility>

namespace Feather2D {

    template <typename StateId, typename Hash = std::hash<StateId>>
    class StateMachine {
    public:
        struct State {
            std::function<void()> onEnter;
            std::function<void(float)> onUpdate;
            std::function<void()> onExit;
        };

        bool addState(const StateId &id, std::function<void()> onEnter = nullptr,
                      std::function<void(float)> onUpdate = nullptr,
                      std::function<void()> onExit = nullptr) {
            states_[id] = {std::move(onEnter), std::move(onUpdate), std::move(onExit)};
            return true;
        }

        bool removeState(const StateId &id) {
            if (isInState(id))
                stop();
            return states_.erase(id) > 0;
        }

        bool hasState(const StateId &id) const {
            return states_.find(id) != states_.end();
        }

        // Starts the machine in the given state. If already running, the current
        // state is exited first; starting the current state again is a no-op.
        bool start(const StateId &id) {
            if (states_.find(id) == states_.end())
                return false;
            if (running_ && current_ && *current_ == id)
                return true;
            if (running_)
                stop();
            auto it = states_.find(id);
            if (it == states_.end())
                return false;
            current_ = id;
            running_ = true;
            auto onEnter = it->second.onEnter;
            if (onEnter)
                onEnter();
            return true;
        }

        bool changeState(const StateId &id) {
            if (!running_)
                return start(id);
            if (current_ && *current_ == id)
                return false;
            if (states_.find(id) == states_.end())
                return false;

            const StateId previous = *current_;
            auto prevIt = states_.find(previous);
            if (prevIt != states_.end()) {
                auto onExit = prevIt->second.onExit;
                if (onExit)
                    onExit();
            }

            auto nextIt = states_.find(id);
            if (nextIt == states_.end()) {
                running_ = false;
                current_.reset();
                return false;
            }
            current_ = id;
            running_ = true;
            auto onEnter = nextIt->second.onEnter;
            if (onEnter)
                onEnter();
            return true;
        }

        void update(float deltaTime) {
            if (!running_ || !current_)
                return;
            auto it = states_.find(*current_);
            if (it == states_.end())
                return;
            // Copy so the callback may change state or modify the map safely.
            auto onUpdate = it->second.onUpdate;
            if (onUpdate)
                onUpdate(deltaTime);
        }

        void stop() {
            if (!running_)
                return;
            const StateId previous = *current_;
            running_ = false;
            current_.reset();
            auto it = states_.find(previous);
            if (it != states_.end()) {
                auto onExit = it->second.onExit;
                if (onExit)
                    onExit();
            }
        }

        bool isRunning() const { return running_; }
        bool isInState(const StateId &id) const {
            return running_ && current_ && *current_ == id;
        }
        std::optional<StateId> getCurrentState() const {
            return running_ ? current_ : std::nullopt;
        }

    private:
        std::unordered_map<StateId, State, Hash> states_;
        std::optional<StateId> current_;
        bool running_ = false;
    };

} // namespace Feather2D

#endif // FEATHER2D_STATEMACHINE_H

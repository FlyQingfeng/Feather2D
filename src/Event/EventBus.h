//
// Type-safe publish/subscribe event bus.
//

#ifndef FEATHER2D_EVENTBUS_H
#define FEATHER2D_EVENTBUS_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Feather2D {

    class EventBus {
    public:
        using HandlerId = std::uint64_t;

        EventBus() = default;

        template <typename Event>
        HandlerId subscribe(std::function<void(const Event &)> handler) {
            const std::type_index type = typeid(Event);
            auto &entries = handlers_[type];
            const HandlerId id = nextId_++;
            entries.push_back({id, [h = std::move(handler)](const void *event) {
                                   h(*static_cast<const Event *>(event));
                               }});
            return id;
        }

        // Convenience aliases matching the rest of the engine's PascalCase API.
        template <typename Event>
        HandlerId Subscribe(std::function<void(const Event &)> handler) {
            return subscribe(std::move(handler));
        }

        template <typename Event>
        bool unsubscribe(HandlerId id) {
            return unsubscribeFrom(typeid(Event), id);
        }

        template <typename Event>
        bool Unsubscribe(HandlerId id) {
            return unsubscribe<Event>(id);
        }

        // Removes a handler without requiring the event type. Useful for RAII wrappers.
        bool unsubscribe(HandlerId id) {
            for (auto it = handlers_.begin(); it != handlers_.end(); ++it) {
                auto &entries = it->second;
                for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
                    if (entry->id == id) {
                        entries.erase(entry);
                        if (entries.empty())
                            handlers_.erase(it);
                        return true;
                    }
                }
            }
            return false;
        }

        bool Unsubscribe(HandlerId id) { return unsubscribe(id); }

        template <typename Event>
        void publish(const Event &event) const {
            const auto it = handlers_.find(typeid(Event));
            if (it == handlers_.end())
                return;
            // Copy so handlers may subscribe/unsubscribe while an event is dispatched.
            const auto entries = it->second;
            for (const auto &entry : entries)
                entry.fn(&event);
        }

        template <typename Event>
        void Publish(const Event &event) const {
            publish(event);
        }

        template <typename Event>
        std::size_t handlerCount() const {
            const auto it = handlers_.find(typeid(Event));
            return it == handlers_.end() ? 0 : it->second.size();
        }

        void clear() { handlers_.clear(); }

    private:
        struct Entry {
            HandlerId id;
            std::function<void(const void *)> fn;
        };

        bool unsubscribeFrom(const std::type_index &type, HandlerId id) {
            auto it = handlers_.find(type);
            if (it == handlers_.end())
                return false;
            auto &entries = it->second;
            for (auto entry = entries.begin(); entry != entries.end(); ++entry) {
                if (entry->id == id) {
                    entries.erase(entry);
                    if (entries.empty())
                        handlers_.erase(it);
                    return true;
                }
            }
            return false;
        }

        std::unordered_map<std::type_index, std::vector<Entry>> handlers_;
        HandlerId nextId_ = 1;
    };

} // namespace Feather2D

#endif // FEATHER2D_EVENTBUS_H

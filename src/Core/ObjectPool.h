//
// Generic object pool for reusable game objects.
//

#ifndef FEATHER2D_OBJECTPOOL_H
#define FEATHER2D_OBJECTPOOL_H

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace Feather2D {

    template <typename T>
    class ObjectPool {
    public:
        using Factory = std::function<std::unique_ptr<T>()>;
        using ResetFunc = std::function<void(T &)>;

        explicit ObjectPool(Factory factory = []() { return std::make_unique<T>(); },
                            std::size_t initialCapacity = 0, ResetFunc onRelease = nullptr)
            : factory_(std::move(factory)), onRelease_(std::move(onRelease)) {
            for (std::size_t i = 0; i < initialCapacity; ++i) {
                auto object = factory_();
                if (!object)
                    break;
                T *raw = object.get();
                objects_.push_back(std::move(object));
                available_.push_back(raw);
            }
        }

        T *acquire() {
            if (!available_.empty()) {
                T *object = available_.back();
                available_.pop_back();
                ++inUse_;
                return object;
            }
            auto object = factory_();
            if (!object)
                return nullptr;
            T *raw = object.get();
            objects_.push_back(std::move(object));
            ++inUse_;
            return raw;
        }

        bool release(T *object) {
            if (!object)
                return false;
            if (std::find(available_.begin(), available_.end(), object) != available_.end())
                return false; // already released
            const bool owned = std::any_of(objects_.begin(), objects_.end(),
                                           [object](const std::unique_ptr<T> &item) {
                                               return item.get() == object;
                                           });
            if (!owned)
                return false;
            if (onRelease_)
                onRelease_(*object);
            available_.push_back(object);
            if (inUse_ > 0)
                --inUse_;
            return true;
        }

        void clear() {
            available_.clear();
            objects_.clear();
            inUse_ = 0;
        }

        std::size_t getTotalCount() const { return objects_.size(); }
        std::size_t getInUseCount() const { return inUse_; }
        std::size_t getAvailableCount() const { return available_.size(); }

    private:
        Factory factory_;
        ResetFunc onRelease_;
        std::vector<std::unique_ptr<T>> objects_;
        std::vector<T *> available_;
        std::size_t inUse_ = 0;
    };

} // namespace Feather2D

#endif // FEATHER2D_OBJECTPOOL_H

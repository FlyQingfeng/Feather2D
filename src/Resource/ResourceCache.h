//
// Generic weak-referenced resource cache.
// Resources stay alive while any caller holds a shared_ptr and are released
// automatically (via the deleter attached by the factory) when the last handle drops.
//

#ifndef FEATHER2D_RESOURCECACHE_H
#define FEATHER2D_RESOURCECACHE_H

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace Feather2D {

    template <typename T, typename Key = std::string>
    class ResourceCache {
    public:
        using Ptr = std::shared_ptr<T>;
        using Factory = std::function<Ptr(const Key &)>;

        Ptr Get(const Key &key, const Factory &factory) {
            auto it = entries_.find(key);
            if (it != entries_.end()) {
                if (auto alive = it->second.lock()) {
                    ++hits_;
                    return alive;
                }
                entries_.erase(it);
            }
            ++misses_;
            Ptr created = factory(key);
            if (!created)
                return nullptr;
            entries_[key] = created;
            return created;
        }

        // Returns the live resource for key without invoking the factory.
        Ptr Find(const Key &key) {
            auto it = entries_.find(key);
            if (it == entries_.end())
                return nullptr;
            auto alive = it->second.lock();
            if (!alive) {
                entries_.erase(it);
                return nullptr;
            }
            return alive;
        }

        // Inserts/replaces a cache entry directly (used by in-place reload).
        void Put(const Key &key, const Ptr &value) {
            if (value)
                entries_[key] = value;
            else
                entries_.erase(key);
        }

        // Drops expired entries from the lookup table (resources themselves are
        // already freed once no shared_ptr references them).
        void Prune() {
            for (auto it = entries_.begin(); it != entries_.end();) {
                if (it->second.expired())
                    it = entries_.erase(it);
                else
                    ++it;
            }
        }

        void Clear() { entries_.clear(); }

        void ResetStats() {
            hits_ = 0;
            misses_ = 0;
        }

        std::size_t EntryCount() const { return entries_.size(); }
        std::size_t HitCount() const { return hits_; }
        std::size_t MissCount() const { return misses_; }

    private:
        std::unordered_map<Key, std::weak_ptr<T>> entries_;
        std::size_t hits_ = 0;
        std::size_t misses_ = 0;
    };

} // namespace Feather2D

#endif // FEATHER2D_RESOURCECACHE_H

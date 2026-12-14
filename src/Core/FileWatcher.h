//
// Polling-based file watcher for resource hot reload.
// Avoids platform-specific watcher APIs and is deterministic to test.
//

#ifndef FEATHER2D_FILEWATCHER_H
#define FEATHER2D_FILEWATCHER_H

#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Feather2D {

    class FileWatcher {
    public:
        using Callback = std::function<void(const std::string &)>;

        explicit FileWatcher(Callback callback = nullptr) : callback_(std::move(callback)) {}

        void setCallback(Callback callback) { callback_ = std::move(callback); }

        // Watches a path (file may or may not exist yet). Watching an already
        // watched path keeps its existing baseline.
        void watch(const std::string &path);
        void unwatch(const std::string &path);
        bool isWatching(const std::string &path) const;
        void clear();
        std::size_t getWatchCount() const { return entries_.size(); }

        // Compares each watched path's existence and last-write time with the
        // previous snapshot. Returns changed paths and invokes the callback.
        std::vector<std::string> poll();

        static std::string NormalizePath(const std::string &path);

    private:
        struct Entry {
            std::filesystem::file_time_type writeTime{};
            bool exists = false;
        };
        static Entry readState(const std::string &path);

        std::map<std::string, Entry> entries_;
        Callback callback_;
    };

} // namespace Feather2D

#endif // FEATHER2D_FILEWATCHER_H

#include "FileWatcher.h"
#include "Utils/FileUtils.h"

namespace Feather2D {

std::string FileWatcher::NormalizePath(const std::string &path) {
    return FileUtils::ToPath(path).lexically_normal().generic_string();
}

FileWatcher::Entry FileWatcher::readState(const std::string &path) {
    Entry entry;
    std::error_code ec;
    const auto fsPath = FileUtils::ToPath(path);
    entry.exists = std::filesystem::exists(fsPath, ec);
    if (ec)
        entry.exists = false;
    if (entry.exists) {
        entry.writeTime = std::filesystem::last_write_time(fsPath, ec);
        if (ec) {
            entry.exists = false;
            entry.writeTime = {};
        }
    }
    return entry;
}

void FileWatcher::watch(const std::string &path) {
    if (path.empty())
        return;
    const std::string key = NormalizePath(path);
    if (entries_.find(key) != entries_.end())
        return;
    entries_[key] = readState(key);
}

void FileWatcher::unwatch(const std::string &path) {
    entries_.erase(NormalizePath(path));
}

bool FileWatcher::isWatching(const std::string &path) const {
    return entries_.find(NormalizePath(path)) != entries_.end();
}

void FileWatcher::clear() {
    entries_.clear();
}

std::vector<std::string> FileWatcher::poll() {
    std::vector<std::string> changed;
    std::vector<std::string> keys;
    keys.reserve(entries_.size());
    for (const auto &entry : entries_)
        keys.push_back(entry.first);

    for (const auto &key : keys) {
        auto it = entries_.find(key);
        if (it == entries_.end())
            continue;
        Entry current = readState(key);
        if (current.exists == it->second.exists && current.writeTime == it->second.writeTime)
            continue;
        it->second = current;
        changed.push_back(key);
        if (callback_)
            callback_(key);
    }
    return changed;
}

} // namespace Feather2D

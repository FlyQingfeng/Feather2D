#include "Animator.h"

#include <cmath>

namespace Feather2D {

void Animator::addClip(const AnimationClip &clip) {
    clips_[clip.getName()] = clip;
}

void Animator::addClip(AnimationClip &&clip) {
    const std::string name = clip.getName();
    clips_[name] = std::move(clip);
}

bool Animator::addClip(const std::string &name, const AnimationClip &clip) {
    if (name.empty())
        return false;
    AnimationClip copy = clip;
    copy.setName(name);
    clips_[name] = std::move(copy);
    return true;
}

bool Animator::removeClip(const std::string &name) {
    auto it = clips_.find(name);
    if (it == clips_.end())
        return false;
    clips_.erase(it);
    if (currentClip_ == name) {
        currentClip_.clear();
        playing_ = false;
        time_ = 0.0;
        lastFrame_ = -1;
    }
    return true;
}

bool Animator::hasClip(const std::string &name) const {
    return clips_.find(name) != clips_.end();
}

const AnimationClip *Animator::getClip(const std::string &name) const {
    auto it = clips_.find(name);
    return it == clips_.end() ? nullptr : &it->second;
}

bool Animator::loadClipsFromJSON(const std::string &path) {
    std::unordered_map<std::string, AnimationClip> loaded;
    if (!LoadAnimationClipsJSON(path, loaded))
        return false;
    for (auto &entry : loaded)
        clips_[entry.first] = std::move(entry.second);
    return true;
}

bool Animator::loadFromJSON(const cJSON *json) {
    if (!cJSON_IsObject(json))
        return false;
    bool ok = true;

    const cJSON *clipsFile = cJSON_GetObjectItem(json, "clipsFile");
    if (cJSON_IsString(clipsFile) && clipsFile->valuestring && *clipsFile->valuestring) {
        if (!loadClipsFromJSON(clipsFile->valuestring))
            ok = false;
    }

    const cJSON *clipsJson = cJSON_GetObjectItem(json, "clips");
    if (cJSON_IsObject(clipsJson)) {
        const cJSON *clipJson = nullptr;
        cJSON_ArrayForEach(clipJson, clipsJson) {
            if (!clipJson->string || !cJSON_IsObject(clipJson)) {
                ok = false;
                continue;
            }
            AnimationClip clip;
            clip.setName(clipJson->string);
            if (clip.loadFromJSON(clipJson))
                clips_[clipJson->string] = std::move(clip);
            else
                ok = false;
        }
    }

    const cJSON *speedJson = cJSON_GetObjectItem(json, "speed");
    if (cJSON_IsNumber(speedJson))
        speed_ = static_cast<float>(speedJson->valuedouble);

    const cJSON *playJson = cJSON_GetObjectItem(json, "play");
    if (cJSON_IsString(playJson) && playJson->valuestring && *playJson->valuestring) {
        if (!play(playJson->valuestring))
            ok = false;
    } else {
        const cJSON *clipJson = cJSON_GetObjectItem(json, "clip");
        if (cJSON_IsString(clipJson) && clipJson->valuestring && *clipJson->valuestring) {
            if (play(clipJson->valuestring)) {
                const cJSON *playingJson = cJSON_GetObjectItem(json, "playing");
                if (cJSON_IsBool(playingJson) && !cJSON_IsTrue(playingJson))
                    pause();
            } else {
                ok = false;
            }
        }
    }
    return ok;
}

cJSON *Animator::saveToJSON() const {
    cJSON *json = cJSON_CreateObject();
    cJSON_AddNumberToObject(json, "speed", speed_);
    if (!currentClip_.empty()) {
        cJSON_AddStringToObject(json, "clip", currentClip_.c_str());
        cJSON_AddBoolToObject(json, "playing", playing_);
    }
    cJSON *clipsJson = cJSON_CreateObject();
    for (const auto &entry : clips_) {
        cJSON_AddItemToObject(clipsJson, entry.first.c_str(), entry.second.saveToJSON());
    }
    cJSON_AddItemToObject(json, "clips", clipsJson);
    return json;
}

bool Animator::play(const std::string &name, bool restart) {
    auto existing = clips_.find(name);
    if (existing == clips_.end())
        return false;
    if (!restart && currentClip_ == name) {
        const AnimationClip &clip = existing->second;
        // Replaying a finished one-shot clip starts it over automatically.
        if (!clip.isLooping() && !clip.empty() &&
            time_ + 1e-9 >= static_cast<double>(clip.getDuration())) {
            time_ = 0.0;
            lastFrame_ = -1;
        }
        playing_ = true;
        return true;
    }
    currentClip_ = name;
    time_ = 0.0;
    lastFrame_ = -1;
    playing_ = true;
    return true;
}

void Animator::pause() {
    playing_ = false;
}

void Animator::resume() {
    if (!currentClip_.empty() && clips_.find(currentClip_) != clips_.end())
        playing_ = true;
}

void Animator::stop() {
    playing_ = false;
    time_ = 0.0;
    lastFrame_ = -1;
}

void Animator::update(float deltaTime) {
    if (!playing_ || currentClip_.empty())
        return;
    auto it = clips_.find(currentClip_);
    if (it == clips_.end() || it->second.empty()) {
        playing_ = false;
        return;
    }
    const AnimationClip &clip = it->second;

    time_ += static_cast<double>(deltaTime) * static_cast<double>(speed_);
    if (time_ < 0.0)
        time_ = 0.0;

    const double duration = static_cast<double>(clip.getDuration());
    if (duration > 0.0) {
        if (clip.isLooping()) {
            time_ = std::fmod(time_, duration);
            if (time_ < 0.0)
                time_ += duration;
        } else if (time_ >= duration) {
            time_ = duration;
            playing_ = false;
        }
    }

    const int frame = clip.getFrameIndexAt(time_);
    if (frame != lastFrame_) {
        lastFrame_ = frame;
        if (frameChanged_)
            frameChanged_(frame);
    }
}

bool Animator::isFinished() const {
    if (playing_ || currentClip_.empty())
        return false;
    auto it = clips_.find(currentClip_);
    if (it == clips_.end() || it->second.isLooping() || it->second.empty())
        return false;
    return time_ + 1e-9 >= static_cast<double>(it->second.getDuration());
}

const AnimationClip *Animator::getCurrentClip() const {
    auto it = clips_.find(currentClip_);
    return it == clips_.end() ? nullptr : &it->second;
}

int Animator::getCurrentFrameIndex() const {
    const AnimationClip *clip = getCurrentClip();
    if (!clip || clip->empty())
        return -1;
    return clip->getFrameIndexAt(time_);
}

Rectangle Animator::getCurrentFrameRect() const {
    const AnimationClip *clip = getCurrentClip();
    if (!clip || clip->empty())
        return {0, 0, 0, 0};
    const int index = clip->getFrameIndexAt(time_);
    if (index < 0 || index >= static_cast<int>(clip->getFrameCount()))
        return {0, 0, 0, 0};
    return clip->getFrames()[static_cast<std::size_t>(index)].source;
}

} // namespace Feather2D

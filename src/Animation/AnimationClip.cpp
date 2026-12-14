#include "AnimationClip.h"

#include <algorithm>
#include <cmath>

#include "Utils/FileUtils.h"

namespace Feather2D {

namespace {
float numberField(const cJSON *object, const char *key, float fallback) {
    const cJSON *item = cJSON_GetObjectItem(object, key);
    return cJSON_IsNumber(item) ? static_cast<float>(item->valuedouble) : fallback;
}
} // namespace

AnimationClip::AnimationClip(std::string name, bool looping, float defaultFrameDuration)
    : name_(std::move(name)),
      looping_(looping),
      defaultFrameDuration_(defaultFrameDuration > 0.0f ? defaultFrameDuration : 0.1f) {}

void AnimationClip::setDefaultFrameDuration(float duration) {
    if (duration > 0.0f)
        defaultFrameDuration_ = duration;
}

void AnimationClip::addFrame(Rectangle source, float duration) {
    if (!(duration > 0.0f))
        duration = defaultFrameDuration_;
    frames_.push_back({source, duration});
    totalDuration_ += duration;
}

void AnimationClip::clearFrames() {
    frames_.clear();
    totalDuration_ = 0.0f;
}

void AnimationClip::recalcDuration() {
    totalDuration_ = 0.0f;
    for (const auto &frame : frames_)
        totalDuration_ += frame.duration;
}

bool AnimationClip::loadFromJSON(const cJSON *json) {
    if (!cJSON_IsObject(json))
        return false;

    const cJSON *loop = cJSON_GetObjectItem(json, "loop");
    if (cJSON_IsBool(loop))
        looping_ = cJSON_IsTrue(loop);

    const cJSON *frameDuration = cJSON_GetObjectItem(json, "frameDuration");
    if (cJSON_IsNumber(frameDuration) && frameDuration->valuedouble > 0.0)
        defaultFrameDuration_ = static_cast<float>(frameDuration->valuedouble);

    const cJSON *frames = cJSON_GetObjectItem(json, "frames");
    if (!cJSON_IsArray(frames))
        return false;

    std::vector<AnimationFrame> parsed;
    float total = 0.0f;
    const cJSON *item = nullptr;
    cJSON_ArrayForEach(item, frames) {
        if (!cJSON_IsObject(item))
            return false;
        const cJSON *w = cJSON_GetObjectItem(item, "width");
        const cJSON *h = cJSON_GetObjectItem(item, "height");
        if (!cJSON_IsNumber(w) || !cJSON_IsNumber(h) || w->valuedouble <= 0 || h->valuedouble <= 0)
            return false;
        AnimationFrame frame;
        frame.source = {numberField(item, "x", 0.0f), numberField(item, "y", 0.0f),
                        static_cast<float>(w->valuedouble), static_cast<float>(h->valuedouble)};
        const cJSON *duration = cJSON_GetObjectItem(item, "duration");
        frame.duration = (cJSON_IsNumber(duration) && duration->valuedouble > 0.0)
                             ? static_cast<float>(duration->valuedouble)
                             : defaultFrameDuration_;
        total += frame.duration;
        parsed.push_back(frame);
    }
    if (parsed.empty())
        return false;

    frames_ = std::move(parsed);
    totalDuration_ = total;
    return true;
}

AnimationClip AnimationClip::fromJSON(const cJSON *json) {
    AnimationClip clip;
    clip.loadFromJSON(json);
    return clip;
}

cJSON *AnimationClip::saveToJSON() const {
    cJSON *json = cJSON_CreateObject();
    cJSON_AddBoolToObject(json, "loop", looping_);
    cJSON_AddNumberToObject(json, "frameDuration", defaultFrameDuration_);
    cJSON *framesJson = cJSON_CreateArray();
    for (const auto &frame : frames_) {
        cJSON *frameJson = cJSON_CreateObject();
        cJSON_AddNumberToObject(frameJson, "x", frame.source.x);
        cJSON_AddNumberToObject(frameJson, "y", frame.source.y);
        cJSON_AddNumberToObject(frameJson, "width", frame.source.width);
        cJSON_AddNumberToObject(frameJson, "height", frame.source.height);
        cJSON_AddNumberToObject(frameJson, "duration", frame.duration);
        cJSON_AddItemToArray(framesJson, frameJson);
    }
    cJSON_AddItemToObject(json, "frames", framesJson);
    return json;
}

int AnimationClip::getFrameIndexAt(double time) const {
    if (frames_.empty())
        return -1;
    if (frames_.size() == 1 || totalDuration_ <= 0.0f)
        return 0;

    const double eps = 1e-6;
    const double duration = static_cast<double>(totalDuration_);
    double t = time;
    if (looping_) {
        t = std::fmod(t, duration);
        if (t < 0.0)
            t += duration;
        if (t >= duration - eps)
            t = 0.0;
    } else {
        if (t <= 0.0)
            return 0;
        if (t >= duration - eps)
            return static_cast<int>(frames_.size()) - 1;
    }

    double accumulated = 0.0;
    for (std::size_t i = 0; i < frames_.size(); ++i) {
        accumulated += static_cast<double>(frames_[i].duration);
        if (t < accumulated - eps)
            return static_cast<int>(i);
    }
    return static_cast<int>(frames_.size()) - 1;
}

bool LoadAnimationClipsJSON(const std::string &path,
                            std::unordered_map<std::string, AnimationClip> &out) {
    cJSON *root = FileUtils::LoadJSON(path);
    if (!root)
        return false;
    const cJSON *animations = cJSON_GetObjectItem(root, "animations");
    if (!cJSON_IsObject(animations)) {
        cJSON_Delete(root);
        return false;
    }

    bool ok = true;
    std::unordered_map<std::string, AnimationClip> loaded;
    const cJSON *item = nullptr;
    cJSON_ArrayForEach(item, animations) {
        if (!item->string || !cJSON_IsObject(item)) {
            ok = false;
            continue;
        }
        AnimationClip clip;
        clip.setName(item->string);
        if (!clip.loadFromJSON(item)) {
            ok = false;
            continue;
        }
        loaded[item->string] = std::move(clip);
    }
    cJSON_Delete(root);
    if (!ok)
        return false;
    for (auto &entry : loaded)
        out[entry.first] = std::move(entry.second);
    return true;
}

} // namespace Feather2D

//
// Frame-based 2D animation clip with per-frame durations and JSON loading.
//

#ifndef FEATHER2D_ANIMATIONCLIP_H
#define FEATHER2D_ANIMATIONCLIP_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "FeatherTypes.h"
#include "cJSON.h"

namespace Feather2D {

    struct AnimationFrame {
        Rectangle source{0, 0, 0, 0};
        float duration = 0.1f;
    };

    class AnimationClip {
    public:
        AnimationClip() = default;
        explicit AnimationClip(std::string name, bool looping = true, float defaultFrameDuration = 0.1f);

        const std::string &getName() const { return name_; }
        void setName(std::string name) { name_ = std::move(name); }

        bool isLooping() const { return looping_; }
        void setLooping(bool looping) { looping_ = looping; }

        float getDefaultFrameDuration() const { return defaultFrameDuration_; }
        void setDefaultFrameDuration(float duration);

        // Adds a frame. duration <= 0 uses defaultFrameDuration_.
        void addFrame(Rectangle source, float duration = -1.0f);
        void clearFrames();

        const std::vector<AnimationFrame> &getFrames() const { return frames_; }
        std::size_t getFrameCount() const { return frames_.size(); }
        bool empty() const { return frames_.empty(); }
        float getDuration() const { return totalDuration_; }

        // Returns the frame index at the given time. Looping clips wrap around;
        // one-shot clips clamp to the last frame.
        int getFrameIndexAt(double time) const;

        // JSON object: { "loop": true, "frameDuration": 0.1, "frames": [
        //   { "x": 0, "y": 0, "width": 16, "height": 16, "duration": 0.1 } ] }
        bool loadFromJSON(const cJSON *json);
        static AnimationClip fromJSON(const cJSON *json);
        // Returns a newly allocated cJSON* (caller owns with cJSON_Delete).
        cJSON *saveToJSON() const;

    private:
        void recalcDuration();

        std::string name_;
        bool looping_ = true;
        float defaultFrameDuration_ = 0.1f;
        std::vector<AnimationFrame> frames_;
        float totalDuration_ = 0.0f;
    };

    // Loads a JSON file: { "animations": { "idle": { ...clip... }, ... } }.
    // Clips are added/overwritten in `out`; returns false on file/format errors.
    bool LoadAnimationClipsJSON(const std::string &path,
                                std::unordered_map<std::string, AnimationClip> &out);

} // namespace Feather2D

#endif // FEATHER2D_ANIMATIONCLIP_H

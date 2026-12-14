//
// Sprite frame animator component.
//

#ifndef FEATHER2D_ANIMATOR_H
#define FEATHER2D_ANIMATOR_H

#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>

#include "Component/Component.h"
#include "Animation/AnimationClip.h"

namespace Feather2D {

    class Animator : public Component {
        DECLARE_COMPONENT_CLASS(Animator)
    public:
        Animator() = default;

        void update(float deltaTime) override;

        // JSON schema:
        // { "clipsFile": "...", "clips": { "idle": { ...clip... } },
        //   "speed": 1.0, "play": "idle" }
        // Serialized clips also use "clip" + "playing" to restore state.
        bool loadFromJSON(const cJSON *json) override;
        cJSON *saveToJSON() const override;

        void addClip(const AnimationClip &clip);
        void addClip(AnimationClip &&clip);
        bool addClip(const std::string &name, const AnimationClip &clip);
        bool removeClip(const std::string &name);
        bool hasClip(const std::string &name) const;
        const AnimationClip *getClip(const std::string &name) const;
        std::size_t getClipCount() const { return clips_.size(); }
        bool loadClipsFromJSON(const std::string &path);

        // Plays a clip. If restart is false and the clip is already selected,
        // playback resumes from the current time.
        bool play(const std::string &name, bool restart = false);
        void pause();
        void resume();
        void stop();
        void setSpeed(float speed) { speed_ = speed; }
        float getSpeed() const { return speed_; }

        bool isPlaying() const { return playing_; }
        bool isFinished() const;
        const std::string &getCurrentClipName() const { return currentClip_; }
        const AnimationClip *getCurrentClip() const;
        int getCurrentFrameIndex() const;
        Rectangle getCurrentFrameRect() const;
        double getCurrentTime() const { return time_; }

        // Invoked when the visible frame index changes.
        void setFrameChangedCallback(std::function<void(int)> callback) {
            frameChanged_ = std::move(callback);
        }

    private:
        std::unordered_map<std::string, AnimationClip> clips_;
        std::string currentClip_;
        double time_ = 0.0;
        int lastFrame_ = -1;
        float speed_ = 1.0f;
        bool playing_ = false;
        std::function<void(int)> frameChanged_;
    };

} // namespace Feather2D

#endif // FEATHER2D_ANIMATOR_H

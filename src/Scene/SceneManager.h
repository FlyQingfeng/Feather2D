//
// Scene stack manager with deferred (update-safe) scene transitions.
//

#ifndef FEATHER2D_SCENEMANAGER_H
#define FEATHER2D_SCENEMANAGER_H

#include <cstddef>
#include <deque>
#include <functional>
#include <vector>

#include "DefType.h"
#include "Scene/SceneBase.h"

namespace Feather2D {

    class SceneManager {
    public:
        using ScenePtr = Ref<SceneBase>;
        using SceneFactory = std::function<ScenePtr()>;

        SceneManager() = default;
        ~SceneManager();

        SceneManager(const SceneManager &) = delete;
        SceneManager &operator=(const SceneManager &) = delete;

        static SceneManager &Instance();

        // Requests are queued and applied in order on ApplyPending() or at the
        // start of Update(), so calling them from inside a scene is safe.
        void PushScene(ScenePtr scene);
        void PushScene(SceneFactory factory);

        template <typename T, typename... Args>
        void PushScene(Args &&...args) {
            PushScene(std::make_shared<T>(std::forward<Args>(args)...));
        }

        void PopScene();
        void ReplaceScene(ScenePtr scene);
        void ReplaceScene(SceneFactory factory);
        void ClearScenes();

        void ApplyPending();
        bool HasPendingChanges() const { return !pending_.empty(); }

        // Applies pending transitions, then updates the top scene.
        void Update(double deltaTime);
        // Renders scenes from bottom to top so overlays draw above lower scenes.
        void Render();

        ScenePtr GetCurrentScene() const;
        ScenePtr GetScene(std::size_t index) const;
        std::size_t GetSceneCount() const { return scenes_.size(); }
        bool IsEmpty() const { return scenes_.empty(); }

    private:
        enum class PendingType { Push, Pop, Replace, Clear };
        struct PendingOp {
            PendingType type;
            ScenePtr scene;
            SceneFactory factory;
        };

        void destroyTop();
        void destroyAll();
        void applyPush(ScenePtr scene);
        void applyReplace(ScenePtr scene);

        std::vector<ScenePtr> scenes_;
        std::deque<PendingOp> pending_;
    };

} // namespace Feather2D

#endif // FEATHER2D_SCENEMANAGER_H

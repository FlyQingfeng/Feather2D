//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_SCENEBASE_H
#define SUPERMARIOPROJECT_SCENEBASE_H
#include <cassert>
#include <map>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "DefType.h"
#include "FeatherTypes.h"
#include "Actor/ClassFactory.h"


namespace Feather2D {
    class GameObject;
    class Actor;

    class SceneBase {
    public:

        template<typename T = GameObject, typename... Args, std::enable_if_t<std::is_base_of_v<GameObject, T>, int> = 0>
        Ref<T> createGameObject(const std::string& name, Args&&... args) {
            static_assert(std::is_base_of_v<GameObject, T>, "T 必须继承自 GameObject ");
            //如果已经有该名字的物体
            if (name.empty() || gamObjects_.find(name) != gamObjects_.end()) {
                return nullptr;
            }
            auto obj = Ref<T>(new T(std::forward<Args>(args)...));
            obj->setName(name);
            if (!obj->init()) {
                obj->destroy();
                return nullptr;
            }
            gamObjects_[name] = obj;
            registerTypeCount(T::getStaticTypeName());
            return obj;
        }
        Ref<GameObject> createGameObjectByType(const std::string& type_name);
        Ref<GameObject> createGameObjectByType(const std::string& type_name, const std::string& name);

        bool destroyGameObject(const std::string& name);
        bool destroyGameObject(Ref<GameObject> obj);

        SceneBase();
        virtual bool init();
        // 默认实现会更新所有激活对象，并移除对象在 update 中调用 destroy()/markForDestroy() 标记的对象。
        virtual void update(double deltaTime);
        // 默认实现会渲染所有激活对象。
        virtual void render();
        virtual void destroy();
        virtual ~SceneBase();

        int getGameObjectNum();
        int getGameObjectNum(const std::string& type_name);
        Ref<GameObject> findGameObject(const std::string& name) const;
        template<typename T>
        Ref<T> findGameObjectAs(const std::string& name) const {
            return std::dynamic_pointer_cast<T>(findGameObject(name));
        }
        const std::unordered_map<std::string, Ref<GameObject>>& getGameObjects() const {
            return gamObjects_;
        }

        Camera2D& getCamera() { return camera_; }
        const Camera2D& getCamera() const { return camera_; }
        void setCamera(const Camera2D& camera) { camera_ = camera; }

    protected:
        std::unordered_map<std::string,int> gameObjectTypeNumMap_;
        std::unordered_map<std::string,Ref<Feather2D::GameObject>> gamObjects_;

        Camera2D camera_{{0, 0}, {0, 0}, 0.0f, 1.0f};
        Ref<Feather2D::Actor> player_;

        void registerTypeCount(std::string_view type_name);
        void unregisterTypeCount(std::string_view type_name);

    };

}

#endif //SUPERMARIOPROJECT_SCENEBASE_H

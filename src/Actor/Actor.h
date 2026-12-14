//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_ACTOR_H
#define SUPERMARIOPROJECT_ACTOR_H
#include "ClassFactory.h"
#include "GameObject.h"

namespace Engine {
    class Actor : public Engine::GameObject{
        // DECLARE_GAMEOBJECT_CLASS(Actor);
        DECLARE_GAMEOBJECT_CLASS_AS(Actor,"Actor");

    public:
        // 显式声明继承基类的构造函数
        using Engine::GameObject::GameObject;


        bool init() override;

        void update(float deltaTime) override;

        void render() override;

        void destroy() override;


        ~Actor() override = default;
    private:


    protected:
        Texture2D texture_{};
    };

}


#endif //SUPERMARIOPROJECT_ACTOR_H
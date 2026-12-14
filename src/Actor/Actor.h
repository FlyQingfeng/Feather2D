//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_ACTOR_H
#define SUPERMARIOPROJECT_ACTOR_H
#include "ClassFactory.h"
#include "GameObject.h"

namespace Feather2D {
    class Actor : public Feather2D::GameObject{
        // DECLARE_GAMEOBJECT_CLASS(Actor);
        DECLARE_GAMEOBJECT_CLASS_AS(Actor,"Actor");

    public:
        // 显式声明继承基类的构造函数
        using Feather2D::GameObject::GameObject;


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
//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_UTIL_H
#define SUPERMARIOPROJECT_UTIL_H
#include <memory>

#include "Actor/GameObject.h"

namespace Feather2D {
    class Util {
    public:
        template<class T>
        static std::shared_ptr<T> GameObjectCast(Feather2D::GameObjectPtr gameObject) {
            static_assert(T::getStaticTypeName() != "GameObject", "T 不能是 GameObject ");
            if (!gameObject) {
                return nullptr;
            }
            // 类型检测
            if (gameObject->getTypeName() != T::getStaticTypeName()) {
                return nullptr;
            }
            return std::move(std::dynamic_pointer_cast<T>(gameObject));
        }

    };
}



#endif //SUPERMARIOPROJECT_UTIL_H
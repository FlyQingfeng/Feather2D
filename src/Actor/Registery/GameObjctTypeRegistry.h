//
// Created by Administrator on 2025/11/29.
//

#ifndef NEWCRAFT_TYPEREGISTRY_H
#define NEWCRAFT_TYPEREGISTRY_H
#include <string_view>
#include <cstdint>

namespace Feather2D::game_object {

using GameTypeId = uint32_t;
GameTypeId registerType(std::string_view name);
// 自动注册类型的自增id模板函数
template<typename T>
GameTypeId getGameObjectRegisteredTypeId() {
    static GameTypeId id = registerType(T::getStaticTypeName());
    return id;
}

}
#endif //NEWCRAFT_TYPEREGISTRY_H
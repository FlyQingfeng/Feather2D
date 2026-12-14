//
// C++26 reflection utilities based on <meta>.
// Requires GCC 16+ with -std=c++26 -freflection.
//

#ifndef FEATHER2D_REFLECTION_H
#define FEATHER2D_REFLECTION_H

#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "cJSON.h"

namespace Feather2D::Reflection {

    // Returns the reflected non-static data members as a static array.
    template <typename T>
    consteval auto memberInfos() {
        return std::define_static_array(
            std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()));
    }

    template <typename T>
    consteval std::size_t memberCount() {
        return std::meta::nonstatic_data_members_of(
                   ^^T, std::meta::access_context::current())
            .size();
    }

    template <typename T, std::size_t Index>
    consteval std::meta::info memberInfo() {
        return std::meta::nonstatic_data_members_of(
            ^^T, std::meta::access_context::current())[Index];
    }

    template <typename T, std::size_t Index>
    consteval std::string_view memberName() {
        return std::meta::identifier_of(memberInfo<T, Index>());
    }

    template <typename T>
    consteval bool hasMember(std::string_view name) {
        for (std::meta::info member :
             std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current())) {
            if (std::meta::identifier_of(member) == name)
                return true;
        }
        return false;
    }

    template <typename T, std::size_t Index>
    constexpr auto &getMember(T &object) {
        constexpr std::meta::info member = memberInfo<T, Index>();
        return object.[: member :];
    }

    template <typename T, std::size_t Index>
    constexpr const auto &getMember(const T &object) {
        constexpr std::meta::info member = memberInfo<T, Index>();
        return object.[: member :];
    }

    template <typename T, typename Func, std::size_t... Indices>
    constexpr void forEachMemberImpl(T &&object, Func &&func,
                                     std::index_sequence<Indices...>) {
        (func(memberName<std::remove_cvref_t<T>, Indices>(),
              getMember<std::remove_cvref_t<T>, Indices>(object)),
         ...);
    }

    // Invokes func(name, value) for each non-static data member.
    template <typename T, typename Func>
    constexpr void forEachMember(T &&object, Func &&func) {
        using Object = std::remove_cvref_t<T>;
        forEachMemberImpl(std::forward<T>(object), std::forward<Func>(func),
                          std::make_index_sequence<memberCount<Object>()>{});
    }

    namespace Detail {
        template <typename V>
        void writeField(cJSON *json, std::string_view name, const V &value) {
            using U = std::remove_cvref_t<V>;
            const std::string key(name);
            if constexpr (std::is_same_v<U, bool>) {
                cJSON_AddBoolToObject(json, key.c_str(), value);
            } else if constexpr (std::is_enum_v<U>) {
                cJSON_AddNumberToObject(
                    json, key.c_str(),
                    static_cast<double>(
                        static_cast<std::underlying_type_t<U>>(value)));
            } else if constexpr (std::is_integral_v<U>) {
                cJSON_AddNumberToObject(json, key.c_str(),
                                        static_cast<double>(value));
            } else if constexpr (std::is_floating_point_v<U>) {
                cJSON_AddNumberToObject(json, key.c_str(),
                                        static_cast<double>(value));
            } else if constexpr (std::is_same_v<U, std::string>) {
                cJSON_AddStringToObject(json, key.c_str(), value.c_str());
            } else {
                static_assert(!std::is_same_v<U, U>,
                              "Unsupported field type for reflection JSON serialization");
            }
        }

        template <typename V>
        bool readField(const cJSON *json, const std::string &key, V &value) {
            const cJSON *item = cJSON_GetObjectItem(json, key.c_str());
            if (!item)
                return true; // missing field keeps current value
            using U = std::remove_cvref_t<V>;
            if constexpr (std::is_same_v<U, bool>) {
                if (!cJSON_IsBool(item))
                    return false;
                value = cJSON_IsTrue(item);
            } else if constexpr (std::is_enum_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(
                    static_cast<std::underlying_type_t<U>>(item->valuedouble));
            } else if constexpr (std::is_integral_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(item->valuedouble);
            } else if constexpr (std::is_floating_point_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(item->valuedouble);
            } else if constexpr (std::is_same_v<U, std::string>) {
                if (!cJSON_IsString(item) || !item->valuestring)
                    return false;
                value = item->valuestring;
            } else {
                static_assert(!std::is_same_v<U, U>,
                              "Unsupported field type for reflection JSON deserialization");
            }
            return true;
        }
    } // namespace Detail

    // Serializes a reflected aggregate with primitive/string/enum fields to JSON.
    // Caller owns the returned cJSON* (release with cJSON_Delete).
    template <typename T>
    cJSON *toJSON(const T &object) {
        cJSON *json = cJSON_CreateObject();
        forEachMember(object, [json](std::string_view name, const auto &value) {
            Detail::writeField(json, name, value);
        });
        return json;
    }

    // Deserializes matching fields from a JSON object. Missing fields keep their
    // existing values; returns false if json is invalid or a present field has
    // an incompatible JSON type.
    template <typename T>
    bool fromJSON(T &object, const cJSON *json) {
        if (!cJSON_IsObject(json))
            return false;
        bool ok = true;
        forEachMember(object, [&](std::string_view name, auto &value) {
            if (!Detail::readField(json, std::string(name), value))
                ok = false;
        });
        return ok;
    }

} // namespace Feather2D::Reflection

#endif // FEATHER2D_REFLECTION_H

//
// C++26 reflection utilities based on <meta>.
// Requires GCC 16+ with -std=c++26 -freflection.
//

#ifndef FEATHER2D_REFLECTION_H
#define FEATHER2D_REFLECTION_H

#include <array>
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "cJSON.h"

namespace Feather2D::Reflection {

    // Structural annotation used to override a reflected field's JSON key.
    // Usage: [[= Feather2D::Reflection::FieldName("card_id")]] int id;
    struct FieldName {
        static constexpr std::size_t kCapacity = 64;
        std::array<char, kCapacity> data{};
        std::size_t length = 0;

        consteval FieldName() = default;
        consteval FieldName(const char *text) : data{}, length(0) {
            while (text && text[length] && length < kCapacity) {
                data[length] = text[length];
                ++length;
            }
        }
        consteval FieldName(std::string_view text) : data{}, length(0) {
            for (std::size_t i = 0; i < text.size() && i < kCapacity; ++i)
                data[length++] = text[i];
        }

        constexpr std::string_view view() const { return {data.data(), length}; }
    };

    // Structural annotation used to skip a field during JSON serialization.
    // Usage: [[= Feather2D::Reflection::Ignore{}]] int internalId;
    struct Ignore {};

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

    // Generic annotation queries.
    template <typename T, typename Annotation>
    consteval bool hasTypeAnnotation() {
        for (std::meta::info annotation : std::meta::annotations_of(^^T)) {
            if (std::meta::remove_cv(std::meta::type_of(annotation)) == ^^Annotation)
                return true;
        }
        return false;
    }

    template <typename T, typename Annotation>
    consteval Annotation getTypeAnnotation() {
        for (std::meta::info annotation : std::meta::annotations_of(^^T)) {
            if (std::meta::remove_cv(std::meta::type_of(annotation)) == ^^Annotation)
                return std::meta::extract<Annotation>(annotation);
        }
        return Annotation{};
    }

    template <typename T, std::size_t Index, typename Annotation>
    consteval bool hasMemberAnnotation() {
        for (std::meta::info annotation :
             std::meta::annotations_of(memberInfo<T, Index>())) {
            if (std::meta::remove_cv(std::meta::type_of(annotation)) == ^^Annotation)
                return true;
        }
        return false;
    }

    template <typename T, std::size_t Index, typename Annotation>
    consteval Annotation getMemberAnnotation() {
        for (std::meta::info annotation :
             std::meta::annotations_of(memberInfo<T, Index>())) {
            if (std::meta::remove_cv(std::meta::type_of(annotation)) == ^^Annotation)
                return std::meta::extract<Annotation>(annotation);
        }
        return Annotation{};
    }

    // Resolves the JSON key for a field: FieldName annotation if present,
    // otherwise the reflected member identifier.
    template <typename T, std::size_t Index>
    consteval FieldName jsonKey() {
        const FieldName custom = getMemberAnnotation<T, Index, FieldName>();
        if (custom.length > 0)
            return custom;
        return FieldName(std::meta::identifier_of(memberInfo<T, Index>()));
    }

    template <typename T, std::size_t Index>
    consteval bool isJsonIgnored() {
        return hasMemberAnnotation<T, Index, Ignore>();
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
        template <typename T>
        struct IsVector : std::false_type {};
        template <typename T, typename Allocator>
        struct IsVector<std::vector<T, Allocator>> : std::true_type {
            using value_type = T;
        };

        template <typename T>
        struct IsArray : std::false_type {};
        template <typename T, std::size_t N>
        struct IsArray<std::array<T, N>> : std::true_type {
            using value_type = T;
            static constexpr std::size_t size = N;
        };
    } // namespace Detail

    // Forward declarations for recursive nested struct serialization.
    template <typename T>
    cJSON *toJSON(const T &object);
    template <typename T>
    bool fromJSON(T &object, const cJSON *json);

    namespace Detail {
        template <typename V>
        cJSON *valueToJSON(const V &value) {
            using U = std::remove_cvref_t<V>;
            if constexpr (std::is_same_v<U, bool>) {
                return cJSON_CreateBool(value);
            } else if constexpr (std::is_enum_v<U>) {
                return cJSON_CreateNumber(static_cast<double>(
                    static_cast<std::underlying_type_t<U>>(value)));
            } else if constexpr (std::is_integral_v<U>) {
                return cJSON_CreateNumber(static_cast<double>(value));
            } else if constexpr (std::is_floating_point_v<U>) {
                return cJSON_CreateNumber(static_cast<double>(value));
            } else if constexpr (std::is_same_v<U, std::string>) {
                return cJSON_CreateString(value.c_str());
            } else if constexpr (IsVector<U>::value || IsArray<U>::value) {
                cJSON *array = cJSON_CreateArray();
                for (const auto &element : value)
                    cJSON_AddItemToArray(array, valueToJSON(element));
                return array;
            } else if constexpr (std::is_class_v<U>) {
                return toJSON(value);
            } else {
                static_assert(!std::is_same_v<U, U>,
                              "Unsupported field type for reflection JSON serialization");
            }
        }

        template <typename V>
        bool readValue(const cJSON *item, V &value) {
            using U = std::remove_cvref_t<V>;
            if (!item)
                return false;
            if constexpr (std::is_same_v<U, bool>) {
                if (!cJSON_IsBool(item))
                    return false;
                value = cJSON_IsTrue(item);
                return true;
            } else if constexpr (std::is_enum_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(
                    static_cast<std::underlying_type_t<U>>(item->valuedouble));
                return true;
            } else if constexpr (std::is_integral_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(item->valuedouble);
                return true;
            } else if constexpr (std::is_floating_point_v<U>) {
                if (!cJSON_IsNumber(item))
                    return false;
                value = static_cast<U>(item->valuedouble);
                return true;
            } else if constexpr (std::is_same_v<U, std::string>) {
                if (!cJSON_IsString(item) || !item->valuestring)
                    return false;
                value = item->valuestring;
                return true;
            } else if constexpr (IsVector<U>::value) {
                if (!cJSON_IsArray(item))
                    return false;
                U parsed;
                parsed.reserve(static_cast<std::size_t>(cJSON_GetArraySize(item)));
                const cJSON *element = nullptr;
                cJSON_ArrayForEach(element, item) {
                    typename U::value_type elementValue{};
                    if (!readValue(element, elementValue))
                        return false;
                    parsed.push_back(std::move(elementValue));
                }
                value = std::move(parsed);
                return true;
            } else if constexpr (IsArray<U>::value) {
                if (!cJSON_IsArray(item) ||
                    cJSON_GetArraySize(item) != static_cast<int>(IsArray<U>::size))
                    return false;
                U parsed{};
                int index = 0;
                const cJSON *element = nullptr;
                cJSON_ArrayForEach(element, item) {
                    if (!readValue(element, parsed[static_cast<std::size_t>(index)]))
                        return false;
                    ++index;
                }
                value = std::move(parsed);
                return true;
            } else if constexpr (std::is_class_v<U>) {
                return fromJSON(value, item);
            } else {
                static_assert(!std::is_same_v<U, U>,
                              "Unsupported field type for reflection JSON deserialization");
                return false;
            }
        }
    } // namespace Detail

    template <typename T, std::size_t Index>
    void writeMemberJSON(cJSON *json, const T &object) {
        if constexpr (!isJsonIgnored<T, Index>()) {
            constexpr FieldName key = jsonKey<T, Index>();
            const std::string keyString(key.view());
            cJSON_AddItemToObject(
                json, keyString.c_str(),
                Detail::valueToJSON(getMember<T, Index>(object)));
        }
    }

    template <typename T, std::size_t... Indices>
    void writeAllFieldsJSON(cJSON *json, const T &object,
                            std::index_sequence<Indices...>) {
        (writeMemberJSON<T, Indices>(json, object), ...);
    }

    // Serializes a reflected object recursively to JSON. Primitive/bool/enum/
    // std::string fields are supported, plus nested reflected structs,
    // std::vector<T> and std::array<T, N> of supported element types.
    // Annotations: FieldName("json_key") renames a field; Ignore skips it.
    // Caller owns the returned cJSON* (release with cJSON_Delete).
    template <typename T>
    cJSON *toJSON(const T &object) {
        cJSON *json = cJSON_CreateObject();
        writeAllFieldsJSON(json, object, std::make_index_sequence<memberCount<T>()>{});
        return json;
    }

    template <typename T, std::size_t Index>
    void readMemberJSON(const cJSON *json, T &object, bool &ok) {
        if constexpr (!isJsonIgnored<T, Index>()) {
            constexpr FieldName key = jsonKey<T, Index>();
            const std::string keyString(key.view());
            const cJSON *item = cJSON_GetObjectItem(json, keyString.c_str());
            if (!item)
                return; // missing field keeps current value
            if (!Detail::readValue(item, getMember<T, Index>(object)))
                ok = false;
        }
    }

    template <typename T, std::size_t... Indices>
    void readAllFieldsJSON(const cJSON *json, T &object, bool &ok,
                           std::index_sequence<Indices...>) {
        (readMemberJSON<T, Indices>(json, object, ok), ...);
    }

    // Deserializes matching fields (including nested structs, vectors, arrays
    // and annotation-renamed keys). Missing fields keep existing values;
    // ignored fields are left untouched; invalid field types return false.
    template <typename T>
    bool fromJSON(T &object, const cJSON *json) {
        if (!cJSON_IsObject(json))
            return false;
        bool ok = true;
        readAllFieldsJSON(json, object, ok, std::make_index_sequence<memberCount<T>()>{});
        return ok;
    }

} // namespace Feather2D::Reflection

#endif // FEATHER2D_REFLECTION_H

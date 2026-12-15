#ifndef FEATHER2D_GAMEOBJECT_H
#define FEATHER2D_GAMEOBJECT_H

#include <string>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>
#include "FeatherTypes.h"
#include "ClassFactory.h"
#include "Actor/Registery/GameObjctTypeRegistry.h"
#include "Component/Component.h"

namespace Feather2D {
    class SceneBase;

    class GameObject {
    public:

        friend class SceneBase;

        // ============ 类型信息 ============
        // 获取类型名
        virtual std::string_view getTypeName() const {
            return getStaticTypeName();
        }
        static constexpr std::string_view getStaticTypeName() {
            return "GameObject";
        }
        static unsigned int getTypeId() {
            return game_object::getGameObjectRegisteredTypeId<GameObject>();
        }

        // ============ 生命周期 ============
        virtual bool init();
        virtual void update(float deltaTime);
        virtual void render();
        virtual void destroy();

        virtual ~GameObject();

        // 禁止拷贝
        GameObject(const GameObject&) = delete;
        GameObject& operator=(const GameObject&) = delete;

        // ============  getter/setter ============
        const std::string& getName() const { return name_; }
        void setName(const std::string& name) { name_ = name; }

        Vector2 getPosition() const { return position_; }
        void setPosition(float x, float y) { position_ = {x, y}; }
        void setPosition(Vector2 pos) { position_ = pos; }

        Vector2 getSize() const { return size_; }
        void setSize(float width, float height) { size_ = {width, height}; }
        void setSize(Vector2 size) { size_ = size; }

        float getRotation() const { return rotation_; }
        void setRotation(float rotation) { rotation_ = rotation; }

        Color getColor() const { return color_; }
        void setColor(Color color) { color_ = color; }

        bool isActive() const { return active_; }
        void setActive(bool active) { active_ = active; }

        bool isMarkedForDestroy() const { return markedForDestroy_; }
        void markForDestroy() { markedForDestroy_ = true; }

        Vector2 getScale() const { return scale_; }
        void setScale(float sx, float sy) { scale_ = {sx, sy}; }
        void setScale(Vector2 scale) { scale_ = scale; }

        // ============ 变换 ============
        void translate(float dx, float dy);
        void scale(float sx, float sy);

        // ============ 碰撞 ============
        // Bounds are computed as size * scale so scaling is not baked into size
        // twice. Position is the top-left corner.
        virtual Rectangle getBounds() const;
        virtual bool checkCollision(const GameObject* other) const;

        // ============ 组件 ============
        template<typename T, typename... Args>
        T* addComponent(Args&&... args) {
            static_assert(std::is_base_of_v<Component, T>, "T 必须继承自 Component");
            auto component = std::make_shared<T>(std::forward<Args>(args)...);
            T* raw = component.get();
            component->owner_ = this;
            if (!component->init()) {
                component->owner_ = nullptr;
                return nullptr;
            }
            components_.push_back(std::move(component));
            return raw;
        }

        template<typename T>
        T* getComponent() const {
            for (const auto& component : components_) {
                if (auto* typed = dynamic_cast<T*>(component.get()))
                    return typed;
            }
            return nullptr;
        }

        template<typename T>
        std::vector<T*> getComponents() const {
            std::vector<T*> result;
            for (const auto& component : components_) {
                if (auto* typed = dynamic_cast<T*>(component.get()))
                    result.push_back(typed);
            }
            return result;
        }

        template<typename T>
        bool hasComponent() const {
            return getComponent<T>() != nullptr;
        }

        bool removeComponent(Component* component);

        template<typename T>
        bool removeComponent() {
            for (const auto& component : components_) {
                if (auto* typed = dynamic_cast<T*>(component.get()))
                    return removeComponent(typed);
            }
            return false;
        }

        // Adds a pre-constructed component (e.g. created by ComponentFactory).
        Component *addComponent(std::shared_ptr<Component> component);
        const std::vector<std::shared_ptr<Component>> &getComponents() const {
            return components_;
        }
        std::size_t getComponentCount() const { return components_.size(); }
        void updateComponents(float deltaTime);
        void renderComponents();

    protected:
        GameObject();
        GameObject(Vector2 pos);

        std::string name_;
        Vector2 position_;      // 位置
        Vector2 size_;          // 大小
        Vector2 scale_;         // 缩放
        float rotation_;        // 旋转角度（弧度）
        Color color_;           // 颜色
        bool active_;           // 是否激活
        bool markedForDestroy_; // 是否标记销毁

        // 变换矩阵
        Matrix transform_;

        std::vector<std::shared_ptr<Component>> components_;

    };

    // ============ 智能指针类型 ============
    using GameObjectPtr = std::shared_ptr<GameObject>;
    using GameObjectWeakPtr = std::weak_ptr<GameObject>;


    // ============ 类声明宏 ============
    #define DECLARE_GAMEOBJECT_CLASS(ClassName) \
    public: \
        static constexpr std::string_view getStaticTypeName() { return #ClassName; } \
        std::string_view getTypeName() const override { return #ClassName; } \
        unsigned int getTypeId() const { \
            return ::Feather2D::game_object::getGameObjectRegisteredTypeId<ClassName>(); \
        } \
       private: \
           struct AutoRegistrar_ { \
               AutoRegistrar_() { \
                   ::Feather2D::ClassFactory<::Feather2D::GameObject>::Instance().Register( \
                        #ClassName, \
                        []() -> std::shared_ptr<::Feather2D::GameObject> { \
                            return std::make_shared<ClassName>(); \
                        } \
                    ); \
              } \
           }; \
    inline static AutoRegistrar_ s_auto_registrar_instance_;

    #define DECLARE_GAMEOBJECT_CLASS_AS(ClassName, TypeName) \
    public: \
        static constexpr std::string_view getStaticTypeName() { return TypeName; } \
        std::string_view getTypeName() const override { return TypeName; } \
        unsigned int getTypeId() const { \
        return ::Feather2D::game_object::getGameObjectRegisteredTypeId<ClassName>(); \
        } \
    private: \
        struct AutoRegistrar_ { \
            AutoRegistrar_() { \
                ::Feather2D::ClassFactory<::Feather2D::GameObject>::Instance().Register( \
                TypeName, \
                []() -> std::shared_ptr<::Feather2D::GameObject> { \
                    return std::make_shared<ClassName>(); \
                } \
            ); \
        } \
    }; \
    inline static AutoRegistrar_ s_auto_registrar_instance_;



} // namespace Feather2D

#endif // FEATHER2D_GAMEOBJECT_H
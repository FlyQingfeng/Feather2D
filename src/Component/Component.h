//
// Base class for components attached to a GameObject.
//

#ifndef FEATHER2D_COMPONENT_H
#define FEATHER2D_COMPONENT_H

#include <memory>

#include "cJSON.h"
#include "Actor/ClassFactory.h"

namespace Feather2D {

    class GameObject;

    class Component {
        friend class GameObject;

    public:
        virtual ~Component() = default;

        // Type name used by ComponentFactory / Prefab serialization.
        virtual const char *getTypeName() const { return "Component"; }

        // Called when the component is added via GameObject::addComponent().
        // Returning false cancels the attachment.
        virtual bool init() { return true; }
        virtual void update(float deltaTime) {}
        virtual void render() {}
        // Called when removed or when the owning GameObject is destroyed.
        virtual void destroy() {}

        // JSON serialization hooks used by Prefab/scene loading and saving.
        virtual bool loadFromJSON(const cJSON *json) {
            (void)json;
            return true;
        }
        // Returns a newly allocated cJSON* (caller owns), or nullptr if the
        // component has nothing to serialize.
        virtual cJSON *saveToJSON() const { return nullptr; }

        GameObject *getOwner() const { return owner_; }

        bool isEnabled() const { return enabled_; }
        void setEnabled(bool enabled) { enabled_ = enabled; }

        bool isMarkedForRemoval() const { return markedForRemoval_; }

    protected:
        GameObject *owner_ = nullptr;
        bool enabled_ = true;
        bool markedForRemoval_ = false;
    };

} // namespace Feather2D

// Registers a default-constructible Component subclass with ClassFactory<Component>.
#define DECLARE_COMPONENT_CLASS(ClassName) \
public: \
    static constexpr const char *getStaticTypeName() { return #ClassName; } \
    const char *getTypeName() const override { return #ClassName; } \
private: \
    struct AutoRegistrar_ { \
        AutoRegistrar_() { \
            ::Feather2D::ClassFactory<::Feather2D::Component>::Instance().Register( \
                #ClassName, []() -> std::shared_ptr<::Feather2D::Component> { \
                    return std::make_shared<ClassName>(); \
                }); \
        } \
    }; \
    inline static AutoRegistrar_ s_auto_registrar_instance_;

#endif // FEATHER2D_COMPONENT_H

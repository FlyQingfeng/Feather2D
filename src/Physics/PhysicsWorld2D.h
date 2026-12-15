//
// Lightweight 2D AABB physics world with gravity, axis-separated collision
// resolution, one-way platforms, layers and raycasts.
//

#ifndef FEATHER2D_PHYSICSWORLD2D_H
#define FEATHER2D_PHYSICSWORLD2D_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    constexpr std::uint32_t kPhysicsLayerAll = 0xFFFFFFFFu;

    struct PhysicsBody {
        int id = 0;
        Vector2 position{0, 0};     // top-left corner
        Vector2 size{0, 0};
        Vector2 velocity{0, 0};
        Vector2 acceleration{0, 0};
        float gravityScale = 1.0f;
        float maxFallSpeed = 1200.0f;
        bool isStatic = false;
        bool trigger = false;       // never blocks movement
        bool oneWay = false;        // solid only when landing from above
        bool active = true;
        std::uint32_t layer = 1u;
        std::uint32_t mask = kPhysicsLayerAll;

        // Updated by PhysicsWorld2D::step().
        bool grounded = false;
        bool hitWall = false;
        bool hitCeiling = false;

        Rectangle getBounds() const { return {position.x, position.y, size.x, size.y}; }
    };

    struct RaycastHit2D {
        bool hit = false;
        int bodyId = 0;
        float distance = 0.0f;
        Vector2 point{0, 0};
        Vector2 normal{0, 0};
    };

    class PhysicsWorld2D {
    public:
        PhysicsWorld2D() = default;
        explicit PhysicsWorld2D(Vector2 gravity) : gravity_(gravity) {}

        void setGravity(Vector2 gravity) { gravity_ = gravity; }
        Vector2 getGravity() const { return gravity_; }

        // Adds an AABB body and returns its id (0 if rect is invalid/empty).
        // Use getBody(id)->oneWay / trigger / gravityScale to configure it.
        int addBody(Rectangle rect, bool isStatic = false, std::uint32_t layer = 1u,
                    std::uint32_t mask = kPhysicsLayerAll);
        bool removeBody(int id);
        void clear();
        PhysicsBody *getBody(int id);
        const PhysicsBody *getBody(int id) const;
        std::size_t getBodyCount() const { return bodies_.size(); }

        // Advances dynamic bodies by deltaTime and resolves AABB collisions.
        // For deterministic platformer physics call it with a fixed timestep.
        void step(float deltaTime);

        bool checkCollision(const Rectangle &rect,
                            std::uint32_t mask = kPhysicsLayerAll) const;
        std::vector<int> queryOverlap(const Rectangle &rect,
                                      std::uint32_t mask = kPhysicsLayerAll) const;

        bool raycast(Vector2 origin, Vector2 direction, float maxDistance,
                     std::uint32_t mask, RaycastHit2D &hit) const;
        bool raycast(Vector2 origin, Vector2 direction, float maxDistance,
                     RaycastHit2D &hit) const;

        static bool overlaps(const Rectangle &a, const Rectangle &b);

    private:
        static bool canCollide(const PhysicsBody &a, const PhysicsBody &b);

        std::vector<PhysicsBody> bodies_;
        Vector2 gravity_{0.0f, 1000.0f};
        int nextId_ = 1;
    };

} // namespace Feather2D

#endif // FEATHER2D_PHYSICSWORLD2D_H

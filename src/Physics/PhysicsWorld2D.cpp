#include "PhysicsWorld2D.h"

#include <algorithm>
#include <cmath>

namespace Feather2D {

int PhysicsWorld2D::addBody(Rectangle rect, bool isStatic, std::uint32_t layer,
                            std::uint32_t mask) {
    if (!(rect.width > 0.0f) || !(rect.height > 0.0f))
        return 0;
    PhysicsBody body;
    body.id = nextId_++;
    body.position = {rect.x, rect.y};
    body.size = {rect.width, rect.height};
    body.isStatic = isStatic;
    body.layer = layer;
    body.mask = mask;
    bodies_.push_back(body);
    return body.id;
}

bool PhysicsWorld2D::removeBody(int id) {
    for (auto it = bodies_.begin(); it != bodies_.end(); ++it) {
        if (it->id == id) {
            bodies_.erase(it);
            return true;
        }
    }
    return false;
}

void PhysicsWorld2D::clear() {
    bodies_.clear();
    nextId_ = 1;
}

PhysicsBody *PhysicsWorld2D::getBody(int id) {
    for (auto &body : bodies_) {
        if (body.id == id)
            return &body;
    }
    return nullptr;
}

const PhysicsBody *PhysicsWorld2D::getBody(int id) const {
    for (const auto &body : bodies_) {
        if (body.id == id)
            return &body;
    }
    return nullptr;
}

bool PhysicsWorld2D::canCollide(const PhysicsBody &a, const PhysicsBody &b) {
    return (a.mask & b.layer) != 0 && (b.mask & a.layer) != 0;
}

bool PhysicsWorld2D::overlaps(const Rectangle &a, const Rectangle &b) {
    return a.x < b.x + b.width && a.x + a.width > b.x && a.y < b.y + b.height &&
           a.y + a.height > b.y;
}

void PhysicsWorld2D::step(float deltaTime) {
    if (!(deltaTime > 0.0f))
        return;
    const float eps = 1e-4f;

    for (auto &body : bodies_) {
        if (!body.active)
            continue;
        body.grounded = false;
        body.hitWall = false;
        body.hitCeiling = false;
        if (body.isStatic || body.trigger)
            continue;

        body.velocity.x += body.acceleration.x * deltaTime;
        body.velocity.y +=
            (body.acceleration.y + gravity_.y * body.gravityScale) * deltaTime;
        if (body.maxFallSpeed > 0.0f && body.velocity.y > body.maxFallSpeed)
            body.velocity.y = body.maxFallSpeed;

        // Swept horizontal resolution: prevents tunnelling through thin walls
        // at large timesteps while still handling resting contacts.
        const float dx = body.velocity.x * deltaTime;
        if (dx != 0.0f) {
            float targetX = body.position.x + dx;
            bool wallHit = false;
            const float bodyTop = body.position.y;
            const float bodyBottom = body.position.y + body.size.y;
            for (auto &other : bodies_) {
                if (&other == &body || !other.active || other.trigger || other.oneWay)
                    continue;
                if (!canCollide(body, other))
                    continue;
                if (bodyBottom <= other.position.y ||
                    bodyTop >= other.position.y + other.size.y)
                    continue;
                if (body.velocity.x > 0.0f) {
                    if (body.position.x + body.size.x <= other.position.x + eps &&
                        targetX + body.size.x > other.position.x) {
                        targetX = std::min(targetX, other.position.x - body.size.x);
                        wallHit = true;
                    }
                } else {
                    if (body.position.x >= other.position.x + other.size.x - eps &&
                        targetX < other.position.x + other.size.x) {
                        targetX = std::max(targetX, other.position.x + other.size.x);
                        wallHit = true;
                    }
                }
            }
            body.position.x = targetX;
            if (wallHit) {
                body.velocity.x = 0.0f;
                body.hitWall = true;
            }
        }

        // Swept vertical resolution.
        const float dy = body.velocity.y * deltaTime;
        if (dy != 0.0f) {
            float targetY = body.position.y + dy;
            bool groundedHit = false;
            bool ceilingHit = false;
            const float bodyLeft = body.position.x;
            const float bodyRight = body.position.x + body.size.x;
            const float previousBottom = body.position.y + body.size.y;
            for (auto &other : bodies_) {
                if (&other == &body || !other.active || other.trigger)
                    continue;
                if (!canCollide(body, other))
                    continue;
                if (bodyRight <= other.position.x ||
                    bodyLeft >= other.position.x + other.size.x)
                    continue;
                if (other.oneWay) {
                    // Only solid when falling onto the top surface from above.
                    if (body.velocity.y < 0.0f)
                        continue;
                    if (previousBottom > other.position.y + 0.5f)
                        continue;
                    if (targetY + body.size.y > other.position.y) {
                        targetY = std::min(targetY, other.position.y - body.size.y);
                        groundedHit = true;
                    }
                    continue;
                }
                if (body.velocity.y > 0.0f) {
                    if (previousBottom <= other.position.y + eps &&
                        targetY + body.size.y > other.position.y) {
                        targetY = std::min(targetY, other.position.y - body.size.y);
                        groundedHit = true;
                    }
                } else if (body.velocity.y < 0.0f) {
                    if (body.position.y >= other.position.y + other.size.y - eps &&
                        targetY < other.position.y + other.size.y) {
                        targetY = std::max(targetY, other.position.y + other.size.y);
                        ceilingHit = true;
                    }
                }
            }
            body.position.y = targetY;
            if (groundedHit) {
                body.velocity.y = 0.0f;
                body.grounded = true;
            }
            if (ceilingHit) {
                body.velocity.y = 0.0f;
                body.hitCeiling = true;
            }
        }
    }
}

bool PhysicsWorld2D::checkCollision(const Rectangle &rect, std::uint32_t mask) const {
    return !queryOverlap(rect, mask).empty();
}

std::vector<int> PhysicsWorld2D::queryOverlap(const Rectangle &rect,
                                              std::uint32_t mask) const {
    std::vector<int> result;
    for (const auto &body : bodies_) {
        if (!body.active || (body.layer & mask) == 0)
            continue;
        if (overlaps(rect, body.getBounds()))
            result.push_back(body.id);
    }
    return result;
}

bool PhysicsWorld2D::raycast(Vector2 origin, Vector2 direction, float maxDistance,
                             std::uint32_t mask, RaycastHit2D &hit) const {
    hit = {};
    if (!(maxDistance >= 0.0f))
        return false;
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length <= 1e-8f)
        return false;
    const Vector2 dir{direction.x / length, direction.y / length};

    bool found = false;
    float best = maxDistance;
    RaycastHit2D bestHit;

    for (const auto &body : bodies_) {
        if (!body.active || body.trigger || (body.layer & mask) == 0)
            continue;
        const Rectangle r = body.getBounds();
        float tmin = 0.0f;
        float tmax = maxDistance;
        Vector2 normal{0, 0};
        bool miss = false;

        auto slab = [&](float o, float d, float minValue, float maxValue, int axis) {
            if (std::fabs(d) < 1e-8f)
                return o >= minValue && o <= maxValue;
            const float inv = 1.0f / d;
            float t1 = (minValue - o) * inv;
            float t2 = (maxValue - o) * inv;
            if (t1 > t2)
                std::swap(t1, t2);
            if (t1 > tmin) {
                tmin = t1;
                if (axis == 0)
                    normal = {d > 0.0f ? -1.0f : 1.0f, 0.0f};
                else
                    normal = {0.0f, d > 0.0f ? -1.0f : 1.0f};
            }
            if (t2 < tmax)
                tmax = t2;
            return tmin <= tmax;
        };

        if (!slab(origin.x, dir.x, r.x, r.x + r.width, 0))
            miss = true;
        if (!miss && !slab(origin.y, dir.y, r.y, r.y + r.height, 1))
            miss = true;
        if (miss)
            continue;
        if (tmin > best)
            continue;

        found = true;
        best = tmin;
        bestHit.hit = true;
        bestHit.bodyId = body.id;
        bestHit.distance = tmin;
        bestHit.point = {origin.x + dir.x * tmin, origin.y + dir.y * tmin};
        bestHit.normal = normal;
    }

    if (found)
        hit = bestHit;
    return found;
}

bool PhysicsWorld2D::raycast(Vector2 origin, Vector2 direction, float maxDistance,
                             RaycastHit2D &hit) const {
    return raycast(origin, direction, maxDistance, kPhysicsLayerAll, hit);
}

} // namespace Feather2D

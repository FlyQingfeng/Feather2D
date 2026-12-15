//
// CPU particle system with pooled particles, configurable bursts and gravity.
//

#ifndef FEATHER2D_PARTICLESYSTEM_H
#define FEATHER2D_PARTICLESYSTEM_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    struct ParticleConfig {
        float lifetimeMin = 0.5f;
        float lifetimeMax = 0.5f;
        float speedMin = 60.0f;
        float speedMax = 120.0f;
        float angleMin = 0.0f;
        float angleMax = 6.2831853f; // radians, 0 = +X
        Vector2 gravity{0.0f, 0.0f};
        float startSize = 4.0f;
        float endSize = 0.0f;
        Color startColor{255, 255, 255, 255};
        Color endColor{255, 255, 255, 0};
        int burstCount = 10;
    };

    struct Particle {
        bool active = false;
        Vector2 position{0, 0};
        Vector2 velocity{0, 0};
        Vector2 acceleration{0, 0};
        float age = 0.0f;
        float lifetime = 1.0f;
        float startSize = 4.0f;
        float endSize = 0.0f;
        float size = 4.0f;
        Color startColor{255, 255, 255, 255};
        Color endColor{255, 255, 255, 0};
        Color color{255, 255, 255, 255};
    };

    class ParticleSystem {
    public:
        explicit ParticleSystem(std::size_t capacity = 512);

        // Emits count particles (count < 0 uses config.burstCount).
        void emit(Vector2 position, const ParticleConfig &config, int count = -1);
        void update(float deltaTime);
        void render() const;
        void clear();

        void setSeed(std::uint32_t seed) { rngState_ = seed ? seed : 1u; }
        std::size_t getCapacity() const { return particles_.size(); }
        int getActiveCount() const;
        const std::vector<Particle> &getParticles() const { return particles_; }

    private:
        std::uint32_t random();
        float randomRange(float minValue, float maxValue);
        std::size_t findSlot();

        std::vector<Particle> particles_;
        std::size_t cursor_ = 0;
        std::uint32_t rngState_ = 0x12345678u;
    };

} // namespace Feather2D

#endif // FEATHER2D_PARTICLESYSTEM_H

#include "ParticleSystem.h"

#include <algorithm>
#include <cmath>

#include "Graphics/Renderer.h"

namespace Feather2D {

namespace {
unsigned char lerpChannel(unsigned char a, unsigned char b, float t) {
    const float value = static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t;
    return static_cast<unsigned char>(std::clamp(value, 0.0f, 255.0f));
}

Color lerpColor(Color a, Color b, float t) {
    return {lerpChannel(a.r, b.r, t), lerpChannel(a.g, b.g, t),
            lerpChannel(a.b, b.b, t), lerpChannel(a.a, b.a, t)};
}
} // namespace

ParticleSystem::ParticleSystem(std::size_t capacity)
    : particles_(capacity > 0 ? capacity : 1) {}

std::uint32_t ParticleSystem::random() {
    if (rngState_ == 0)
        rngState_ = 1u;
    rngState_ ^= rngState_ << 13;
    rngState_ ^= rngState_ >> 17;
    rngState_ ^= rngState_ << 5;
    return rngState_;
}

float ParticleSystem::randomRange(float minValue, float maxValue) {
    if (!(maxValue > minValue))
        return minValue;
    const float t = static_cast<float>(random() & 0x00FFFFFFu) / 16777216.0f;
    return minValue + (maxValue - minValue) * t;
}

std::size_t ParticleSystem::findSlot() {
    const std::size_t capacity = particles_.size();
    for (std::size_t offset = 0; offset < capacity; ++offset) {
        const std::size_t index = (cursor_ + offset) % capacity;
        if (!particles_[index].active) {
            cursor_ = (index + 1) % capacity;
            return index;
        }
    }
    const std::size_t index = cursor_;
    cursor_ = (cursor_ + 1) % capacity;
    return index;
}

void ParticleSystem::emit(Vector2 position, const ParticleConfig &config, int count) {
    if (count < 0)
        count = config.burstCount;
    if (count <= 0)
        return;

    for (int i = 0; i < count; ++i) {
        const std::size_t slot = findSlot();
        Particle &particle = particles_[slot];
        particle = {};
        particle.active = true;
        particle.position = position;
        particle.lifetime = std::max(1e-4f, randomRange(config.lifetimeMin, config.lifetimeMax));
        particle.age = 0.0f;
        const float angle = randomRange(config.angleMin, config.angleMax);
        const float speed = randomRange(config.speedMin, config.speedMax);
        particle.velocity = {std::cos(angle) * speed, std::sin(angle) * speed};
        particle.acceleration = config.gravity;
        particle.startSize = config.startSize;
        particle.endSize = config.endSize;
        particle.size = config.startSize;
        particle.startColor = config.startColor;
        particle.endColor = config.endColor;
        particle.color = config.startColor;
    }
}

void ParticleSystem::update(float deltaTime) {
    if (!(deltaTime > 0.0f))
        return;
    for (auto &particle : particles_) {
        if (!particle.active)
            continue;
        particle.age += deltaTime;
        if (particle.age >= particle.lifetime) {
            particle.active = false;
            continue;
        }
        particle.velocity.x += particle.acceleration.x * deltaTime;
        particle.velocity.y += particle.acceleration.y * deltaTime;
        particle.position.x += particle.velocity.x * deltaTime;
        particle.position.y += particle.velocity.y * deltaTime;
        const float t = std::clamp(particle.age / particle.lifetime, 0.0f, 1.0f);
        particle.size = particle.startSize + (particle.endSize - particle.startSize) * t;
        particle.color = lerpColor(particle.startColor, particle.endColor, t);
    }
}

void ParticleSystem::render() const {
    for (const auto &particle : particles_) {
        if (!particle.active || particle.size <= 0.0f || particle.color.a == 0)
            continue;
        Renderer::DrawCircleV(particle.position, particle.size, particle.color);
    }
}

void ParticleSystem::clear() {
    for (auto &particle : particles_)
        particle = {};
    cursor_ = 0;
}

int ParticleSystem::getActiveCount() const {
    int count = 0;
    for (const auto &particle : particles_) {
        if (particle.active)
            ++count;
    }
    return count;
}

} // namespace Feather2D

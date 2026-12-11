#include <algorithm>
#include <cmath>

#include "domkrat3d/game/particles.hpp"

namespace dk {

ParticleSystem::ParticleSystem(usize capacity, u64 seed)
    : capacity_(capacity > 0U ? capacity : 1U)
    , random_(seed) {
    particles_.reserve(capacity_);
}

void ParticleSystem::spawn_burst(Vec3 origin, Rgba color, u32 count) {
    particles_.erase(std::remove_if(particles_.begin(),
                                    particles_.end(),
                                    [](const Particle& particle) { return !particle.alive(); }),
                     particles_.end());

    for (u32 index = 0; index < count; ++index) {
        if (particles_.size() >= capacity_) {
            break;
        }
        const Vec3 direction{random_.range(-1.0F, 1.0F),
                             random_.range(0.35F, 1.6F),
                             random_.range(-1.0F, 1.0F)};
        const f32 speed = random_.range(1.6F, 4.4F);
        Particle particle{};
        particle.position = origin + Vec3{random_.range(-0.18F, 0.18F),
                                          random_.range(-0.08F, 0.18F),
                                          random_.range(-0.18F, 0.18F)};
        particle.velocity = normalized(direction) * speed;
        particle.color = color;
        particle.lifetime = random_.range(0.35F, 0.85F);
        particle.size = random_.range(0.05F, 0.12F);
        particles_.push_back(particle);
    }
}

void ParticleSystem::update(f32 delta_seconds) {
    if (!std::isfinite(delta_seconds) || delta_seconds <= 0.0F) {
        return;
    }
    const f32 delta = std::min(delta_seconds, 0.1F);
    for (Particle& particle : particles_) {
        particle.age += delta;
        particle.velocity.y += gravity() * delta;
        particle.position += particle.velocity * delta;
    }
    particles_.erase(std::remove_if(particles_.begin(),
                                    particles_.end(),
                                    [](const Particle& particle) { return !particle.alive(); }),
                     particles_.end());
}

void ParticleSystem::clear() noexcept {
    particles_.clear();
}

auto ParticleSystem::particles() const noexcept -> const std::vector<Particle>& {
    return particles_;
}

auto ParticleSystem::alive_count() const noexcept -> usize {
    usize total = 0;
    for (const Particle& particle : particles_) {
        if (particle.alive()) {
            ++total;
        }
    }
    return total;
}

auto ParticleSystem::capacity() const noexcept -> usize {
    return capacity_;
}

}  // namespace dk

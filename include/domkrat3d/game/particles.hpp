#pragma once

#include <vector>

#include "domkrat3d/core/color.hpp"
#include "domkrat3d/core/math.hpp"
#include "domkrat3d/core/random.hpp"
#include "domkrat3d/core/types.hpp"

namespace dk {

struct Particle {
    Vec3 position{};
    Vec3 velocity{};
    Rgba color{};
    f32 age{0.0F};
    f32 lifetime{1.0F};
    f32 size{0.08F};

    [[nodiscard]] auto normalized_age() const noexcept -> f32 {
        return lifetime > 0.0F ? saturate(age / lifetime) : 1.0F;
    }
    [[nodiscard]] auto alive() const noexcept -> bool {
        return age < lifetime;
    }
};

class ParticleSystem {
  public:
    explicit ParticleSystem(usize capacity = 256, u64 seed = 0x51A7E5ULL);

    void spawn_burst(Vec3 origin, Rgba color, u32 count);
    void update(f32 delta_seconds);
    void clear() noexcept;

    [[nodiscard]] auto particles() const noexcept -> const std::vector<Particle>&;
    [[nodiscard]] auto alive_count() const noexcept -> usize;
    [[nodiscard]] auto capacity() const noexcept -> usize;

    [[nodiscard]] static auto gravity() noexcept -> f32 {
        return -9.5F;
    }

  private:
    std::vector<Particle> particles_;
    usize capacity_;
    Random random_;
};

}  // namespace dk

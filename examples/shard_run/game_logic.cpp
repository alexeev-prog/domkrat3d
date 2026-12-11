#include <algorithm>
#include <cmath>

#include "domkrat3d/assets/palette.hpp"
#include "game_logic.hpp"

namespace shard_run {

namespace {

constexpr dk::f32 kMaxStep = 0.1F;

auto safe_step(dk::f32 delta_seconds) noexcept -> dk::f32 {
    return std::isfinite(delta_seconds) ? dk::clamp(delta_seconds, 0.0F, kMaxStep) : 0.0F;
}

}  // namespace

auto to_string(GamePhase phase) noexcept -> const char* {
    switch (phase) {
        case GamePhase::Title:
            return "title";
        case GamePhase::Playing:
            return "playing";
        case GamePhase::Won:
            return "won";
        case GamePhase::Lost:
            return "lost";
    }
    return "title";
}

ShardRunLogic::ShardRunLogic(dk::u64 seed, GameConfig config)
    : seed_(seed)
    , config_(config)
    , layout_(WorldLayout::generate(seed, config.shard_count, config.style))
    , particles_(128U, seed ^ 0x9E3779B97F4A7C15ULL) {
    config_.duration = std::max(config_.duration, 1.0F);
    config_.shard_count = static_cast<dk::u32>(layout_.shard_positions.size());
    for (dk::usize index = 0; index < layout_.shard_positions.size(); ++index) {
        Shard shard{};
        shard.position = layout_.shard_positions[index];
        shard.phase = static_cast<dk::f32>(index) * 0.71F;
        shards_.push_back(shard);
    }
    reset_to_title();
}

void ShardRunLogic::reset_run_state() {
    events_ = 0U;
    player_.spawn(layout_.player_start);
    rig_.reset(layout_.player_start, 0.0F);
    particles_.clear();
    for (Shard& shard : shards_) {
        shard.collected = false;
    }
    collected_ = 0;
    elapsed_ = 0.0F;
    time_left_ = config_.duration;
    flash_ = 0.0F;
    fade_ = 1.0F;
}

void ShardRunLogic::reset_to_title() {
    phase_ = GamePhase::Title;
    title_time_ = 0.0F;
    reset_run_state();
}

void ShardRunLogic::start() {
    phase_ = GamePhase::Playing;
    title_time_ = 0.0F;
    reset_run_state();
}

void ShardRunLogic::teleport_player(dk::Vec3 position) {
    player_.spawn(position);
    rig_.reset(position, rig_.yaw());
}

auto ShardRunLogic::title_camera() const -> dk::Camera {
    const dk::f32 angle = (title_time_ * 0.14F) + 0.7F;
    dk::Camera camera;
    camera.position = {std::sin(angle) * 11.0F,
                       5.4F + (std::sin(title_time_ * 0.3F) * 0.25F),
                       std::cos(angle) * 11.0F};
    camera.target = {0.0F, 1.2F, 0.0F};
    camera.fov_y_degrees = 52.0F;
    camera.near_plane = 0.1F;
    camera.far_plane = 200.0F;
    return camera;
}

void ShardRunLogic::collect_shards() {
    const dk::Vec3 player_center = player_.position() + dk::Vec3{0.0F, 0.9F, 0.0F};
    for (Shard& shard : shards_) {
        if (shard.collected) {
            continue;
        }
        const dk::Vec3 offset = shard.position - player_center;
        const dk::f32 horizontal = dk::length(dk::Vec2{offset.x, offset.z});
        if (horizontal <= kShardCollectRadius && std::abs(offset.y) <= kShardCollectHeight) {
            shard.collected = true;
            ++collected_;
            events_ |= static_cast<dk::u32>(GameEvent::Collect);
            flash_ = 1.0F;
            rig_.add_trauma(0.35F);
            particles_.spawn_burst(shard.position + dk::Vec3{0.0F, 0.3F, 0.0F}, dk::palette::kShard, 18U);
        }
    }
}

void ShardRunLogic::finish(GamePhase phase) {
    phase_ = phase;
    events_ |= static_cast<dk::u32>(phase == GamePhase::Won ? GameEvent::Win : GameEvent::Lose);
    if (phase == GamePhase::Won && (best_elapsed_ <= 0.0F || elapsed_ < best_elapsed_)) {
        best_elapsed_ = elapsed_;
    }
}

auto ShardRunLogic::consume_events() noexcept -> dk::u32 {
    const dk::u32 result = events_;
    events_ = 0U;
    return result;
}

void ShardRunLogic::update(dk::f32 delta_seconds, const GameInput& input) {
    const dk::f32 delta = safe_step(delta_seconds);
    title_time_ += delta;
    flash_ = std::max(0.0F, flash_ - (delta * 4.0F));
    fade_ = std::max(0.0F, fade_ - (delta * 2.2F));
    particles_.update(delta);

    if (input.restart) {
        start();
        events_ |= static_cast<dk::u32>(GameEvent::Restart);
        return;
    }

    if (phase_ == GamePhase::Title) {
        if (input.confirm) {
            start();
        }
        return;
    }

    if (phase_ == GamePhase::Won || phase_ == GamePhase::Lost) {
        rig_.update(delta, player_.position(), input.look, false, player_.grounded(), {});
        if (input.confirm) {
            start();
        }
        return;
    }

    elapsed_ += delta;
    time_left_ = std::max(0.0F, config_.duration - elapsed_);

    const bool was_grounded = player_.grounded();
    player_.update(delta,
                   input.player,
                   rig_.yaw(),
                   layout_.arena_radius,
                   std::span<const dk::CircleObstacle>(layout_.obstacles.data(), layout_.obstacles.size()));
    if (input.player.jump && was_grounded) {
        events_ |= static_cast<dk::u32>(GameEvent::Jump);
    }
    const dk::u32 actions = player_.consume_action_flags();
    if ((actions & dk::kPlayerActionClimb) != 0U) {
        events_ |= static_cast<dk::u32>(GameEvent::Climb);
    }
    if ((actions & dk::kPlayerActionDash) != 0U) {
        events_ |= static_cast<dk::u32>(GameEvent::Dash);
    }
    const dk::f32 impact = player_.consume_landing_impact();
    if (impact > 0.0F) {
        events_ |= static_cast<dk::u32>(GameEvent::Land);
        rig_.add_trauma(std::min(impact * 0.06F, 0.5F));
    }
    rig_.update(delta,
                player_.position(),
                input.look,
                input.player.sprint,
                player_.grounded(),
                player_.velocity());

    collect_shards();

    if (collected_ >= total()) {
        finish(GamePhase::Won);
        rig_.add_trauma(0.45F);
    } else if (time_left_ <= 0.0F) {
        finish(GamePhase::Lost);
    }
}

}  // namespace shard_run

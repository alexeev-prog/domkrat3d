#pragma once

#include "domkrat3d/core/types.hpp"
#include "domkrat3d/render/post_fx.hpp"
#include "domkrat3d/render/ui.hpp"
#include "domkrat3d/scene/scene.hpp"

namespace dk {

struct FrameContext {
    f32 time{0.0F};
    f32 delta_seconds{0.0F};
    f32 aspect{16.0F / 9.0F};
    u32 virtual_width{640};
    u32 virtual_height{360};
    u64 frame_index{0};
};

struct FrameStats {
    u32 instances{0};
    u32 visible{0};
    u32 culled{0};
    u32 draw_calls{0};
    u32 triangles{0};
    f32 cpu_milliseconds{0.0F};
};

struct Frame {
    Scene scene;
    UiBatch ui;
    PostFxSettings post;
    FrameContext context;
    FrameStats stats;

    void clear();
};

}  // namespace dk

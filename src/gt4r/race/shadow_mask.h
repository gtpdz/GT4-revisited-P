#pragma once
// The cars' shadows thrown along the course's light, each point darkened once (docs/formats/model.md "A car in a race"):
// the thrown shape's triangles overlap where the body's parts lie over each other, and blended one by one they darken
// those places again. Here the frame's alpha is cleared, every car's thrown shape writes its strength into it
// (CarVisual::add_shadow_items' masks: an alpha-only pass, which replaces the alpha where it covers), and one quad over
// the view lays the shadow's color over the picture by that alpha: (shadow - picture) x alpha + picture, as the shapes'
// own blend would once.

#include "gt4r/base/types.h"
#include "render/gpu_context.h"
#include "render/gpu_model.h"
#include "render/math3d.h"
#include "render/view3d.h"

#include <memory>
#include <vector>

namespace gt4r::race {

namespace render = gt3r::render;

class ShadowMask {
public:
    // `rgb`: the course's shadow color (0..1).
    ShadowMask(render::GpuContext& ctx, const float rgb[3]);
    // The clear, `masks` and the darkening, at the end of `items`, in order: `view` the view's matrix, `near` its near
    // plane (the quads lie just past it).
    void add_items(std::vector<render::DrawItem>& items, const render::Mat4& view, float near,
                   const std::vector<render::DrawItem>& masks) const;

private:
    std::unique_ptr<render::GpuModel> clear_, darken_;
};

} // namespace gt4r::race

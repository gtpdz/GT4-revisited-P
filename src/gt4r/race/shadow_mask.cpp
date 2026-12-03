#include "gt4r/race/shadow_mask.h"

#include "scene/model.h"

#include <algorithm>

namespace gt4r::race {

namespace scene = gt3r::scene;

namespace {

// A square in camera space at z = -1, wide enough for any view's lens (to 2 x tan(fov / 2) = 8 across).
std::unique_ptr<render::GpuModel> make_screen(render::GpuContext& ctx, u32 color, u32 flags) {
    constexpr float k = 4;
    const float pos[4][2] = {{-k, k}, {k, k}, {k, -k}, {-k, -k}};
    scene::Model m;
    scene::Mesh mesh;
    mesh.name = "shadow mask";
    for (const auto& p : pos) {
        scene::Vertex v;
        v.pos[0] = p[0], v.pos[1] = p[1], v.pos[2] = -1;
        v.normal[2] = 1;
        v.color = color;
        mesh.vertices.push_back(v);
    }
    mesh.indices = {0, 1, 2, 0, 2, 3};
    scene::Primitive p;
    p.index_count = 6;
    p.flags = flags | scene::kUnlit | scene::kNoDepthWrite | scene::kDoubleSided;
    mesh.primitives.push_back(p);
    m.meshes.push_back(std::move(mesh));
    m.compute_bounds();
    return std::make_unique<render::GpuModel>(ctx, m);
}

} // namespace

ShadowMask::ShadowMask(render::GpuContext& ctx, const float rgb[3]) {
    u32 c = 0xFF000000u;
    for (int k = 0; k < 3; ++k) c |= u32(std::clamp(rgb[k], 0.0f, 1.0f) * 255) << (8 * k);
    clear_ = make_screen(ctx, 0, scene::kAlphaOnly);
    darken_ = make_screen(ctx, c, scene::kAlphaBlend);
}

void ShadowMask::add_items(std::vector<render::DrawItem>& items, const render::Mat4& view, float near,
                           const std::vector<render::DrawItem>& masks) const {
    if (masks.empty()) return;
    // Just past the near plane, in front of everything drawn: scaled about the camera.
    const float d = std::max(near, 1e-3f) * 1.05f;
    const render::Mat4 at = render::inverse(view) * render::scale({d, d, d});
    render::DrawItem clear{clear_.get(), at, 0};
    clear.in_order = clear.frame_alpha = true;
    items.push_back(clear);
    items.insert(items.end(), masks.begin(), masks.end());
    render::DrawItem darken{darken_.get(), at, 0};
    darken.in_order = true;
    darken.dest_alpha_blend = 1; // (shadow - picture) x the frame's alpha + picture, the alpha kept
    items.push_back(darken);
}

} // namespace gt4r::race

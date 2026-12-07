#include "gt4r/app/touch_symbols.h"

#include "app/ui.h"

#include <SDL3/SDL_render.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace gt4r {

namespace {

// Shapes in units of a button of radius 50 around (0, 0), each made without overlaps: they are see-through.
struct Shape {
    float x, y, k; // the button's middle and the size of a unit
    std::vector<SDL_Vertex> v;

    void quad(SDL_FPoint a, SDL_FPoint b, SDL_FPoint c, SDL_FPoint d, SDL_FColor col) {
        for (const SDL_FPoint& p : {a, b, c, a, c, d}) v.push_back({{x + p.x * k, y + p.y * k}, col, {0, 0}});
    }
    // A curve `t` thick, whole or (`dash` > 0) in dashes with gaps between.
    void curve(const SDL_FPoint (&p)[4], float t, SDL_FColor col, float dash = 0, float gap = 0) {
        constexpr int kSteps = 96;
        float run = 0;
        SDL_FPoint at{}, l{}, r{};
        for (int i = 0; i <= kSteps; ++i) {
            const float u = float(i) / kSteps, w = 1 - u;
            const float b[4] = {w * w * w, 3 * w * w * u, 3 * w * u * u, u * u * u}, d[3] = {w * w, 2 * w * u, u * u};
            SDL_FPoint q{}, g{};
            for (int n = 0; n < 4; ++n) q.x += b[n] * p[n].x, q.y += b[n] * p[n].y;
            for (int n = 0; n < 3; ++n) g.x += d[n] * (p[n + 1].x - p[n].x), g.y += d[n] * (p[n + 1].y - p[n].y);
            const float len = std::max(std::hypot(g.x, g.y), 1e-4f), nx = -g.y / len * t / 2, ny = g.x / len * t / 2;
            const SDL_FPoint l1{q.x + nx, q.y + ny}, r1{q.x - nx, q.y - ny};
            if (i > 0) {
                if (dash <= 0 || std::fmod(run, dash + gap) < dash) quad(l, l1, r1, r, col);
                run += std::hypot(q.x - at.x, q.y - at.y);
            }
            at = q, l = l1, r = r1;
        }
    }
};

// A ghost: a round head, two eyes, a ragged hem; in columns, each from its top to its hem past the eye in it.
void ghost(Shape& s, SDL_FColor col) {
    constexpr float kHalf = 21, kHead = -5, kStep = 0.5f;
    const auto top = [](float x) { return kHead - std::sqrt(std::max(0.0f, kHalf * kHalf - x * x)); };
    const auto hem = [](float x) { return 18 + std::fabs(std::fmod(x + kHalf, 14.0f) - 7); };
    const auto eye = [](float x) { // half its height here
        const float e = (std::fabs(x) - 8) / 5;
        return 6 * std::sqrt(std::max(0.0f, 1 - e * e));
    };
    for (float x = -kHalf; x < kHalf; x += kStep) {
        const float x1 = x + kStep, a = eye(x), b = eye(x1);
        if (a <= 0 && b <= 0) {
            s.quad({x, top(x)}, {x1, top(x1)}, {x1, hem(x1)}, {x, hem(x)}, col);
            continue;
        }
        s.quad({x, top(x)}, {x1, top(x1)}, {x1, kHead - b}, {x, kHead - a}, col);
        s.quad({x, kHead + a}, {x1, kHead + b}, {x1, hem(x1)}, {x, hem(x)}, col);
    }
}

} // namespace

void draw_touch_symbol(gt3r::Ui& ui, const gt3r::TouchControls& c, input::TouchSwitches::Which which, float dx, float dy) {
    for (const gt3r::TouchControls::Widget& w : c.widgets()) {
        if (w.hidden) continue;
        const float ink = std::min(1.0f, c.config().opacity * 1.7f) * c.alpha();
        SDL_FColor col = w.active ? SDL_FColor{1, 196 / 255.0f, 40 / 255.0f, ink} : SDL_FColor{240 / 255.0f, 242 / 255.0f, 246 / 255.0f, ink};
        Shape s{w.x + dx, w.y + dy, w.w / 50, {}};
        if (which == input::TouchSwitches::kGhost) {
            ghost(s, col);
        } else { // a bend's two edges and the line through it
            SDL_FColor edge = col;
            edge.a *= 0.6f;
            s.curve({{-25, 27}, {-25, -8}, {-8, -25}, {27, -25}}, 4, edge);
            s.curve({{11, 27}, {11, 15}, {15, 11}, {27, 11}}, 4, edge);
            s.curve({{-10, 32}, {-7, 11}, {11, -7}, {32, -10}}, 6, col, 10, 6);
        }
        SDL_RenderGeometry(ui.renderer(), nullptr, s.v.data(), int(s.v.size()), nullptr, 0);
    }
}

} // namespace gt4r

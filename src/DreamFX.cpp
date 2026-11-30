#include "DreamFX.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "TripFX.h"

namespace {

constexpr double kPi = 3.14159265358979323846;

uint32_t mix(uint32_t h) {
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
    return h;
}
double unit(uint32_t h) { return (mix(h) & 0xFFFFFF) / double(0x1000000); }

Uint8 a8(double v) { return static_cast<Uint8>(std::clamp(v, 0.0, 1.0) * 255.0); }

double wrap(double v, double range) {
    v = std::fmod(v, range);
    return v < 0 ? v + range : v;
}

}  // namespace

void drawMandala(SDL_Renderer* r, float cx, float cy, float ringStep, int rings, double time,
                 double speed, double amount, bool additive) {
    if (amount <= 0.001) return;
    SDL_SetRenderDrawBlendMode(r, additive ? SDL_BLENDMODE_ADD : SDL_BLENDMODE_BLEND);
    std::vector<SDL_Vertex> v;
    for (int ring = rings; ring >= 1; --ring) {
        const int petals = 6 + ring * 2;
        const double r0 = ring * ringStep, r1 = r0 + ringStep * 0.92;
        const double rot = time * 0.12 * speed * (ring % 2 ? 1 : -1);
        for (int p = 0; p < petals; ++p) {
            const double a = rot + p * 2 * kPi / petals, half = kPi / petals;
            SDL_Color c = hsvColor(ring * 47 + p * (360.0 / petals) * 0.25 + time * 25 * speed, 0.75,
                                   additive ? 0.55 : 0.16 + 0.045 * ring, a8(amount * (additive ? 0.20 : 1.0)));
            SDL_Color tip = hueRotate(c, 60);
            auto at = [&](double rr, double ang, SDL_Color col) {
                return SDL_Vertex{{cx + static_cast<float>(rr * std::cos(ang)),
                                   cy + static_cast<float>(rr * std::sin(ang))}, col, {0, 0}};
            };
            v.push_back(at(r0, a - half, c));
            v.push_back(at(r1, a, tip));
            v.push_back(at(r0, a + half, c));
        }
    }
    SDL_RenderGeometry(r, nullptr, v.data(), static_cast<int>(v.size()), nullptr, 0);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
}

void drawParticles(SDL_Renderer* r, const std::string& kind, int viewW, int viewH, double camX,
                   double camY, double time, double k, double pulse, bool calm) {
    if (kind.empty() || k <= 0.01) return;
    const double speed = calm ? 0.3 : 1.0;
    const int count = static_cast<int>((calm ? 28 : 72) * std::clamp(k, 0.3, 1.0));
    const double W = viewW + 40.0, H = viewH + 40.0;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

    for (int i = 0; i < count; ++i) {
        const uint32_t s = static_cast<uint32_t>(i) * 2654435761u + 12345u;
        const double u0 = unit(s), u1 = unit(s + 1), u2 = unit(s + 2), u3 = unit(s + 3);
        const double depth = 0.3 + 0.7 * u2;                 // parallax + size
        const double px = camX * (0.15 + 0.35 * depth), py = camY * (0.15 + 0.35 * depth);
        double x = 0, y = 0;
        SDL_FRect d{};
        SDL_Color c{};
        const double t = time * speed;
        const double hue = u3 * 360 + (calm ? 0 : time * 30);

        if (kind == "motes") {
            x = wrap(u0 * W + std::sin(t * (0.4 + u1) + i) * 22 - px, W) - 20;
            y = wrap(u1 * H - t * (8 + 14 * depth) - py, H) - 20;
            const double tw = 0.5 + 0.5 * std::sin(t * (1.0 + u0 * 2) + i);
            const float s1 = static_cast<float>(1.5 + 2.5 * depth + pulse);
            c = hsvColor(hue, 0.55, 1.0, a8(0.7 * tw * k));
            d = {static_cast<float>(x) - s1, static_cast<float>(y) - s1, s1 * 2, s1 * 2};
            SDL_Color halo = c; halo.a = a8(0.18 * tw * k);
            SDL_SetRenderDrawColor(r, halo.r, halo.g, halo.b, halo.a);
            SDL_FRect hd{d.x - 3, d.y - 3, d.w + 6, d.h + 6};
            SDL_RenderFillRectF(r, &hd);
        } else if (kind == "rain") {
            x = wrap(u0 * W - px - t * 20, W) - 20;
            y = wrap(u1 * H + t * (260 + 220 * depth) - py, H) - 20;
            c = hsvColor(180 + u3 * 120 + (calm ? 0 : time * 40), 0.6, 1.0, a8(0.55 * k));
            d = {static_cast<float>(x), static_cast<float>(y), 1.5f, static_cast<float>(7 + 9 * depth)};
        } else if (kind == "spores") {
            x = wrap(u0 * W + std::sin(t * 0.7 + i * 1.3) * 30 + t * 6 - px, W) - 20;
            y = wrap(u1 * H - t * (4 + 8 * depth) - py, H) - 20;
            const double br = 0.5 + 0.5 * std::sin(t * 1.6 + i);
            const float s1 = static_cast<float>((1.5 + 2.5 * depth) * (0.8 + 0.5 * br + 0.5 * pulse));
            c = hsvColor(90 + u3 * 80 + (calm ? 0 : std::sin(time * 0.5 + i) * 40), 0.8, 1.0, a8(0.75 * k));
            d = {static_cast<float>(x) - s1, static_cast<float>(y) - s1, s1 * 2, s1 * 2};
        } else if (kind == "bubbles") {
            x = wrap(u0 * W + std::sin(t * 0.9 + i) * 14 - px, W) - 20;
            y = wrap(u1 * H - t * (14 + 26 * depth) - py, H) - 20;
            const float rad = static_cast<float>(3 + 8 * depth);
            SDL_Color in = hsvColor(hue, 0.3, 1.0, 0), out = hsvColor(hue + 60, 0.5, 1.0, a8(0.7 * k));
            drawRing(r, static_cast<float>(x), static_cast<float>(y), rad - 1.5f, rad, in, out, 14);
            continue;
        } else if (kind == "embers") {
            x = wrap(u0 * W + std::sin(t * 1.5 + i * 2.1) * 16 - px, W) - 20;
            y = wrap(u1 * H - t * (28 + 40 * depth) - py, H) - 20;
            const double life = 1.0 - y / H;  // cooler as it climbs
            c = hsvColor(20 + 40 * (1 - life), 0.9, 1.0, a8(0.9 * life * k));
            const float s1 = static_cast<float>(1 + 2 * depth);
            d = {static_cast<float>(x), static_cast<float>(y), s1, s1};
        } else if (kind == "snow") {
            x = wrap(u0 * W + std::sin(t * 0.5 + i) * 18 - px, W) - 20;
            y = wrap(u1 * H + t * (14 + 22 * depth) - py, H) - 20;
            c = SDL_Color{235, 240, 255, a8((0.5 + 0.4 * depth) * k)};
            const float s1 = static_cast<float>(1 + 2 * depth);
            d = {static_cast<float>(x), static_cast<float>(y), s1, s1};
        } else if (kind == "eyes") {
            x = u0 * W - px * 0.5 - 20;
            y = u1 * H - py * 0.5 - 20;
            const double cycle = std::fmod(t * 0.35 + u3 * 7, 5.0);  // mostly open, blinks briefly
            const double open = cycle > 4.6 ? 0.1 : 1.0;
            const float w = 8 + 6 * static_cast<float>(depth), h = static_cast<float>(4 * depth + 1) * static_cast<float>(open);
            SDL_SetRenderDrawColor(r, 245, 240, 255, a8(0.5 * k));
            SDL_FRect white{static_cast<float>(x) - w / 2, static_cast<float>(y) - h / 2, w, std::max(1.0f, h)};
            SDL_RenderFillRectF(r, &white);
            if (open > 0.5) {
                SDL_Color iris = hsvColor(hue, 0.9, 1.0, a8(0.9 * k));
                const float look = static_cast<float>(std::sin(t * 0.8 + i) * w * 0.2);
                SDL_SetRenderDrawColor(r, iris.r, iris.g, iris.b, iris.a);
                SDL_FRect ir{static_cast<float>(x) - h / 2 + look, static_cast<float>(y) - h / 2, h, h};
                SDL_RenderFillRectF(r, &ir);
            }
            continue;
        } else if (kind == "glyphs") {
            // Columns of falling light: a bright head and a fading tail of short bars.
            x = std::floor(wrap(u0 * W - px, W) / 8) * 8 - 20;
            const double head = wrap(u1 * H + t * (60 + 90 * depth) - py, H);
            for (int tail = 0; tail < 6; ++tail) {
                const double ty = head - tail * 7;
                SDL_Color gc = hsvColor(130 + u3 * 40, 0.8, tail == 0 ? 1.0 : 0.8, a8((tail == 0 ? 0.95 : 0.6 - tail * 0.09) * k));
                SDL_SetRenderDrawColor(r, gc.r, gc.g, gc.b, gc.a);
                SDL_FRect bar{static_cast<float>(x), static_cast<float>(ty - 20), 3, 5};
                SDL_RenderFillRectF(r, &bar);
            }
            continue;
        } else {
            return;
        }
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        SDL_RenderFillRectF(r, &d);
    }
}

void drawBeatRipples(SDL_Renderer* r, float cx, float cy, float maxRadius, double time,
                     double pulse, double k) {
    if (k <= 0.01) return;
    // pulse is 1 on the beat and decays to 0, so (1 - pulse) is the beat's age. Three rings per
    // beat, spaced so a faster tempo overlaps them into a continuous throb.
    for (int i = 0; i < 3; ++i) {
        const double age = std::clamp((1.0 - pulse) * 1.6 - i * 0.28, 0.0, 1.0);
        if (age <= 0.0 || age >= 1.0) continue;
        const double rad = age * maxRadius;
        const double fade = (1.0 - age) * k;
        SDL_Color in = hsvColor(time * 70 + i * 100, 0.7, 1.0, a8(0.0));
        SDL_Color out = hsvColor(time * 70 + i * 100 + 40, 0.7, 1.0, a8(0.5 * fade));
        drawRing(r, cx, cy, static_cast<float>(std::max(0.0, rad - 12)), static_cast<float>(rad), in, out, 48);
    }
}

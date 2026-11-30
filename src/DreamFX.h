#pragma once

#include <SDL.h>

#include <string>

// Ambient dream layers, drawn with the plain SDL2 render API (no shaders). Everything here is
// stateless: positions are pure functions of time and a hash, so there is nothing to save,
// nothing to leak between rooms, and it costs a few hundred rects per frame.

// Concentric rings of mirrored petals turning in alternate directions. amount 0..1 scales the
// alpha; additive = glowing overlay (use over the world), otherwise opaque-ish (title / backdrop).
void drawMandala(SDL_Renderer* r, float cx, float cy, float ringStep, int rings, double time,
                 double speed, double amount, bool additive);

// A field of drifting things in view space (0..viewW, 0..viewH). kind: motes|rain|spores|
// bubbles|embers|snow|eyes|glyphs. camX/camY give gentle parallax so they feel like they hang
// in the room rather than on the glass. k 0..1 scales count and brightness; calm = slow, no
// flicker. Unknown kinds draw nothing.
void drawParticles(SDL_Renderer* r, const std::string& kind, int viewW, int viewH, double camX,
                   double camY, double time, double k, double pulse, bool calm);

// Rings that leave the player on every beat and race outward, each a different colour.
void drawBeatRipples(SDL_Renderer* r, float cx, float cy, float maxRadius, double time,
                     double pulse, double k);

#pragma once
// Drawing: per-frame matrices from game-space transforms, and the render modes.

#include <libdragon.h>
#include <t3d/t3d.h>
#include "common.h"

void draw_init(void);
void draw_frame_begin(void);
// A matrix for a model built at MODEL_PREC (NULL when the frame's pool is spent)
T3DMat4FP *draw_matrix(const xf_t *x);

typedef enum {
    DRAW_TEX,     // the level: texture x vertex colour, fogged
    DRAW_MODEL,   // models: vertex colour x tint (prim) + flash (env), fogged
    DRAW_GLOW,    // additive: vertex colour x prim, prim alpha the intensity; no depth writes
    DRAW_GHOST,   // DRAW_TEX seen through: prim alpha how solid; no depth writes
    DRAW_SHADOW,  // blob shadows: darkened, blended; no depth writes
} draw_mode_t;

void draw_mode(draw_mode_t m);
void draw_mode_reset(void);            // someone else changed the render mode
void draw_fog(bool on);
void draw_tint(col3 tint, col3 flash);  // DRAW_MODEL
void draw_glow(col3 c, float intensity);   // DRAW_GLOW
void draw_block(rspq_block_t *b, const xf_t *x);

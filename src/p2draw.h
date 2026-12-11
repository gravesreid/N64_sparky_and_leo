#pragma once
// Part two's drawing helpers (as actors.c's): building small models once, drawing them lit or
// glowing, culled against the frame's view.

#include <t3d/t3d.h>
#include "game.h"
#include "draw.h"
#include "mesh.h"

// unit glow shapes (weapons.c builds them): a box of half-size 1, a diamond of radius 1, a sphere of radius 100
extern rspq_block_t *p2_box, *p2_diamond, *p2_sphere;

static inline rmesh *p2_mesh(bool glow)
{
    rmesh *m = rm_new(MODEL_PREC, 0);
    rm_no_bottoms(m);
    if (glow) rm_set_light(m, LIGHT_FLAT, NULL, NULL);
    return m;
}

static inline rspq_block_t *p2_block(rmesh *m)
{
    if (rm_empty(m)) { rm_free(m); return NULL; }
#ifdef DEV_CHAPTER
    debugf("p2 model: %d tris\n", rm_tri_count(m));
#endif
    rspq_block_begin();
    rm_draw(m);   // (its vertices live as long as the block: forever)
    return rspq_block_end();
}

static inline void p2_model(rspq_block_t *b, xf_t x, col3 tint)
{
    if (!b) return;
    draw_mode(DRAW_MODEL);
    draw_tint(C3(minf(tint.r, 1), minf(tint.g, 1), minf(tint.b, 1)), C3(0, 0, 0));
    draw_block(b, &x);
}

static inline void p2_model_flash(rspq_block_t *b, xf_t x, col3 tint, col3 flash)
{
    if (!b) return;
    draw_mode(DRAW_MODEL);
    draw_tint(C3(minf(tint.r, 1), minf(tint.g, 1), minf(tint.b, 1)), flash);
    draw_block(b, &x);
}

static inline void p2_glow(rspq_block_t *b, xf_t x, col3 c, float intensity)
{
    if (!b || intensity <= 0.01f) return;
    draw_mode(DRAW_GLOW);
    draw_glow(c, clampf(intensity, 0, 1));
    draw_block(b, &x);
}

// a glowing bar from a to b, w across
static inline void p2_glow_bar(vec3 a, vec3 b, float w, col3 c, float intensity)
{
    vec3 d = vsub(b, a);
    float len = vlen(d);
    if (len < 1) return;
    xf_t x = xf_rot(vmad(a, d, 0.5f), vec_pitch(d), vec_yaw(d), 0);
    p2_glow(p2_box, xf_scale(x, V(len * 0.5f, w, w)), c, intensity);
}

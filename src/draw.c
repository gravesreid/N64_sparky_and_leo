#include "draw.h"
#include "mesh.h"

#define MATS_PER_FRAME 1400   // (two players' screens draw the characters twice)

static T3DMat4FP *mats;
static int frame, used;
static draw_mode_t mode = -1;
static bool fog_on = true;

void draw_init(void)
{
    mats = malloc_uncached(sizeof(T3DMat4FP) * MATS_PER_FRAME * FB_COUNT);
}

void draw_frame_begin(void)
{
    frame = (frame + 1) % FB_COUNT;
    used = 0;
    mode = -1;
}

T3DMat4FP *draw_matrix(const xf_t *x)
{
    if (used >= MATS_PER_FRAME) return NULL;
    T3DMat4FP *fp = &mats[frame * MATS_PER_FRAME + used++];
    // game (X, Y, Z) -> Tiny3D (X, Z, Y): the model's own Y and Z swap too, and its vertices are at
    // MODEL_PREC units per cm where the world's are at LEVEL_SCALE
    const float k = LEVEL_SCALE / MODEL_PREC;
    // (beyond what 16.16 holds, the conversion's an exception: the console stops dead)
    if (fabsf(x->p.x) > 65000 || fabsf(x->p.y) > 65000 || fabsf(x->p.z) > 65000) return NULL;
    T3DMat4 m = {{
        { x->x.x * k, x->x.z * k, x->x.y * k, 0 },
        { x->z.x * k, x->z.z * k, x->z.y * k, 0 },
        { x->y.x * k, x->y.z * k, x->y.y * k, 0 },
        { x->p.x * LEVEL_SCALE, x->p.z * LEVEL_SCALE, x->p.y * LEVEL_SCALE, 1 },
    }};
    t3d_mat4_to_fixed(fp, &m);
    return fp;
}

// (most things only turn one way, if at all: the angles that are 0 cost nothing)
xf_t xf_rot(vec3 pos, float pitch, float yaw, float roll)
{
    if (pitch == 0 && roll == 0) {
        if (yaw == 0) return xf_at(pos);
        float sy = sinf(DEG2RAD(yaw)), cy = cosf(DEG2RAD(yaw));
        return (xf_t){ V(cy, sy, 0), V(-sy, cy, 0), V(0, 0, 1), pos };
    }
    float sp = sinf(DEG2RAD(pitch)), cp = cosf(DEG2RAD(pitch));
    if (yaw == 0 && roll == 0) return (xf_t){ V(cp, 0, sp), V(0, 1, 0), V(-sp, 0, cp), pos };
    float sy = sinf(DEG2RAD(yaw)), cy = cosf(DEG2RAD(yaw));
    float sr = sinf(DEG2RAD(roll)), cr = cosf(DEG2RAD(roll));
    return (xf_t){ V(cp * cy, cp * sy, sp), V(sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp),
                   V(-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp), pos };
}

void draw_mode_reset(void) { mode = -1; }

void draw_fog(bool on)
{
    fog_on = on;
    mode = -1;
}

void draw_mode(draw_mode_t m)
{
    if (m == mode) return;
    mode = m;
    rdpq_sync_pipe();
    rdpq_mode_begin();
    rdpq_mode_zbuf(true, m != DRAW_GLOW && m != DRAW_SHADOW && m != DRAW_GHOST);
    switch (m) {
    case DRAW_TEX:
        rdpq_mode_combiner(RDPQ_COMBINER_TEX_SHADE);
        rdpq_mode_blender(0);
        rdpq_mode_filter(FILTER_BILINEAR);
        break;
    case DRAW_MODEL:
        // the model's paint times the tint it stands in, plus the hit flash
        rdpq_mode_combiner(RDPQ_COMBINER1((SHADE, 0, PRIM, ENV), (0, 0, 0, 1)));
        rdpq_mode_blender(0);
        break;
    case DRAW_GLOW:
        // (the RDP's additive blend wraps round instead of saturating: glow vertices carry their
        // brightness in alpha instead, blended over what's behind)
        rdpq_mode_combiner(RDPQ_COMBINER1((SHADE, 0, PRIM, 0), (SHADE, 0, PRIM, 0)));
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        break;
    case DRAW_GHOST:
        rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, PRIM)));
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_mode_filter(FILTER_BILINEAR);
        break;
    case DRAW_SHADOW:
        rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, 0), (0, 0, 0, PRIM)));
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        break;
    }
    rdpq_mode_fog((m == DRAW_TEX || m == DRAW_MODEL) && fog_on ? RDPQ_FOG_STANDARD : 0);
    rdpq_mode_end();
    int flags = T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_BACK | T3D_FLAG_NO_LIGHT;
    if (m == DRAW_TEX || m == DRAW_GHOST) flags |= T3D_FLAG_TEXTURED;
    t3d_state_set_drawflags(flags);
    if (m == DRAW_MODEL) draw_tint(WHITE, C3(0, 0, 0));
}

void draw_tint(col3 t, col3 flash)
{
    rdpq_set_prim_color(RGBA32(u8(t.r), u8(t.g), u8(t.b), 255));
    rdpq_set_env_color(RGBA32(u8(flash.r), u8(flash.g), u8(flash.b), 255));
}

void draw_glow(col3 c, float intensity)
{
    rdpq_set_prim_color(RGBA32(u8(c.r), u8(c.g), u8(c.b), u8(intensity)));
}

void draw_block(rspq_block_t *b, const xf_t *x)
{
    if (!b) return;
    T3DMat4FP *fp = draw_matrix(x);
    if (!fp) return;
    t3d_matrix_push(fp);
    rspq_block_run(b);
    t3d_matrix_pop(1);
}

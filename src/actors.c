// The props, as the Unreal version's Props.cpp had them: pickups, people, Leo tagging along,
// moving platforms, hazards, checkpoints, goals, conduits, boarding pods, the pirate ship,
// wormholes, the quantum tiles, effects; and chapter 10's force-field doors.

#include <t3d/t3d.h>
#include "game.h"
#include "draw.h"
#include "mesh.h"

pickup_t pickups[MAX_PICKUPS];
npc_t npcs[MAX_NPCS];
buddy_t buddies[MAX_BUDDIES];
mover_t movers[MAX_MOVERS];
hazard_t hazards[MAX_HAZARDS];
checkpoint_t checkpoints[MAX_CHECKPOINTS];
goal_t goals[MAX_GOALS];
repair_t repairs[MAX_REPAIRS];
pod_t pods[MAX_PODS];
ship_t ship;
teleporter_t teleporters[MAX_TELEPORTERS];
floorpad_t pads[MAX_PADS];
door_t doors[MAX_DOORS];
fx_t fxs[MAX_FX];
vec3 turret_pos;
static float leo_tele_cooldown, tele_cooldown;

static const col3 White = { 0.92f, 0.92f, 0.9f }, Black = { 0.06f, 0.06f, 0.07f }, Steel = { 0.45f, 0.48f, 0.52f };
static const col3 DarkSteel = { 0.18f, 0.19f, 0.22f }, Brass = { 0.85f, 0.65f, 0.25f };

// ---------------------------------------------------------------- the props' models

static rmesh *mb;
static void mb_begin(bool glow)
{
    mb = rm_new(MODEL_PREC, 0);
    rm_no_bottoms(mb);
    if (glow) rm_set_light(mb, LIGHT_FLAT, NULL, NULL);
}
static rspq_block_t *mb_end(void)
{
    if (rm_empty(mb)) { rm_free(mb); mb = NULL; return NULL; }
    rspq_block_begin();
    rm_draw(mb);
    mb = NULL;   // (its vertices live as long as the block: forever)
    return rspq_block_end();
}

static struct {
    rspq_block_t *pick[PK_COUNT], *pick_glow[PK_COUNT];
    rspq_block_t *nip_far, *check_far;       // (further off: a few triangles)
    rspq_block_t *box, *diamond, *sphere;   // unit glow shapes (sparks, fx, force fields)
    rspq_block_t *laser_ring, *laser_beam, *sparks_posts, *steam_vent, *steam_column, *rift, *gravity, *lift_base, *lift_beam;
    rspq_block_t *shockwave, *sweep_post, *meteor;
    rspq_block_t *check, *check_glow, *goal, *conduit, *module, *hot, *pod, *pod_glow, *ship, *ship_glow, *tele, *pad, *pad_glow;
} pm;

static void build_pickup(pickup_kind t)
{
    mb_begin(false);
    rmesh *M = mb;
    rmesh *G = rm_new(MODEL_PREC, 0);
    rm_set_light(G, LIGHT_FLAT, NULL, NULL);
    switch (t) {
    case PK_CATNIP:
        // five leaves (thin plates, top and underside), a stem and a bud: the Unreal version's
        // shapes, minus the faces too thin to see
        for (int i = 0; i < 5; i++) {
            float a = 2 * PI * i / 5;
            xf_t saved = *rm_xf(M);
            *rm_xf(M) = xf_rot(V(cosf(a) * 9, sinf(a) * 9, 2), 20, RAD2DEG(a), 0);
            vec3 p0 = V(-9, -4, 0), p1 = V(9, -4, 0), p2 = V(9, 4, 0), p3 = V(-9, 4, 0);
            rm_quad(M, p0, p1, p2, p3, V(0, 0, 1), C3(0.3f, 0.85f, 0.25f));
            rm_quad(M, p0, p1, p2, p3, V(0, 0, -1), C3(0.22f, 0.65f, 0.18f));
            *rm_xf(M) = saved;
        }
        rm_prism(M, V(0, 0, -10), 1.5f, 12, 3, C3(0.2f, 0.5f, 0.15f), -1);
        rm_diamond(M, V(0, 0, 8), 5, C3(0.45f, 0.95f, 0.35f), 1.2f);
        rm_diamond(G, V(0, 0, 0), 14, C3(0.15f, 0.45f, 0.1f), 1);
        break;
    case PK_STYRO:
        rm_soft(M, V(0, 0, 0), V(22, 22, 16), C3(0.97f, 0.97f, 0.93f));
        for (int i = 0; i < 6; i++) rm_sphere(M, V((i % 3 - 1) * 13.f, (i / 3) * 18.f - 9, 16), V(5, 5, 5), 2, 5, C3(0.97f, 0.97f, 0.93f), false);
        rm_diamond(G, V(0, 0, 0), 40, C3(0.25f, 0.25f, 0.3f), 0.6f);
        break;
    case PK_PEANUTBUTTER:
        rm_prism(M, V(0, 0, -14), 14, 22, 10, C3(0.72f, 0.48f, 0.22f), -1);
        rm_prism(M, V(0, 0, -6), 14.4f, 8, 10, C3(0.95f, 0.85f, 0.4f), -1);
        rm_prism(M, V(0, 0, 8), 15, 6, 10, C3(0.85f, 0.15f, 0.12f), -1);
        rm_diamond(G, V(0, 0, 0), 32, C3(0.3f, 0.22f, 0.05f), 0.8f);
        break;
    case PK_CATFOOD:
        rm_prism(M, V(0, 0, -7), 14, 14, 10, C3(0.75f, 0.78f, 0.82f), -1);
        rm_prism(M, V(0, 0, -4), 14.4f, 8, 10, C3(0.2f, 0.35f, 0.85f), -1);
        rm_soft(M, V(14.5f, 0, 0), V(1, 6, 3), C3(1, 0.55f, 0.1f));
        rm_diamond(G, V(0, 0, 0), 32, C3(0.08f, 0.14f, 0.3f), 0.8f);
        break;
    case PK_TANG:
        rm_prism(M, V(0, 0, -15), 12, 26, 10, C3(1, 0.55f, 0.08f), -1);
        rm_prism(M, V(0, 0, 11), 12.5f, 5, 10, White, -1);
        rm_soft(M, V(12.2f, 0, -3), V(1, 6, 6), C3(0.95f, 0.85f, 0.2f));
        rm_diamond(G, V(0, 0, 0), 32, C3(0.35f, 0.18f, 0.02f), 0.8f);
        break;
    case PK_SOUP:
        rm_prism(M, V(0, 0, -12), 11, 12, 10, C3(0.85f, 0.12f, 0.1f), -1);
        rm_prism(M, V(0, 0, 0), 11, 12, 10, White, -1);
        rm_diamond(G, V(0, 0, 0), 30, C3(0.3f, 0.05f, 0.05f), 0.8f);
        break;
    case PK_DRIVEPART:
        rm_diamond(G, V(0, 0, 0), 20, C3(0.3f, 0.95f, 1), 1);
        rm_diamond(G, V(0, 0, 0), 45, C3(0.05f, 0.2f, 0.3f), 0.7f);
        for (int r = 0; r < 2; r++) {
            xf_t saved = *rm_xf(M);
            *rm_xf(M) = xf_rot(V(0, 0, 0), r ? 70 : -20, r ? 0 : 60, 0);
            for (int i = 0; i < 12; i++) {
                float a = 2 * PI * i / 12;
                rm_soft_rot(M, V(cosf(a) * 30, sinf(a) * 30, 0), V(6, 3, 3), 0, RAD2DEG(a) + 90, 0, Brass, 0.55f, false);
            }
            *rm_xf(M) = saved;
        }
        break;
    case PK_WELDER:
        rm_soft(M, V(0, 0, 0), V(18, 6, 8), C3(0.85f, 0.75f, 0.1f));
        rm_prism_x(M, V(18, 0, 2), 3, 18, 6, Steel);
        rm_soft(M, V(-6, 0, -12), V(5, 5, 8), DarkSteel);
        rm_prism(M, V(-10, 0, -14), 7, 26, 8, C3(0.9f, 0.3f, 0.1f), -1);
        rm_diamond(G, V(38, 0, 2), 6, C3(0.5f, 0.8f, 1), 1);
        rm_diamond(G, V(0, 0, 0), 40, C3(0.15f, 0.2f, 0.3f), 0.7f);
        break;
    case PK_BERRY:
        for (int i = 0; i < 4; i++) {
            float a = i * 1.7f;
            rm_sphere(M, V(cosf(a) * 9, sinf(a) * 9, -i * 4.f), V(10, 10, 10), 3, 6, C3(0.45f, 0.4f, 0.95f), false);
        }
        rm_soft_rot(M, V(0, 0, 12), V(12, 4, 1.5f), 0, 30, 15, C3(0.3f, 0.75f, 0.3f), 0.55f, false);
        rm_diamond(G, V(0, 0, 0), 36, C3(0.15f, 0.15f, 0.4f), 0.8f);
        break;
    case PK_SHARD:
        rm_diamond(G, V(0, 0, 0), 16, C3(0.4f, 0.95f, 1), 2.4f);
        rm_diamond(G, V(0, 0, 0), 40, C3(0.05f, 0.2f, 0.35f), 1.2f);
        rm_diamond(M, V(0, 0, -30), 10, C3(0.6f, 0.65f, 0.75f), 0.6f);
        break;
    case PK_KEY: {
        col3 gold = C3(0.95f, 0.78f, 0.25f);
        rm_prism(M, V(0, 0, -20), 3, 34, 6, gold, -1);
        rm_soft(M, V(0, 0, 20), V(4, 12, 12), gold);
        rm_soft(M, V(0, 6, -16), V(3, 6, 3), gold);
        rm_soft(M, V(0, 6, -8), V(3, 4, 3), gold);
        rm_diamond(G, V(4, 0, 20), 6, C3(0.4f, 1, 0.9f), 1);
        rm_diamond(G, V(0, 0, 0), 40, C3(0.3f, 0.22f, 0.05f), 1);
        break;
    }
    case PK_MOTE:
        rm_sphere(G, V(0, 0, 0), V(16, 16, 16), 4, 8, C3(1, 0.95f, 0.75f), false);
        rm_diamond(G, V(0, 0, 0), 46, C3(0.35f, 0.3f, 0.15f), 1);
        break;
    case PK_SPRITE:
        rm_diamond(G, V(0, 0, 0), 14, C3(1, 0.5f, 0.9f), 1);
        rm_box_rot(G, V(0, 16, 6), V(4, 14, 1), 0, 0, 20, C3(0.5f, 0.8f, 1));
        rm_box_rot(G, V(0, -16, 6), V(4, 14, 1), 0, 0, -20, C3(0.5f, 0.8f, 1));
        rm_diamond(G, V(0, 0, 0), 32, C3(0.25f, 0.1f, 0.25f), 1);
        break;
    case PK_FISH:
        rm_sphere(M, V(0, 0, 0), V(22, 6, 11), 4, 8, C3(0.55f, 0.7f, 0.85f), false);
        rm_tri(M, V(-18, 0, 0), V(-34, 0, 12), V(-34, 0, -12), V(0, 1, 0), C3(0.4f, 0.55f, 0.75f));
        rm_tri(M, V(-18, 0, 0), V(-34, 0, -12), V(-34, 0, 12), V(0, -1, 0), C3(0.4f, 0.55f, 0.75f));
        rm_soft(M, V(14, 5, 3), V(2, 1.5f, 2), Black);
        rm_soft(M, V(14, -5, 3), V(2, 1.5f, 2), Black);
        rm_diamond(G, V(0, 0, 0), 30, C3(0.3f, 0.1f, 0.15f), 0.8f);
        break;
    case PK_BAZOOKA: {
        // part two: an olive tube with a yellow band, lying in a glow
        xf_t saved = *rm_xf(M);
        *rm_xf(M) = xf_rot(V(-30, 0, 0), -90, 0, 0);
        rm_prism(M, V(0, 0, 0), 7, 60, 8, C3(0.35f, 0.42f, 0.25f), -1);
        rm_prism(M, V(0, 0, 58), 9, 5, 8, C3(0.2f, 0.22f, 0.18f), -1);
        *rm_xf(M) = saved;
        rm_soft(M, V(5, 0, -10), V(3, 3, 6), C3(0.25f, 0.18f, 0.12f));
        rm_soft(M, V(10, 0, 0), V(5, 7.5f, 7.5f), C3(0.95f, 0.8f, 0.2f));
        rm_diamond(G, V(0, 0, 0), 44, C3(0.3f, 0.25f, 0.05f), 0.7f);
        break;
    }
    case PK_AMMO:
        // a crate of rockets: (in the races) the item boxes
        rm_soft(M, V(0, 0, 0), V(18, 18, 14), C3(0.4f, 0.45f, 0.28f));
        rm_soft(M, V(0, 0, 14.5f), V(14, 14, 1), C3(0.95f, 0.8f, 0.2f));
        for (int i = -1; i <= 1; i++) rm_soft(M, V(i * 8.f, 0, 20), V(2.5f, 2.5f, 6), C3(0.85f, 0.15f, 0.1f));
        rm_box(G, V(0, 0, 0), V(30, 30, 26), C3(0.35f, 0.18f, 0.03f), 0);
        break;
    case PK_CORE:
        // a stabilizer core: a gold cage round a ball of bright violet
        rm_sphere(G, V(0, 0, 0), V(14, 14, 14), 3, 6, C3(0.9f, 0.6f, 1), false);
        rm_diamond(G, V(0, 0, 0), 42, C3(0.25f, 0.1f, 0.35f), 1);
        for (int i = 0; i < 4; i++) {
            float a = PI * i / 4;
            rm_soft_rot(M, V(0, 0, 0), V(1.5f, 1.5f, 22), 0, RAD2DEG(a), 45, C3(0.95f, 0.78f, 0.25f), 0.55f, false);
        }
        rm_soft(M, V(0, 0, 21), V(8, 8, 2), C3(0.95f, 0.78f, 0.25f));
        rm_soft(M, V(0, 0, -21), V(8, 8, 2), C3(0.95f, 0.78f, 0.25f));
        break;
    case PK_PART:
        // a stabilizer part: a chrome coil with a glowing tip
        for (int i = 0; i < 4; i++) rm_prism(M, V(0, 0, -16 + i * 8.f), 12, 4, 8, i % 2 ? C3(0.75f, 0.78f, 0.82f) : C3(0.85f, 0.6f, 0.25f), -1);
        rm_prism(M, V(0, 0, 16), 4, 10, 6, C3(0.6f, 0.62f, 0.66f), -1);
        rm_diamond(G, V(0, 0, 30), 9, C3(0.5f, 1, 0.8f), 1.4f);
        rm_diamond(G, V(0, 0, 0), 40, C3(0.08f, 0.25f, 0.2f), 1);
        break;
    case PK_OXYGEN:
        rm_prism(M, V(0, 0, -20), 11, 32, 8, C3(0.35f, 0.75f, 0.95f), -1);
        rm_sphere(M, V(0, 0, 12), V(11, 11, 8), 2, 6, C3(0.35f, 0.75f, 0.95f), false);
        rm_prism(M, V(0, 0, -6), 11.6f, 8, 8, White, -1);
        rm_prism(M, V(0, 0, 18), 4, 8, 6, Steel, -1);
        rm_diamond(G, V(0, 0, 0), 42, C3(0.1f, 0.25f, 0.35f), 1);
        break;
    case PK_KEYCARD:
        // chapter 10: an access card, violet with a gold chip, and a holographic shimmer
        rm_soft(M, V(0, 0, 0), V(2, 16, 11), C3(0.55f, 0.3f, 0.85f));
        rm_soft(M, V(2.2f, -6, 3), V(0.5f, 4, 3), C3(0.95f, 0.8f, 0.3f));
        rm_soft(M, V(2.2f, 5, -5), V(0.5f, 8, 1.5f), White);
        rm_diamond(G, V(0, 0, 0), 34, C3(0.25f, 0.1f, 0.35f), 0.9f);
        break;
    default: break;
    }
    pm.pick[t] = mb_end();
    mb = G;
    pm.pick_glow[t] = mb_end();
}

static void build_models(void)
{
    for (int t = 0; t < PK_COUNT; t++) build_pickup(t);
    // unit glow shapes
    mb_begin(true); rm_box(mb, V(0, 0, 0), V(1, 1, 1), WHITE, 0); pm.box = mb_end();
    mb_begin(true); rm_diamond(mb, V(0, 0, 0), 1, WHITE, 1); pm.diamond = mb_end();
    mb_begin(true); rm_sphere(mb, V(0, 0, 0), V(100, 100, 100), 4, 8, WHITE, false); pm.sphere = mb_end();

    // hazards
    mb_begin(true);
    for (int i = 0; i < 16; i++) {
        float a = 2 * PI * i / 16;
        rm_box_rot(mb, V(cosf(a) * 160, sinf(a) * 160, 4), V(4, 30, 3), 0, RAD2DEG(a), 0, C3(1, 0.15f, 0.1f));
    }
    rm_box(mb, V(0, 0, 4), V(60, 5, 3), C3(1, 0.15f, 0.1f), 0);
    rm_box(mb, V(0, 0, 4), V(5, 60, 3), C3(1, 0.15f, 0.1f), 0);
    pm.laser_ring = mb_end();
    // a meteor: a lump of glowing rock
    mb_begin(false);
    rm_sphere(mb, V(0, 0, 0), V(60, 55, 52), 3, 7, C3(0.45f, 0.22f, 0.12f), false);
    rm_sphere(mb, V(25, 20, 25), V(26, 24, 22), 2, 5, C3(0.95f, 0.5f, 0.15f), false);
    pm.meteor = mb_end();
    mb_begin(true);
    rm_prism(mb, V(0, 0, 0), 120, 6000, 8, C3(1, 0.25f, 0.2f), 60);
    rm_prism(mb, V(0, 0, 0), 50, 6000, 6, C3(1, 0.9f, 0.8f), -1);
    pm.laser_beam = mb_end();
    mb_begin(false);
    rm_soft(mb, V(0, 0, 0), V(18, 18, 18), DarkSteel);
    rm_soft(mb, V(0, 0, 0), V(8, 8, 22), C3(0.85f, 0.7f, 0.1f));
    pm.sparks_posts = mb_end();
    mb_begin(false);
    rm_soft(mb, V(0, 0, 4), V(80, 80, 4), DarkSteel);
    for (int i = -3; i <= 3; i++) rm_soft(mb, V(i * 20.f, 0, 9), V(3, 70, 2), Steel);
    pm.steam_vent = mb_end();
    mb_begin(true);   // built 1000 tall: scaled to the column's height
    for (int i = 0; i < 10; i++) {
        float z = 1000 * (i + 0.5f) / 10, r = 50 + i * 6.f;
        rm_sphere(mb, V(sinf(i * 2.1f) * 20, cosf(i * 1.7f) * 20, z), V(r, r, r * 0.8f), 3, 6, cmul(C3(0.35f, 0.38f, 0.42f), 1 - i * 0.07f), false);
    }
    pm.steam_column = mb_end();
    mb_begin(true);
    rm_sphere(mb, V(0, 0, 0), V(40, 40, 40), 4, 8, C3(0.6f, 0.3f, 1), false);
    for (int i = 0; i < 6; i++) {
        vec3 d = rot_vec(i * 50.f, i * 60.f);
        rm_box_rot(mb, vmul(d, 45), V(22, 2, 2), vec_pitch(d), vec_yaw(d), 0, C3(0.5f, 0.8f, 1));
    }
    pm.rift = mb_end();
    mb_begin(true);   // radius 100: scaled
    rm_sphere(mb, V(0, 0, 0), V(100, 100, 100), 8, 12, C3(0.12f, 0.06f, 0.2f), false);
    for (int i = 0; i < 12; i++) rm_diamond(mb, vmul(rot_vec(i * 30.f, i * 97.f), 70), 1.1f, C3(0.6f, 0.4f, 1), 1);
    pm.gravity = mb_end();
    mb_begin(false);
    rm_prism(mb, V(0, 0, 0), 120, 20, 10, Steel, 100);
    pm.lift_base = mb_end();
    mb_begin(true);   // 1000 tall: scaled
    rm_prism(mb, V(0, 0, 20), 95, 1000, 10, C3(0.15f, 0.2f, 0.3f), 80);
    for (int i = 0; i < 8; i++) {
        float z = 1000 * (i + 0.5f) / 8;
        for (int k = 0; k < 10; k++) {
            float a = 2 * PI * k / 10;
            rm_box_rot(mb, V(cosf(a) * 90, sinf(a) * 90, z), V(3, 22, 3), 0, RAD2DEG(a) + 90, 0, C3(0.6f, 0.9f, 1));
        }
    }
    pm.lift_beam = mb_end();
    mb_begin(true);   // radius 100: scaled out
    for (int i = 0; i < 32; i++) {
        float a = 2 * PI * i / 32;
        rm_box_rot(mb, vadd(vmul(V(cosf(a), sinf(a), 0), 100), V(0, 0, 20)), V(4, 11, 20), 0, RAD2DEG(a), 0, C3(1, 0.6f, 0.2f));
    }
    pm.shockwave = mb_end();
    mb_begin(false);   // chapter 10: the laser fence's emitter posts
    rm_soft(mb, V(0, 0, 50), V(14, 14, 50), DarkSteel);
    rm_soft(mb, V(0, 0, 45), V(15, 15, 6), C3(0.8f, 0.2f, 0.25f));
    pm.sweep_post = mb_end();

    // checkpoint: a post with a little paw-print flag
    mb_begin(false);
    rm_prism(mb, V(0, 0, 0), 30, 10, 8, DarkSteel, 24);
    rm_prism(mb, V(0, 0, 10), 5, 150, 6, Steel, -1);
    rm_prism(mb, V(0, 0, 160), 16, 6, 8, Brass, -1);
    rm_soft(mb, V(30, 0, 140), V(28, 1.5f, 18), C3(0.2f, 0.5f, 0.9f));
    rm_soft(mb, V(32, -2, 136), V(5, 1, 5), White);
    for (int i = 0; i < 3; i++) rm_soft(mb, V(24 + i * 7.f, -2, 146), V(2, 1, 2.5f), White);
    pm.check = mb_end();
    mb_begin(true); rm_diamond(mb, V(0, 0, 182), 18, C3(0.3f, 0.9f, 1), 1); pm.check_glow = mb_end();

    mb_begin(false);
    rm_prism(mb, V(0, 0, 0), 8, 165, 3, Steel, -1);
    rm_box(mb, V(30, 0, 140), V(28, 1.5f, 18), C3(0.2f, 0.5f, 0.9f), 3 | 32);
    pm.check_far = mb_end();
    mb_begin(false);
    rm_diamond(mb, V(0, 0, 0), 13, C3(0.35f, 0.88f, 0.28f), 0.8f);
    pm.nip_far = mb_end();

    // goal: a ring of gold (radius 100: scaled), with a column of light
    mb_begin(true);
    for (int i = 0; i < 24; i++) {
        float a = 2 * PI * i / 24;
        rm_box_rot(mb, vadd(vmul(V(cosf(a), sinf(a), 0), 100), V(0, 0, 6)), V(6, 13, 4), 0, RAD2DEG(a), 0, C3(1, 0.85f, 0.3f));
        if (i % 3 == 0) rm_diamond(mb, vadd(vmul(V(cosf(a), sinf(a), 0), 100), V(0, 0, 60)), 10, C3(1, 0.9f, 0.5f), 1);
    }
    rm_prism(mb, V(0, 0, 0), 90, 400, 12, C3(0.25f, 0.2f, 0.05f), 60);
    pm.goal = mb_end();

    // a conduit with a burnt-out break in it, and the climate control module
    mb_begin(false);
    rm_soft(mb, V(0, 0, 25), V(40, 40, 25), DarkSteel);
    rm_prism_x(mb, V(-120, 0, 70), 14, 100, 8, Steel);
    rm_prism_x(mb, V(20, 0, 70), 14, 100, 8, Steel);
    rm_soft(mb, V(0, 0, 70), V(14, 22, 22), C3(0.85f, 0.7f, 0.1f));
    pm.conduit = mb_end();
    mb_begin(false);
    rm_soft(mb, V(0, 0, 150), V(150, 110, 150), C3(0.55f, 0.6f, 0.65f));
    rm_soft(mb, V(151, 0, 190), V(2, 80, 80), DarkSteel);
    for (int i = 0; i < 6; i++) rm_soft_rot(mb, V(154, 0, 190), V(2, 75, 8), 0, 0, i * 30.f, Steel, 0.55f, false);
    rm_soft(mb, V(152, -70, 60), V(3, 25, 25), C3(0.9f, 0.85f, 0.7f));
    rm_soft(mb, V(152, 70, 60), V(3, 25, 25), C3(0.9f, 0.85f, 0.7f));
    rm_soft(mb, V(0, 0, 305), V(120, 90, 6), C3(0.85f, 0.7f, 0.1f));
    pm.module = mb_end();
    mb_begin(true); rm_diamond(mb, V(0, 0, 0), 1, WHITE, 1); pm.hot = mb_end();

    // a pirate boarding pod
    mb_begin(false);
    col3 hull = C3(0.25f, 0.22f, 0.24f), red = C3(0.7f, 0.1f, 0.1f);
    rm_prism(mb, V(0, 0, 0), 110, 30, 10, DarkSteel, 90);
    rm_prism(mb, V(0, 0, 30), 90, 160, 10, hull, 80);
    rm_prism(mb, V(0, 0, 80), 91, 20, 10, red, -1);
    rm_prism(mb, V(0, 0, 190), 80, 30, 10, hull, 60);
    rm_prism(mb, V(0, 0, 220), 60, 12, 10, Brass, -1);
    for (int i = 0; i < 4; i++) {
        float a = PI / 2 * i;
        rm_soft_rot(mb, V(cosf(a) * 105, sinf(a) * 105, 15), V(30, 12, 22), 0, RAD2DEG(a), 0, Brass, 0.55f, false);
    }
    rm_soft(mb, V(88, 0, 130), V(4, 26, 22), White);
    rm_soft(mb, V(91, -9, 134), V(2, 5, 5), hull);
    rm_soft(mb, V(91, 9, 134), V(2, 5, 5), hull);
    pm.pod = mb_end();
    mb_begin(true);
    for (int i = 0; i < 6; i++) {
        float a = 2 * PI * i / 6;
        rm_diamond(mb, V(cosf(a) * 50, sinf(a) * 50, 234), 8, C3(1, 0.2f, 0.1f), 1);
    }
    pm.pod_glow = mb_end();

    // the pirate ship: a long galleon of a hull, its nose a giant bulldog head
    mb_begin(false);
    col3 shull = C3(0.22f, 0.16f, 0.14f), trim = C3(0.65f, 0.1f, 0.1f), fur = C3(0.72f, 0.55f, 0.35f);
    rm_soft(mb, V(0, 0, 0), V(1400, 350, 220), shull);
    rm_soft(mb, V(0, 0, 230), V(1300, 300, 20), C3(0.4f, 0.28f, 0.18f));
    rm_soft(mb, V(0, 0, -260), V(1100, 200, 60), cmul(shull, 0.7f));
    rm_soft(mb, V(0, 352, 60), V(1380, 4, 30), trim);
    rm_soft(mb, V(0, -352, 60), V(1380, 4, 30), trim);
    rm_soft(mb, V(-1200, 0, 420), V(220, 320, 180), shull);   // stern castle
    for (int i = 0; i < 8; i++) rm_soft(mb, V(-1000 + i * 260.f, -380, 0), V(30, 40, 22), DarkSteel);   // cannon ports
    for (int i = 0; i < 3; i++) {
        // masts with solar sails, the dog skull and crossbones
        float X = -600 + i * 600.f;
        rm_prism(mb, V(X, 0, 250), 22, 1200 - i * 150.f, 6, C3(0.35f, 0.25f, 0.15f), -1);
        rm_soft(mb, V(X, 0, 800 - i * 70.f), V(10, 420, 280), C3(0.15f, 0.12f, 0.15f));
        rm_soft(mb, V(X - 12, 0, 820 - i * 70.f), V(2, 120, 100), White);
        rm_soft(mb, V(X - 13, -40, 840 - i * 70.f), V(2, 20, 20), C3(0.15f, 0.12f, 0.15f));
        rm_soft(mb, V(X - 13, 40, 840 - i * 70.f), V(2, 20, 20), C3(0.15f, 0.12f, 0.15f));
    }
    rm_soft(mb, V(1550, 0, 80), V(220, 320, 260), fur);
    rm_soft(mb, V(1800, 0, -20), V(80, 260, 140), cmul(fur, 1.1f));
    rm_soft(mb, V(1885, 0, 60), V(10, 90, 60), Black);
    rm_soft(mb, V(1850, 0, -130), V(30, 220, 20), White);
    rm_soft(mb, V(1770, -150, 200), V(10, 50, 50), White);
    rm_soft(mb, V(1775, -150, 200), V(8, 25, 30), Black);
    rm_soft(mb, V(1770, 150, 200), V(10, 50, 50), Black);   // eye patch
    pm.ship = mb_end();
    mb_begin(true);
    rm_box(mb, V(-1640, 0, 0), V(40, 260, 160), C3(1, 0.4f, 0.15f), 0);   // engines
    rm_box(mb, V(-1720, 0, 0), V(40, 200, 120), C3(0.6f, 0.2f, 0.05f), 0);
    for (int i = 0; i < 12; i++) rm_box(mb, V(-1100 + i * 200.f, -356, 150), V(30, 3, 18), C3(1, 0.85f, 0.4f), 0);   // portholes
    pm.ship_glow = mb_end();

    // a wormhole: rings of light round a column (white: tinted by its colour)
    mb_begin(true);
    for (int r = 0; r < 3; r++) {
        float rad = 110 - r * 30.f;
        for (int i = 0; i < 18; i++) {
            float a = 2 * PI * i / 18 + r * 0.4f;
            rm_box_rot(mb, V(cosf(a) * rad, sinf(a) * rad, 8 + r * 4.f), V(4, rad * 0.18f, 3), 0, RAD2DEG(a) + 90, 0, cmul(WHITE, 1 - r * 0.25f));
        }
    }
    rm_prism(mb, V(0, 0, 0), 100, 260, 12, cmul(WHITE, 0.25f), 40);
    pm.tele = mb_end();

    // a quantum tile
    mb_begin(false);
    rm_box(mb, V(0, 0, -10), V(85, 85, 10), C3(0.35f, 0.35f, 0.45f), 0);   // (a platform: square, as it stands)
    pm.pad = mb_end();
    mb_begin(true);
    rm_box(mb, V(0, 0, 2), V(70, 70, 2), C3(0.3f, 0.9f, 1), 0);
    rm_diamond(mb, V(0, 0, 30), 14, C3(0.6f, 1, 1), 1);
    pm.pad_glow = mb_end();
}

void actors_build_models(void)
{
    static bool built;
    if (!built) build_models();
    built = true;
}

// ---------------------------------------------------------------- clearing and spawning

void actors_clear(void)
{
    rspq_wait();
    for (int i = 0; i < MAX_MOVERS; i++) {
        if (movers[i].block) rspq_block_free(movers[i].block);
        if (movers[i].edge) rspq_block_free(movers[i].edge);
    }
    memset(pickups, 0, sizeof pickups);
    memset(npcs, 0, sizeof npcs);
    memset(buddies, 0, sizeof buddies);
    memset(movers, 0, sizeof movers);
    memset(hazards, 0, sizeof hazards);
    memset(checkpoints, 0, sizeof checkpoints);
    memset(goals, 0, sizeof goals);
    memset(repairs, 0, sizeof repairs);
    memset(pods, 0, sizeof pods);
    memset(&ship, 0, sizeof ship);
    memset(teleporters, 0, sizeof teleporters);
    memset(pads, 0, sizeof pads);
    memset(doors, 0, sizeof doors);
    memset(fxs, 0, sizeof fxs);
    memset(game.switch_t, 0, sizeof game.switch_t);
    arena_clear();
    turret_pos = V(0, 0, 0);
    tele_cooldown = 0;
}

pickup_t *spawn_pickup(pickup_kind type, vec3 pos, bool active)
{
    for (int i = 0; i < MAX_PICKUPS; i++)
        if (!pickups[i].alive) {
            pickups[i] = (pickup_t){ .alive = true, .active = active, .type = type, .home = pos, .origin = pos, .pos = pos, .time = frand() * 10 };
            return &pickups[i];
        }
    return NULL;
}

npc_t *spawn_npc(creature_t kind, int variant, vec3 feet, float yaw, const char *id, bool talk, bool dance)
{
    for (int i = 0; i < MAX_NPCS; i++)
        if (!npcs[i].alive) {
            npc_t *n = &npcs[i];
            *n = (npc_t){ .alive = true, .talk = talk, .dance = dance, .yaw = yaw, .home_yaw = yaw, .time = frand() * 5 };
            strncpy(n->id, id, sizeof n->id - 1);
            rig_build(&n->rig, kind, variant);
            n->half = maxf(30, n->rig.height * 0.5f);
            n->rig.base_z = -n->half;
            n->pos = vadd(feet, V(0, 0, n->half));
            bool wide = kind == CR_LEO || kind == CR_LOCAL || kind == CR_ELDER;
            shape_t s = w_cyl_shape(feet, wide ? 38 : 30, n->half * 2);
            s.flags = SF_PAWN | SF_NOCAM;
            n->shape = w_add_dynamic(&s);
            return n;
        }
    return NULL;
}

void npc_set_pos(npc_t *n, vec3 feet)
{
    n->pos = vadd(feet, V(0, 0, n->half));
    shape_t *s = w_dynamic(n->shape);
    if (s) { s->c = feet; w_dynamic_moved(n->shape); }
}

buddy_t *spawn_buddy(creature_t kind, vec3 pos, float side)
{
    // co-op: player 2's Leo is already here (chapter 10's cell: the story's Leo joins as him)
    if (kind == CR_LEO && coop.buddy >= 0 && buddies[coop.buddy].alive && buddies[coop.buddy].kind == CR_LEO) return &buddies[coop.buddy];
    for (int i = 0; i < MAX_BUDDIES; i++)
        if (!buddies[i].alive) {
            buddy_t *b = &buddies[i];
            *b = (buddy_t){ .alive = true, .kind = kind, .side = side, .next_quip = irange(0, 5) };
            bool fluff = kind == CR_FLUFF;
            body_init(&b->body, pos, fluff ? 22 : 34, fluff ? 22 : 89);
            b->body.max_speed = fluff ? 700 : 650;
            b->body.orient_to_move = true;
            b->body.rot_rate = 600;
            b->body.gravity = theme.gravity;
            b->body.walk_off_ledges = false;
            rig_build(&b->rig, kind, 0);
            b->rig.base_z = -b->body.half;
            return b;
        }
    return NULL;
}

mover_t *spawn_mover(vec3 c, vec3 half, tex_id tex, col3 col, move_kind mv, vec3 offset, float period, float phase, bool glow)
{
    for (int i = 0; i < MAX_MOVERS; i++)
        if (!movers[i].alive) {
            mover_t *m = &movers[i];
            *m = (mover_t){ .alive = true, .glow_edge = glow, .move = mv, .start = c, .offset = offset, .pos = c, .half = half,
                            .period = maxf(0.5f, period), .tex = tex };
            m->time = phase * m->period;
            // its top textured (world-sized UVs, as the Unreal version's), its sides plain
            rmesh *M = rm_new(MODEL_PREC, 64);
            float tu = maxf(1, roundf(half.x / 128)), tv = maxf(1, roundf(half.y / 128));
            rm_grid(M, V(-half.x, -half.y, half.z), V(half.x * 2, 0, 0), V(0, half.y * 2, 0), 2, 2, V(0, 0, 1), col, 0, 0, tu, tv);
            rm_box(M, V(0, 0, 0), half, cmul(col, 0.8f), 16);
            rspq_block_begin();
            tex_use(tex);
            rm_draw(M);
            m->block = rspq_block_end();
            if (glow) {
                rmesh *G = rm_new(MODEL_PREC, 0);
                rm_set_light(G, LIGHT_FLAT, NULL, NULL);
                col3 gc = C3(0.9f, 0.3f, 0.8f);
                rm_box(G, V(0, half.y, half.z), V(half.x + 2, 3, 3), gc, 0);
                rm_box(G, V(0, -half.y, half.z), V(half.x + 2, 3, 3), gc, 0);
                rm_box(G, V(half.x, 0, half.z), V(3, half.y + 2, 3), gc, 0);
                rm_box(G, V(-half.x, 0, half.z), V(3, half.y + 2, 3), gc, 0);
                rspq_block_begin();
                rm_draw(G);
                m->edge = rspq_block_end();
            }
            shape_t s = w_box_shape(c, half, 0);
            s.flags = SF_NOCAM;   // platforms drifting past mustn't make the camera jump
            m->shape = w_add_dynamic(&s);
            return m;
        }
    return NULL;
}

hazard_t *spawn_hazard(hazard_kind type, vec3 pos, vec3 offset, float period, float phase)
{
    for (int i = 0; i < MAX_HAZARDS; i++)
        if (!hazards[i].alive) {
            hazard_t *h = &hazards[i];
            *h = (hazard_t){ .alive = true, .type = type, .pos = pos, .offset = offset, .period = period, .seed = rand() };
            h->time = phase * period;
            if (type == HZ_LASER) sfx_at(SFX_LASERWARN, pos, 0.8f);
            return h;
        }
    return NULL;
}

checkpoint_t *spawn_checkpoint(vec3 feet, float yaw, tex_id tex)
{
    for (int i = 0; i < MAX_CHECKPOINTS; i++)
        if (!checkpoints[i].alive) {
            checkpoints[i] = (checkpoint_t){ .alive = true, .pos = feet, .yaw = yaw, .tex = tex };
            return &checkpoints[i];
        }
    return NULL;
}

goal_t *spawn_goal(const char *id, vec3 feet, float radius, bool active)
{
    for (int i = 0; i < MAX_GOALS; i++)
        if (!goals[i].alive) {
            goal_t *g = &goals[i];
            *g = (goal_t){ .alive = true, .active = active, .pos = feet, .radius = radius };
            strncpy(g->id, id, sizeof g->id - 1);
            return g;
        }
    return NULL;
}

repair_t *spawn_repair(const char *id, vec3 pos, float yaw, bool big)
{
    for (int i = 0; i < MAX_REPAIRS; i++)
        if (!repairs[i].alive) {
            repair_t *r = &repairs[i];
            *r = (repair_t){ .alive = true, .enabled = true, .big = big, .pos = pos, .yaw = yaw };
            strncpy(r->id, id, sizeof r->id - 1);
            // the module and the conduits are solid
            shape_t s = big ? w_box_shape(vadd(pos, V(0, 0, 155)), V(150, 110, 155), yaw) : w_box_shape(vadd(pos, V(0, 0, 25)), V(40, 40, 25), yaw);
            w_add_dynamic(&s);
            return r;
        }
    return NULL;
}

pod_t *spawn_pod(vec3 pos, vec3 out)
{
    for (int i = 0; i < MAX_PODS; i++)
        if (!pods[i].alive) {
            pod_t *p = &pods[i];
            *p = (pod_t){ .alive = true, .pos = pos, .out = vnorm(out), .clamps = 2, .wait = 18 };
            shape_t s = w_cyl_shape(pos, 95, 232);
            s.sides = 10;
            p->shape = w_add_dynamic(&s);
            return p;
        }
    return NULL;
}

teleporter_t *spawn_teleporter(const char *id, vec3 pos, float yaw, col3 color)
{
    for (int i = 0; i < MAX_TELEPORTERS; i++)
        if (!teleporters[i].alive) {
            teleporter_t *t = &teleporters[i];
            *t = (teleporter_t){ .alive = true, .pos = pos, .yaw = yaw, .color = color };
            strncpy(t->id, id, sizeof t->id - 1);
            return t;
        }
    return NULL;
}

floorpad_t *spawn_pad(vec3 pos, int index)
{
    for (int i = 0; i < MAX_PADS; i++)
        if (!pads[i].alive) {
            floorpad_t *p = &pads[i];
            *p = (floorpad_t){ .alive = true, .lit = true, .index = index, .pos = pos };
            shape_t s = w_box_shape(vadd(pos, V(0, 0, -10)), V(85, 85, 10), 0);
            p->shape = w_add_dynamic(&s);
            return p;
        }
    return NULL;
}

door_t *spawn_door(const char *id, vec3 c, vec3 half, float yaw)
{
    for (int i = 0; i < MAX_DOORS; i++)
        if (!doors[i].alive) {
            door_t *d = &doors[i];
            *d = (door_t){ .alive = true, .pos = c, .half = half, .yaw = yaw };
            strncpy(d->id, id, sizeof d->id - 1);
            shape_t s = w_box_shape(c, half, yaw);
            d->shape = w_add_dynamic(&s);
            return d;
        }
    return NULL;
}

void door_open(const char *id)
{
    for (int i = 0; i < MAX_DOORS; i++)
        if (doors[i].alive && !doors[i].open && !strcmp(doors[i].id, id)) {
            doors[i].open = true;
            shape_t *s = w_dynamic(doors[i].shape);
            if (s) s->flags |= SF_OFF;
            sfx_at(SFX_FORCEFIELD, doors[i].pos, 1);
            fx_spawn(FX_BURST, doors[i].pos, C3(0.8f, 0.5f, 1), 3);
        }
}

void spawn_ship(vec3 pos)
{
    ship = (ship_t){ .alive = true, .home = pos, .pos = pos, .shot = 2 };
}

void fx_spawn(fx_kind type, vec3 at, col3 color, float size)
{
    int slot = -1;
    float oldest = -1;
    for (int i = 0; i < MAX_FX; i++) {
        if (!fxs[i].alive) { slot = i; break; }
        if (fxs[i].age / fxs[i].life > oldest) { oldest = fxs[i].age / fxs[i].life; slot = i; }
    }
    static const float life[] = { 0.5f, 0.35f, 0.3f, 0.18f, 0.7f, 1 };
    fxs[slot] = (fx_t){ .alive = true, .type = type, .pos = at, .color = color, .size = size, .life = life[type], .seed = rand() };
}

void fx_tracer(vec3 from, vec3 to, col3 color)
{
    fx_spawn(FX_TRACER, from, color, 1);
    for (int i = 0; i < MAX_FX; i++)
        if (fxs[i].alive && fxs[i].type == FX_TRACER && fxs[i].age == 0 && vdist(fxs[i].pos, from) < 1) fxs[i].to = to;
}

// ---------------------------------------------------------------- queries

repair_t *repair_near(void)
{
    vec3 p = player.body.pos;
    for (int i = 0; i < MAX_REPAIRS; i++) {
        repair_t *r = &repairs[i];
        if (!r->alive || r->fixed || !r->enabled) continue;
        if (vdist2d(r->pos, p) < (r->big ? 300 : 170) && fabsf(r->pos.z + (r->big ? 100 : 40) - p.z) < 160) return r;
    }
    return NULL;
}

int find_npc(const char *id)
{
    for (int i = 0; i < MAX_NPCS; i++)
        if (npcs[i].alive && !strcmp(npcs[i].id, id)) return i;
    return -1;
}

// ---------------------------------------------------------------- Leo's quips

static const line_t quips_fluff[] = {
    { WHO_FLUFF, "*chirp!*" }, { WHO_FLUFF, "*chirrup chirrup*" }, { WHO_FLUFF, "*happy squeak*" }, { WHO_FLUFF, "*sniff sniff... chirp?*" },
};
static const line_t quips_5[] = {
    { WHO_LEO, "It's so green here. Like a salad, but you can walk in it." },
    { WHO_LEO, "Everyone's so friendly. And they have bowls! Bowls are great for soup." },
    { WHO_LEO, "I wonder what else lives in that forest..." },
};
static const line_t quips_7[] = {
    { WHO_LEO, "Sparky, I just saw myself walk past. Except older. And with a beard." },
    { WHO_LEO, "Does time feel... stretchy to you?" },
    { WHO_LEO, "I'm average in every timeline, aren't I. Just checking." },
};
static const line_t quips_9[] = {
    { WHO_LEO, "The air tastes like colours, Sparky. Is that normal?" },
    { WHO_LEO, "I think that island just waved at me." },
    { WHO_LEO, "Fluffernutter loves it here. Look at him bounce!" },
};
static const line_t quips_10[] = {
    { WHO_LEO, "These robots don't seem to like us very much, Sparky." },
    { WHO_LEO, "Your old teacher has a really nice space station. Evil, but nice." },
    { WHO_LEO, "When we get out of here, I'm making soup. A big pot. For everyone." },
};
static const line_t quips_1[] = {
    { WHO_LEO, "Do we have to stop somewhere? I'm getting hungry. Soup hungry." },
    { WHO_LEO, "These hats are something else, huh Sparky?" },
    { WHO_LEO, "I'm just along for the ride, buddy. Lead the way." },
    { WHO_LEO, "Hey Sparky, do you think they have soup here? Space soup?" },
    { WHO_LEO, "I could get used to velcro parties." },
    { WHO_LEO, "You know, for a sketchy planet, the people are pretty nice." },
};

void buddy_quip_lines(creature_t kind, int chapter, const line_t **lines, int *n)
{
#define SET(a) do { *lines = a; *n = sizeof(a) / sizeof(a[0]); } while (0)
    if (kind == CR_FLUFF) { SET(quips_fluff); return; }
    switch (chapter) {
    case 5: SET(quips_5); break;
    case 7: case 8: SET(quips_7); break;
    case 9: SET(quips_9); break;
    case 10: SET(quips_10); break;
    default: SET(quips_1); break;
    }
#undef SET
}

// ---------------------------------------------------------------- updating

static bool pods_try_slam_at(vec3 where);

static void update_pickup(pickup_t *p, float dt)
{
    if (!p->active) return;
    p->time += dt;
    bool big = p->type != PK_CATNIP;
    if (p->type == PK_SPRITE && playing()) {
        // run away from Sparky, darting sideways at the edge of its patch
        vec3 away = vsub(p->home, player.body.pos);
        away.z = 0;
        if (vlen(away) < 620) {
            vec3 dir = vadd(vnorm(away), vmul(V(sinf(p->time * 3), cosf(p->time * 2.3f), 0), 0.4f));
            vec3 next = vmad(p->home, vnorm(dir), 430 * dt);
            if (vdist2d(next, p->origin) > 460) {   // (over the island, not out past its edge)
                vec3 in = vnorm2d(vsub(p->origin, p->home));
                dir = vadd(vmul(vcross(V(0, 0, 1), in), sinf(p->time * 0.7f) > 0 ? 1 : -1), vmul(in, 0.6f));
            }
            p->home = vmad(p->home, vnorm(dir), 430 * dt);
        }
    }
    p->pos = vadd(p->home, V(0, 0, sinf(p->time * 2.5f) * (big ? 10 : 6)));
    bool got = false;
    for (int i = 0; i < PAWNS && playing() && !got; i++) {
        body_t *b = pawn_body(i);
        if (!b) continue;
        // (Leo's a tall one: anywhere from his knees to his shoulders)
        float d = i == 0 ? vdist(b->pos, p->pos) : seg_dist(p->pos, V(b->pos.x, b->pos.y, body_feet(b) + 44), V(b->pos.x, b->pos.y, body_top(b) - 40));
        got = d < (big ? 135 : 95) + ((i == 0 ? riding() : leo_riding()) ? b->radius : 0);   // (a vehicle's bigger than a cat)
        coop.picker = i;
    }
    if (got) {
        p->active = false;
        p->alive = false;
        fx_spawn(FX_BURST, p->pos, p->type == PK_CATNIP ? C3(0.4f, 1, 0.3f) : C3(1, 0.9f, 0.4f), big ? 1.5f : 0.8f);
        on_pickup(p);
    }
}

static void update_npc(npc_t *n, float dt)
{
    if (n->along) {
        // co-op: the story's Leo goes wherever player 2's Leo goes (so Sparky can still talk to him)
        if (coop.buddy >= 0 && buddies[coop.buddy].alive) {
            body_t *b = &buddies[coop.buddy].body;
            npc_set_pos(n, pawn_feet(b));
            n->yaw = b->yaw;
        }
        return;
    }
    n->time += dt;
    n->talk_time = maxf(0, n->talk_time - dt);
    pose_t pose = { .talk = n->talk_time };
    float want = n->home_yaw;
    if (n->talk && vdist(player.body.pos, n->pos) < 700) want = vec_yaw(vsub(player.body.pos, n->pos));
    n->rig.base_z = -n->half;
    if (n->dance) {
        // the velcro party: bounce, sway, wave
        want = n->home_yaw + sinf(n->time * 1.7f) * 60;
        pose.speed = 200 + 150 * sinf(n->time * 3);
        pose.attack = fmodf(n->time * 0.6f, 1);
        n->rig.base_z = -n->half + fabsf(sinf(n->time * 6)) * 12;
    }
    n->yaw = fixed_turn(n->yaw, want, 240 * dt);
    rig_animate(&n->rig, dt, &pose);
}

// "I took a shortcut." Poof, there he is: beside Sparky, on a floor, in his sight
vec3 spot_beside(const body_t *a, float yaw, float half, float drop)
{
    vec3 P = a->pos;
    vec3 side = yaw_vec(yaw + 90), back = vmul(yaw_vec(yaw), -1);
    vec3 tries[5] = { vmul(side, 220), vmul(side, -220), vmul(vadd(side, back), 160), vmul(vsub(back, side), 160), vmul(back, 200) };
    vec3 dest = vadd(P, V(0, 0, 60));
    // (on something that moves: right where he is, or it'd be gone by the time he lands)
    if (!a->falling && w_dynamic(a->floor)) return V(P.x, P.y, body_feet(a) + half + 5);
    const int SPOTS = 5 + 16;
    for (int i = 0; i < SPOTS * 2; i++) {
        // (all round, closer in: on something small; and if nowhere's got room to stand, anywhere at all)
        int k = i % SPOTS;
        vec3 t = vadd(vadd(P, k < 5 ? tries[k] : vmul(yaw_vec(yaw + k * 45), k < 13 ? 120 : 60)), V(0, 0, 60));
        float z;
        if (w_floor(t, i < SPOTS ? 1 : 10, t.z - drop, t.z, &z) < 0 || z < theme.kill_z || w_ray(P, t, 0, false) < 1) continue;
        bool ok = true;
        for (int c = 0; c < 4 && i < SPOTS && ok; c++) {
            float zc;
            ok = w_floor(vadd(t, vmul(yaw_vec(c * 90), 50)), 1, z - 40, z + 40, &zc) >= 0;
        }
        for (int c = 0; c < MAX_TELEPORTERS && ok; c++) ok = !teleporters[c].alive || vdist2d(teleporters[c].pos, t) > 140 || fabsf(teleporters[c].pos.z - z) > 200;
        if (ok) { dest = t; break; }
    }
    // (the body's middle, not its feet: a tall Leo needs lifting clear of the floor)
    dest.z = maxf(dest.z, body_feet(a) + half + 5);
    return dest;
}

void buddy_poof_to_sparky(buddy_t *b)
{
    b->tele_cd = 2;
    fx_spawn(FX_POOF, b->body.pos, C3(0.8f, 0.8f, 1), 1);
    vec3 dest = spot_beside(&player.body, cams[0].yaw, b->body.half, 400);
    body_teleport(&b->body, dest);
    b->body.yaw = player.body.yaw;
    fx_spawn(FX_POOF, dest, C3(0.8f, 0.8f, 1), 1);
    sfx_at(SFX_POOF, dest, 0.6f);
    b->stuck_time = 0;
}

static void update_buddy(buddy_t *b, int index, float dt)
{
    if (coop_drives(index)) { coop_buddy_update(b, dt); return; }
    if (riding() && b->kind == CR_LEO) { coop_leo_out(); return; }   // (pad 2's come out, in the middle of a race)
    b->talk_time = maxf(0, b->talk_time - dt);
    b->body.gravity = theme.gravity;
    if (playing()) {
        // trail a little to one side, so two friends don't stand in each other (and a bit ahead
        // of him, out of the camera's line of sight)
        vec3 P = player.body.pos;
        vec3 spot = vadd(vmad(P, yaw_vec(cams[0].yaw + 90), b->side * 1.4f), vmul(yaw_vec(cams[0].yaw), b->side != 0 ? 120 : 0));
        vec3 to = vsub(spot, b->body.pos);
        float dist = vlen2d(to);
        if (dist > 260) {
            body_input(&b->body, vnorm2d(to), clampf((dist - 200) / 300, 0.4f, 1));
            b->idle = 0;
        } else {
            b->idle += dt;
        }
        bool stuck = (dist > 450 && body_speed2d(&b->body) < 80) || fabsf(to.z) > 350;
        b->stuck_time = stuck ? b->stuck_time + dt : 0;
        // fell in: his middle is below the bog / out of the world
        bool fell = body_feet(&b->body) < theme.kill_z;
        b->tele_cd = maxf(0, b->tele_cd - dt);
        if ((dist > 2600 || b->stuck_time > 3 || fell) && b->tele_cd <= 0 && !player.body.falling) buddy_poof_to_sparky(b);
        if (b->idle > 14) {
            b->idle = -10;
            const line_t *lines;
            int n;
            buddy_quip_lines(b->kind, game.chapter, &lines, &n);
            const line_t *l = &lines[b->next_quip % n];
            radio(l->who, l->text);
            if (b->kind == CR_FLUFF) {
                sfx_at(SFX_CHIRP, b->body.pos, 1);
                b->idle = -20;
            }
            b->next_quip++;
            b->talk_time = 3;
        }
        body_update(&b->body, dt);
        // (friends don't block Sparky)
        (void)index;
    }
    pose_t pose = { .speed = body_speed2d(&b->body), .air = b->body.falling, .vz = b->body.vel.z, .talk = b->talk_time };
    rig_animate(&b->rig, dt, &pose);
}

static bool stood_on(const mover_t *m)
{
    for (int i = 0; i < PAWNS; i++) {
        body_t *b = pawn_body(i);
        if (b && !b->falling && b->floor == m->shape) return true;
    }
    return false;
}

#define BLINK_ON 0.6f   // how much of its beat a blinking platform's there for

static void update_mover(mover_t *m, float dt)
{
    m->time += dt;
    float T = 2 * PI * m->time / m->period;
    vec3 old = m->pos;
    switch (m->move) {
    case MV_LINEAR: m->pos = vmad(m->start, m->offset, 0.5f - 0.5f * cosf(T)); break;
    case MV_SPIN: break;
    case MV_BOB: m->pos = vmad(m->start, m->offset, sinf(T)); break;
    case MV_SINKER: {
        body_t *l = pawn_body(1);
        bool on = (!player.body.falling && player.body.floor == m->shape) || (l && !l->falling && l->floor == m->shape);
        m->sink = clampf(m->sink + (on ? dt * 0.7f : -dt * 0.5f), 0, 1);
        m->pos = vadd(vsub(m->start, V(0, 0, m->sink * m->offset.z)), V(0, 0, sinf(T) * 6));
        break;
    }
    case MV_FLOAT:
        // rises as the gravity fails (chapter 4 sets how far)
        m->sink = finterp(m->sink, game.float_amount, dt, 0.8f);
        m->pos = vadd(vmad(m->start, m->offset, m->sink), V(0, 0, sinf(T) * 15 * m->sink));
        m->pitch = sinf(T * 0.7f) * 4 * m->sink;
        m->roll = cosf(T * 0.6f) * 4 * m->sink;
        break;
    case MV_CIRCLE:
        m->pos = vadd(m->start, V(cosf(T) * m->offset.x, sinf(T) * (m->offset.y ? m->offset.y : m->offset.x), sinf(T * 2) * m->offset.z));
        break;
    case MV_CRUMBLE: {
        // (sink: how long it's been giving way)
        bool on = stood_on(m);
        if (m->sink > 0 || on) m->sink += dt;
        const float hold = 0.75f;
        if (on && m->sink <= dt) sfx_at(SFX_CLANG, m->pos, 0.3f);
        bool gone = m->sink > hold;
        if (gone && !m->gone) { sfx_at(SFX_LAND, m->pos, 0.6f); fx_spawn(FX_POOF, m->pos, C3(0.7f, 0.65f, 0.6f), 1.2f); }
        m->gone = gone;
        float f = m->sink - hold;
        m->pos = gone ? vsub(m->start, V(0, 0, f * f * 900)) : vadd(m->start, V(0, 0, m->sink > 0 ? sinf(m->sink * 70) * 4 : 0));
        if (m->sink > hold + m->period) { m->sink = 0; m->gone = false; m->pos = m->start; old = m->pos; }
        break;
    }
    case MV_BLINK: m->gone = fmodf(m->time, m->period) > m->period * BLINK_ON; break;
    case MV_SWITCHED: m->gone = game.switch_t[clampi((int)m->offset.x, 0, MAX_SWITCHES - 1)] <= 0; break;
    }
    shape_t *s = w_dynamic(m->shape);
    if (s && m->move >= MV_CRUMBLE) s->flags = (s->flags & ~SF_OFF) | (m->gone ? SF_OFF : 0);
    if (s && !(m->move == MV_CRUMBLE && m->gone)) {
        s->c = m->pos;
        s->move = vsub(m->pos, old);
        w_dynamic_moved(m->shape);
    }
}

static void update_hazard(hazard_t *h, float dt)
{
    if (!playing()) return;
    h->time += dt;
    vec3 me = h->pos;
    // what it does this frame (sounds, the laser going off), then what that does to each of them
    bool blast = false;
    switch (h->type) {
    case HZ_LASER: {
        const float warn = 1.4f;
        if (h->time >= warn && !h->on && !h->done) {
            h->on = true;
            blast = true;
            fx_spawn(FX_BURST, vadd(me, V(0, 0, 30)), C3(1, 0.4f, 0.2f), 3);
            sfx_at(SFX_LASERBLAST, me, 1);
            shake_near(me, 2000, 12);
        } else if (h->on && h->time > warn + 0.4f) {
            h->alive = false;
            return;
        }
        break;
    }
    case HZ_SPARKS: {
        bool was = h->on;
        h->on = fmodf(h->time, h->period) < h->period * 0.5f;
        if (h->on && !was) sfx_at(SFX_ZAP, vmad(me, h->offset, 0.5f), 0.7f);
        h->flicker += dt;
        if (h->flicker > 0.06f) { h->flicker = 0; h->seed = rand(); }
        break;
    }
    case HZ_STEAM: {
        bool was = h->on;
        h->on = fmodf(h->time, h->period) < h->period * 0.6f;
        if (h->on && !was) sfx_at(SFX_STEAM, me, 0.6f);
        h->scale = finterp(h->scale, h->on ? 1 : 0, dt, h->on ? 10 : 4);
        break;
    }
    case HZ_SHOCKWAVE:
        if (h->time > 1.6f) { h->alive = false; return; }
        break;
    case HZ_METEOR: {
        const float warn = 1.7f;
        if (h->time >= warn && !h->on && !h->done) {
            h->on = true;
            blast = true;
            fx_spawn(FX_BURST, vadd(me, V(0, 0, 30)), C3(1, 0.5f, 0.15f), 3.5f);
            fx_spawn(FX_POOF, vadd(me, V(0, 0, 20)), C3(0.5f, 0.4f, 0.35f), 2.5f);
            sfx_at(SFX_EXPLOSION, me, 0.9f);
            shake_near(me, 2500, 12);
        } else if (h->on && h->time > warn + 0.3f) {
            h->alive = false;
            return;
        }
        break;
    }
    default: break;
    }
    for (int i = 0; i < PAWNS; i++) {
        body_t *b = pawn_body(i);
        if (!b) continue;
        vec3 P = b->pos, feet = pawn_feet(b);
        switch (h->type) {
        case HZ_LASER:
            if (blast && vdist2d(feet, me) < 190 && feet.z < me.z + 250) pawn_hurt(i, 1, me);
            break;
        case HZ_METEOR:
            if (blast && vdist2d(feet, me) < 230 + b->radius * 0.5f && feet.z < me.z + 300) pawn_hurt(i, 1, me);
            break;
        case HZ_SPARKS:
            if (h->on && seg_dist(P, me, vadd(me, h->offset)) < 85) pawn_hurt(i, 1, vmad(me, h->offset, 0.5f));
            break;
        case HZ_STEAM:
            if (h->on && vdist2d(feet, me) < 110 && feet.z > me.z - 20 && feet.z < me.z + h->offset.z) pawn_bounce(i, 1300, false);
            break;
        case HZ_RIFT: {
            float k = 0.5f - 0.5f * cosf(2 * PI * h->time / h->period);
            vec3 orb = vmad(me, h->offset, k);
            if (vdist(P, orb) < 85) pawn_hurt(i, 1, orb);
            break;
        }
        case HZ_GRAVITY:
            if (vdist(P, me) < h->offset.x) pawn_zone_gravity(i, 0.3f);
            break;
        case HZ_LIFT:
            if (vdist2d(feet, me) < 110 && feet.z > me.z - 20 && feet.z < me.z + h->offset.z) pawn_bounce(i, 750, false);
            break;
        case HZ_SHOCKWAVE: {
            float R = 100 + 800 * h->time;
            if (!(h->hit & (1 << i)) && fabsf(vdist2d(feet, me) - R) < 55 && feet.z < me.z + 45) {
                pawn_hurt(i, 1, me);
                h->hit |= 1 << i;
            }
            break;
        }
        case HZ_SWEEP: {
            // a laser fence across from pos to pos + (0, offset.y), sweeping along X by offset.x: jump it
            float k = 0.5f - 0.5f * cosf(2 * PI * h->time / h->period);
            float x = me.x + h->offset.x * k;
            bool inside = feet.y > me.y && feet.y < me.y + h->offset.y;
            if (inside && fabsf(P.x - x) < b->radius + 8 && feet.z < me.z + 55) pawn_hurt(i, 1, V(x, P.y, me.z));
            break;
        }
        }
    }
}

static bool pods_try_slam_at(vec3 where)
{
    for (int i = 0; i < MAX_PODS; i++) {
        pod_t *p = &pods[i];
        if (!p->alive || p->loose) continue;
        vec3 top = vadd(p->pos, V(0, 0, 232));
        if (vdist2d(where, top) > 140 || fabsf(where.z - top.z) > 90) continue;
        if (--p->clamps > 0) {
            fx_spawn(FX_SPARKS, top, C3(1, 0.7f, 0.3f), 3);
            sfx_at(SFX_CLANG, top, 1);
            shake_all(6);
            message("THE CLAMP'S CRACKED! ONCE MORE!", C3(1, 0.85f, 0.3f));
            return true;
        }
        p->loose = true;
        p->vel = vadd(vmul(p->out, 500), V(0, 0, 700));
        shape_t *s = w_dynamic(p->shape);
        if (s) s->flags |= SF_OFF;
        fx_spawn(FX_BURST, top, C3(1, 0.6f, 0.2f), 3);
        sfx_at(SFX_EXPLOSION, top, 1);
        shake_all(10);
        input_rumble(0.4f);
        on_pod_detached(p);
        return true;
    }
    return false;
}

bool pods_try_slam(vec3 where) { return pods_try_slam_at(where); }

void actors_update(float dt)
{
    arena_update(dt);
    tele_cooldown = maxf(0, tele_cooldown - dt);
    leo_tele_cooldown = maxf(0, leo_tele_cooldown - dt);
    for (int i = 0; i < MAX_MOVERS; i++)
        if (movers[i].alive) update_mover(&movers[i], dt);
    for (int i = 0; i < MAX_PICKUPS; i++)
        if (pickups[i].alive) update_pickup(&pickups[i], dt);
    for (int i = 0; i < MAX_NPCS; i++)
        if (npcs[i].alive) update_npc(&npcs[i], dt);
    for (int i = 0; i < MAX_BUDDIES; i++)
        if (buddies[i].alive) update_buddy(&buddies[i], i, dt);
    for (int i = 0; i < MAX_HAZARDS; i++)
        if (hazards[i].alive) update_hazard(&hazards[i], dt);
    vec3 P = player.body.pos, feet = player_feet();
    bool can = playing() && !player.down;
    // checkpoints
    for (int i = 0; i < MAX_CHECKPOINTS; i++) {
        checkpoint_t *c = &checkpoints[i];
        if (!c->alive) continue;
        c->time += dt;
        if (!c->lit && can && vdist(P, vadd(c->pos, V(0, 0, 50))) < 170) {
            c->lit = true;
            player_set_checkpoint(vadd(vmad(c->pos, yaw_vec(c->yaw), 120), V(0, 0, 60)), c->yaw);
            fx_spawn(FX_BURST, vadd(c->pos, V(0, 0, 180)), C3(0.3f, 0.9f, 1), 1.5f);
            on_checkpoint();
        }
    }
    // goals
    for (int i = 0; i < MAX_GOALS; i++) {
        goal_t *g = &goals[i];
        if (!g->alive || !g->active) continue;
        g->time += dt;
        if (can && vdist2d(P, g->pos) < g->radius && fabsf(feet.z - g->pos.z) < 200) {
            g->active = false;
            on_goal(g);
        }
    }
    // conduits: broken ones flicker and spit sparks; held B welds them
    for (int i = 0; i < MAX_REPAIRS; i++) {
        repair_t *r = &repairs[i];
        if (!r->alive || r->fixed) continue;
        r->time += dt;
        vec3 hot = vadd(r->pos, xf_dir(&(xf_t){ yaw_vec(r->yaw), yaw_vec(r->yaw + 90), V(0, 0, 1), V(0, 0, 0) }, r->big ? V(155, 0, 190) : V(0, 0, 70)));
        bool welding = player.welding && repair_near() == r;
        r->spark -= dt;
        if (r->spark <= 0) {
            r->spark = welding ? 0.12f : frange(0.6f, 1.6f);
            fx_spawn(FX_SPARKS, hot, welding ? C3(0.6f, 0.85f, 1) : C3(1, 0.6f, 0.2f), welding ? 1.2f : 0.7f);
            if (welding) sfx_at(SFX_WELD, hot, 0.5f);
        }
        if (welding && playing()) {
            r->progress += dt / (r->big ? 4 : 2.2f);
            if (r->progress >= 1) {
                r->progress = 1;
                r->fixed = true;
                fx_spawn(FX_BURST, hot, C3(0.3f, 1, 0.4f), 2);
                on_repaired(r);
            }
        }
    }
    // pods
    for (int i = 0; i < MAX_PODS; i++) {
        pod_t *p = &pods[i];
        if (!p->alive) continue;
        p->time += dt;
        if (p->loose) {
            p->pos = vmad(p->pos, p->vel, dt);
            p->rot = vadd(p->rot, vmul(V(90, 40, 70), dt));
            if (p->time > 30 || p->pos.z > 6000) p->alive = false;
        }
    }
    // the pirate ship cruising alongside, Leo's shots hitting it
    if (ship.alive) {
        ship.time += dt;
        if (ship.gone) ship.pos.x -= 12000 * dt;
        else {
            ship.pos = vadd(ship.home, V(sinf(ship.time * 0.21f) * 600, sinf(ship.time * 0.13f) * 300, sinf(ship.time * 0.5f) * 120));
            ship.pitch = sinf(ship.time * 0.4f) * 2;
            ship.roll = sinf(ship.time * 0.5f) * 4;
            if (playing() && !vzero(turret_pos)) {
                ship.shot -= dt;
                if (ship.shot <= 0) {
                    ship.shot = frange(0.35f, 1.2f);
                    vec3 target = vadd(ship.pos, V(frange(-1200, 1200), -360, frange(-150, 300)));
                    fx_tracer(turret_pos, target, C3(0.4f, 1, 0.5f));
                    fx_spawn(FX_BURST, target, C3(1, 0.6f, 0.2f), 3);
                    sfx_at(SFX_GUN, turret_pos, 0.35f);
                }
            }
        }
    }
    // wormholes
    for (int i = 0; i < MAX_TELEPORTERS; i++) {
        teleporter_t *t = &teleporters[i];
        if (!t->alive) continue;
        t->time += dt;
        // (Leo can go through by himself)
        body_t *l = pawn_body(1);
        if (l && playing() && leo_tele_cooldown <= 0 && vdist2d(l->pos, t->pos) < 100 && fabsf(body_feet(l) - t->pos.z) < 120) {
            for (int k = 0; k < MAX_TELEPORTERS; k++) {
                teleporter_t *o = &teleporters[k];
                if (k == i || !o->alive || strcmp(o->id, t->id)) continue;
                leo_tele_cooldown = 1.5f;
                fx_spawn(FX_POOF, l->pos, C3(0.7f, 0.5f, 1), 1.5f);
                body_teleport(l, vadd(vmad(o->pos, yaw_vec(o->yaw), 170), V(0, 0, 80 + l->half - 44)));
                l->yaw = o->yaw;
                camera_place(1, l->pos, l->yaw);
                fx_spawn(FX_POOF, l->pos, C3(0.7f, 0.5f, 1), 1.5f);
                sfx_at(SFX_PORTAL, l->pos, 1);
                break;
            }
        }
        if (!can || tele_cooldown > 0) continue;
        if (vdist2d(P, t->pos) < 100 && fabsf(feet.z - t->pos.z) < 120) {
            for (int k = 0; k < MAX_TELEPORTERS; k++) {
                teleporter_t *o = &teleporters[k];
                if (k == i || !o->alive || strcmp(o->id, t->id)) continue;
                tele_cooldown = 1.5f;
                fx_spawn(FX_POOF, P, C3(0.7f, 0.5f, 1), 1.5f);
                player_place(vadd(vmad(o->pos, yaw_vec(o->yaw), 170), V(0, 0, 80)), o->yaw);
                fx_spawn(FX_POOF, player.body.pos, C3(0.7f, 0.5f, 1), 1.5f);
                sfx(SFX_PORTAL, 1);
                break;
            }
        }
    }
    // the quantum tiles
    for (int i = 0; i < MAX_PADS; i++) {
        floorpad_t *p = &pads[i];
        if (!p->alive || !playing()) continue;
        vec3 d = vsub(feet, p->pos);
        bool now = fabsf(d.x) < 85 && fabsf(d.y) < 85 && d.z > -5 && d.z < 30;
        if (p->index >= SWITCH_PAD) {
            // a floor switch: on for a while (its lamp's out meanwhile)
            int n = clampi(p->index - SWITCH_PAD, 0, MAX_SWITCHES - 1);
            for (int k = 0; k < PAWNS; k++) {
                body_t *b = pawn_body(k);
                if (!b) continue;
                vec3 q = vsub(pawn_feet(b), p->pos);
                now |= fabsf(q.x) < 85 && fabsf(q.y) < 85 && q.z > -5 && q.z < 30;
            }
            if (now && !p->on) { sfx_at(SFX_BEEP, p->pos, 1); shake_near(p->pos, 800, 3); }
            if (now) game.switch_t[n] = p->time;
            p->lit = game.switch_t[n] <= 0;
        } else if (now && !p->on && !p->locked) on_pad_step(p);
        p->on = now;
    }
    for (int i = 0; i < MAX_SWITCHES; i++) {
        float was = game.switch_t[i];
        if (!playing() || was <= 0) continue;
        game.switch_t[i] = maxf(0, was - dt);
        if ((int)(was * 2) != (int)(game.switch_t[i] * 2) && was < 3) sfx(SFX_MENUMOVE, 0.6f);   // (running out)
    }
    // doors
    for (int i = 0; i < MAX_DOORS; i++)
        if (doors[i].alive) doors[i].k = clampf(doors[i].k + (doors[i].open ? dt : -dt) * 2, 0, 1);
    // effects
    for (int i = 0; i < MAX_FX; i++) {
        fx_t *f = &fxs[i];
        if (!f->alive) continue;
        f->age += dt;
        if (f->type == FX_POOF) f->pos.z += 40 * dt;
        if (f->type == FX_SPARKS) f->pos.z -= 200 * dt;
        if (f->age >= f->life) f->alive = false;
    }
}

// ---------------------------------------------------------------- drawing

static T3DViewport const *cull_vp;
static vec3 cull_eye;
static float cull_far;
static int view_pawn;
static uint16_t view_frame[2];
static float reach = 1;   // how far off things are drawn (x): on half a screen they're smaller
static vec3 view_focus;

void actors_view(int pawn, vec3 focus)
{
    view_pawn = pawn;
    view_focus = focus;
    view_frame[pawn]++;
    reach = coop_split() ? 0.65f : 1;
}

static bool visible(vec3 p, float r)
{
    vec3 d = vsub(p, cull_eye);
    if (vdot(d, d) > sq(cull_far + r)) return false;
    T3DVec3 c = {{ p.x * LEVEL_SCALE, p.z * LEVEL_SCALE, p.y * LEVEL_SCALE }};
    return t3d_frustum_vs_sphere(&cull_vp->viewFrustum, &c, r * LEVEL_SCALE);
}

// small things aren't drawn beyond where they'd be a pixel or two
static bool too_far(vec3 p, float d) { return vdot(vsub(p, cull_eye), vsub(p, cull_eye)) > d * d; }

// someone behind a wall: the lines to their head, middle and feet are all blocked
static bool hidden_from_eye(vec3 feet, float height)
{
    for (int k = 0; k < 3; k++) {
        vec3 p = vadd(feet, V(0, 0, height * (0.1f + 0.4f * k)));
        if (w_ray(cull_eye, p, 0, true) >= 0.98f) return false;
    }
    return true;
}

// (three rays for each of a crowd add up: an eighth of them are looked at each frame)
static bool npc_hidden(int i)
{
    static uint8_t hidden[2][MAX_NPCS];
    static uint16_t seen[2][MAX_NPCS];   // (when last looked at)
    const npc_t *n = &npcs[i];
    uint16_t now = view_frame[view_pawn], *t = &seen[view_pawn][i];
    if ((uint16_t)(now - *t) >= 12 || ((now + i) & 7) == 0) {
        hidden[view_pawn][i] = hidden_from_eye(vsub(n->pos, V(0, 0, n->half)), n->rig.height * n->rig.scale);
        *t = now;
    }
    return hidden[view_pawn][i];
}

static void model(rspq_block_t *b, xf_t x, col3 tint)
{
    draw_mode(DRAW_MODEL);
    draw_tint(tint, C3(0, 0, 0));
    draw_block(b, &x);
}

static void glow(rspq_block_t *b, xf_t x, col3 c, float intensity)
{
    if (!b || intensity <= 0.01f) return;
    draw_mode(DRAW_GLOW);
    draw_glow(c, clampf(intensity, 0, 1));
    draw_block(b, &x);
}

// a glowing box from a to b, w across
static void glow_bar(vec3 a, vec3 b, float w, col3 c, float intensity)
{
    vec3 d = vsub(b, a);
    float len = vlen(d);
    if (len < 1) return;
    xf_t x = xf_rot(vmad(a, d, 0.5f), vec_pitch(d), vec_yaw(d), 0);
    glow(pm.box, xf_scale(x, V(len * 0.5f, w, w)), c, intensity);
}

#ifdef DEV_CHAPTER
static float prof_ms[6];
static int prof_n[6], prof_frames;
#define PROF(k) do { uint32_t _t = TICKS_READ(); prof_ms[k] += TICKS_DISTANCE(prof_t, _t) * 1000.0f / TICKS_PER_SECOND; prof_t = _t; } while (0)
#else
#define PROF(k) do { } while (0)
#endif

void actors_draw(const T3DViewport *vp, vec3 eye, float far)
{
    cull_vp = vp;
    cull_eye = eye;
    cull_far = far;
#ifdef DEV_CHAPTER
    uint32_t prof_t = TICKS_READ();
    if (++prof_frames == 30) {
        debugf("    things: pickups %.1f (%d) npcs %.1f (%d) buddies %.1f movers %.1f rest %.1f\n", prof_ms[0] / 30, prof_n[0] / 30,
               prof_ms[1] / 30, prof_n[1] / 30, prof_ms[2] / 30, prof_ms[3] / 30, prof_ms[4] / 30);
        memset(prof_ms, 0, sizeof prof_ms);
        memset(prof_n, 0, sizeof prof_n);
        prof_frames = 0;
    }
#endif
    for (int i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &pickups[i];
        if (!p->alive || !p->active || !pm.pick[p->type] || too_far(p->pos, (p->type == PK_CATNIP ? 3500 : 6000) * reach) || !visible(p->pos, 60)) continue;
        bool big = p->type != PK_CATNIP;
        model(!big && too_far(p->pos, 1600 * reach) ? pm.nip_far : pm.pick[p->type], xf_rot(p->pos, 0, p->time * (big ? 90 : 160), 0), w_model_tint(p->pos));
#ifdef DEV_CHAPTER
        prof_n[0]++;
#endif
    }
    PROF(0);
    for (int i = 0; i < MAX_NPCS; i++) {
        npc_t *n = &npcs[i];
        if (!n->alive || n->along || too_far(n->pos, 7000 * reach) || !visible(n->pos, n->rig.height)) continue;
        if (too_far(n->pos, 1200) && npc_hidden(i)) continue;
        draw_mode(DRAW_MODEL);
        col3 t = n->rig.tint;
        n->rig.tint = cmul3(t, w_model_tint(n->pos));
        rig_draw(&n->rig, n->pos, n->yaw);
        n->rig.tint = t;
#ifdef DEV_CHAPTER
        prof_n[1]++;
#endif
    }
    PROF(1);
    for (int i = 0; i < MAX_BUDDIES; i++) {
        buddy_t *b = &buddies[i];
        if (!b->alive || !visible(b->body.pos, 120)) continue;
        if (leo_riding() && coop_drives(i)) continue;   // (in his kart, or his rocket: ride_draw)
        // (right up against the camera he'd fill the screen: the camera looks through him. His own
        // has to be closer than that)
        if (body_dist(&b->body, cull_eye) < (view_pawn == 1 && coop_drives(i) ? 45 : 110)) continue;
        draw_mode(DRAW_MODEL);
        b->rig.tint = w_model_tint(b->body.pos);
        rig_draw(&b->rig, b->body.pos, b->body.yaw);
        if (coop_drives(i) && coop.ammo > 0 && !b->rig.hidden) bazooka_draw(b->body.pos, b->body.yaw, b->body.half, true);
    }
    PROF(2);
    for (int i = 0; i < MAX_MOVERS; i++) {
        mover_t *m = &movers[i];
        if (!m->alive || too_far(m->pos, coop_split() ? 5000 : 8000) || !visible(m->pos, vlen(m->half))) continue;
        // a platform drifting between the camera and whoever it's on is seen through (the camera
        // doesn't dodge them: they'd make it jump)
        bool ghost = w_crosses(m->shape, cull_eye, view_focus, 20);
        if (m->gone) {
            // falling away (for a moment), or only a hint of where it'll be back
            if (m->move != MV_CRUMBLE || m->sink > 2) continue;
            ghost = true;
        } else if (m->move == MV_BLINK && fmodf(m->time, m->period) > m->period * (BLINK_ON - 0.16f)) {
            ghost = fmodf(m->time, 0.16f) < 0.08f;   // (about to go)
        } else if (m->move == MV_SWITCHED && game.switch_t[clampi((int)m->offset.x, 0, MAX_SWITCHES - 1)] < 1.5f) {
            ghost = fmodf(game.real_time, 0.2f) < 0.1f;
        }
        draw_mode(ghost ? DRAW_GHOST : DRAW_TEX);
        if (ghost) draw_glow(WHITE, 0.4f);
        xf_t x = xf_rot(m->pos, m->pitch, 0, m->roll);
        draw_block(m->block, &x);
    }
    PROF(3);
    for (int i = 0; i < MAX_HAZARDS; i++) {
        hazard_t *h = &hazards[i];
        if (!h->alive) continue;
        if (h->type == HZ_SPARKS && visible(h->pos, vlen(h->offset) + 50)) {
            model(pm.sparks_posts, xf_at(h->pos), WHITE);
            model(pm.sparks_posts, xf_at(vadd(h->pos, h->offset)), WHITE);
        } else if (h->type == HZ_STEAM && visible(h->pos, 100)) {
            model(pm.steam_vent, xf_at(h->pos), WHITE);
        } else if (h->type == HZ_LIFT && visible(h->pos, 150)) {
            model(pm.lift_base, xf_at(h->pos), WHITE);
        } else if (h->type == HZ_METEOR && !h->on) {
            float k = h->time / 1.7f;
            vec3 rock = vadd(h->pos, V(-(1 - k) * 1200, 0, (1 - k) * 3500));
            if (visible(rock, 120)) model(pm.meteor, xf_rot(rock, h->time * 200, h->time * 90, 0), WHITE);
        } else if (h->type == HZ_SWEEP && visible(h->pos, vlen(h->offset))) {
            float k = 0.5f - 0.5f * cosf(2 * PI * h->time / h->period);
            float x = h->pos.x + h->offset.x * k;
            model(pm.sweep_post, xf_at(V(x, h->pos.y, h->pos.z)), WHITE);
            model(pm.sweep_post, xf_at(V(x, h->pos.y + h->offset.y, h->pos.z)), WHITE);
        }
    }
    for (int i = 0; i < MAX_CHECKPOINTS; i++) {
        checkpoint_t *c = &checkpoints[i];
        if (c->alive && !too_far(c->pos, 6000 * reach) && visible(c->pos, 200)) model(too_far(c->pos, 2500 * reach) ? pm.check_far : pm.check, xf_rot(c->pos, 0, c->yaw, 0), w_model_tint(c->pos));
    }
    for (int i = 0; i < MAX_REPAIRS; i++) {
        repair_t *r = &repairs[i];
        if (r->alive && visible(r->pos, r->big ? 300 : 150)) model(r->big ? pm.module : pm.conduit, xf_rot(r->pos, 0, r->yaw, 0), w_model_tint(r->pos));
    }
    for (int i = 0; i < MAX_PODS; i++) {
        pod_t *p = &pods[i];
        if (p->alive && visible(vadd(p->pos, V(0, 0, 120)), 200)) model(pm.pod, xf_rot(p->pos, p->rot.x, p->rot.y, p->rot.z), WHITE);
    }
    if (ship.alive && visible(ship.pos, 2200)) model(pm.ship, xf_rot(ship.pos, ship.pitch, 0, ship.roll), WHITE);
    for (int i = 0; i < MAX_PADS; i++) {
        floorpad_t *p = &pads[i];
        if (p->alive && visible(p->pos, 130)) model(pm.pad, xf_at(p->pos), w_model_tint(p->pos));
    }
    PROF(4);
}

void actors_draw_glow(const T3DViewport *vp, vec3 eye, float far)
{
    cull_vp = vp;
    cull_eye = eye;
    cull_far = far;
    for (int i = 0; i < MAX_PICKUPS; i++) {
        pickup_t *p = &pickups[i];
        if (!p->alive || !p->active || !pm.pick_glow[p->type] || too_far(p->pos, (p->type == PK_CATNIP ? 2300 : 6000) * reach) || !visible(p->pos, 60)) continue;
        float s = 1 + 0.15f * sinf(p->time * 5);
        glow(pm.pick_glow[p->type], xf_uscale(xf_rot(p->pos, 0, -p->time * 60, 0), s), WHITE, 1);
    }
    for (int i = 0; i < MAX_MOVERS; i++) {
        mover_t *m = &movers[i];
        if (m->alive && m->edge && !too_far(m->pos, coop_split() ? 2400 : 4000) && visible(m->pos, vlen(m->half))) glow(m->edge, xf_rot(m->pos, m->pitch, 0, m->roll), WHITE, m->gone ? 0.3f : 1);
    }
    for (int i = 0; i < MAX_HAZARDS; i++) {
        hazard_t *h = &hazards[i];
        if (!h->alive) continue;
        float t = h->time;
        switch (h->type) {
        case HZ_LASER:
            if (!visible(h->pos, 300)) break;
            if (!h->on) {
                float k = t / 1.4f;
                xf_t x = xf_scale(xf_rot(h->pos, 0, t * 120, 0), V(1.3f - 0.3f * k, 1.3f - 0.3f * k, 1));
                glow(pm.laser_ring, x, WHITE, 0.5f + 0.5f * fabsf(sinf(t * (8 + 10 * k))));
            } else {
                // the beam, slanting in from the pirate ship
                glow(pm.laser_beam, xf_rot(h->pos, -25, 0, 0), WHITE, maxf(0, 1 - (t - 1.4f) / 0.4f));
            }
            break;
        case HZ_METEOR: {
            if (h->on || !visible(h->pos, 3600)) break;
            float k = t / 1.7f;
            xf_t x = xf_scale(xf_rot(h->pos, 0, t * 90, 0), V(1.6f - 0.4f * k, 1.6f - 0.4f * k, 1));
            glow(pm.laser_ring, x, C3(1, 0.6f, 0.2f), 0.5f + 0.5f * fabsf(sinf(t * (6 + 10 * k))));
            vec3 rock = vadd(h->pos, V(-(1 - k) * 1200, 0, (1 - k) * 3500));
            glow(pm.diamond, xf_uscale(xf_at(rock), 70), C3(1, 0.45f, 0.1f), 0.8f);
            glow_bar(rock, vadd(rock, V(-350, 0, 1000)), 22, C3(1, 0.5f, 0.15f), 0.5f);
            break;
        }
        case HZ_SPARKS: {
            if (!visible(h->pos, vlen(h->offset) + 50)) break;
            vec3 a = h->pos, b = vadd(h->pos, h->offset);
            if (h->on) {
                rstream R = rs_make(h->seed);
                vec3 prev = a;
                for (int k = 1; k <= 8; k++) {
                    vec3 p = vmad(a, h->offset, k / 8.f);
                    if (k < 8) p = vmad(p, rs_unit(&R), 22);
                    glow_bar(prev, p, 3, C3(0.6f, 0.85f, 1), 1);
                    prev = p;
                }
                glow(pm.diamond, xf_uscale(xf_at(a), 26), C3(0.4f, 0.6f, 1), 1);
                glow(pm.diamond, xf_uscale(xf_at(b), 26), C3(0.4f, 0.6f, 1), 1);
            } else {
                glow(pm.diamond, xf_uscale(xf_at(a), 8), C3(0.2f, 0.25f, 0.5f), 1);
                glow(pm.diamond, xf_uscale(xf_at(b), 8), C3(0.2f, 0.25f, 0.5f), 1);
            }
            break;
        }
        case HZ_STEAM:
            if (h->scale > 0.02f && visible(vadd(h->pos, V(0, 0, h->offset.z * 0.5f)), h->offset.z)) {
                xf_t x = xf_rot(h->pos, 0, t * 40, 0);
                glow(pm.steam_column, xf_scale(x, V(h->scale, h->scale, h->scale * h->offset.z / 1000)), WHITE, 1);
            }
            break;
        case HZ_RIFT: {
            float k = 0.5f - 0.5f * cosf(2 * PI * t / h->period);
            vec3 orb = vmad(h->pos, h->offset, k);
            if (visible(orb, 80)) glow(pm.rift, xf_rot(orb, t * 90, t * 140, 0), WHITE, 0.7f + 0.3f * sinf(t * 17));
            break;
        }
        case HZ_GRAVITY:
            if (visible(h->pos, h->offset.x)) glow(pm.gravity, xf_uscale(xf_rot(h->pos, 0, t * 12, 0), h->offset.x / 100), WHITE, 0.6f);
            break;
        case HZ_LIFT:
            if (visible(vadd(h->pos, V(0, 0, h->offset.z * 0.5f)), h->offset.z)) {
                xf_t x = xf_rot(h->pos, 0, t * 30, 0);
                glow(pm.lift_beam, xf_scale(x, V(1, 1, h->offset.z / 1000)), WHITE, 0.8f + 0.2f * sinf(t * 4));
            }
            break;
        case HZ_SHOCKWAVE: {
            float R = 100 + 800 * t;
            if (visible(h->pos, R)) glow(pm.shockwave, xf_scale(xf_at(h->pos), V(R / 100, R / 100, 1)), WHITE, clampf(1.6f - t, 0, 1));
            break;
        }
        case HZ_SWEEP: {
            float k = 0.5f - 0.5f * cosf(2 * PI * t / h->period);
            float x = h->pos.x + h->offset.x * k;
            vec3 a = V(x, h->pos.y + 14, h->pos.z + 45), b = V(x, h->pos.y + h->offset.y - 14, h->pos.z + 45);
            if (visible(vmul(vadd(a, b), 0.5f), h->offset.y)) {
                glow_bar(a, b, 4, C3(1, 0.2f, 0.25f), 0.9f + 0.1f * sinf(t * 30));
                glow_bar(a, b, 9, C3(1, 0.3f, 0.4f), 0.3f);
            }
            break;
        }
        }
    }
    for (int i = 0; i < MAX_CHECKPOINTS; i++) {
        checkpoint_t *c = &checkpoints[i];
        if (c->alive && !too_far(c->pos, 6000 * reach) && visible(c->pos, 200)) glow(pm.check_glow, xf_rot(c->pos, 0, c->time * (c->lit ? 200 : 40), 0), WHITE, c->lit ? 1 : 0.35f);
    }
    for (int i = 0; i < MAX_GOALS; i++) {
        goal_t *g = &goals[i];
        if (!g->alive || !g->active || !visible(g->pos, g->radius + 200)) continue;
        xf_t x = xf_rot(g->pos, 0, g->time * 45, 0);
        glow(pm.goal, xf_scale(x, V(g->radius / 100, g->radius / 100, 1)), WHITE, 0.75f + 0.25f * sinf(g->time * 4));
    }
    for (int i = 0; i < MAX_REPAIRS; i++) {
        repair_t *r = &repairs[i];
        if (!r->alive || !visible(r->pos, 300)) continue;
        vec3 hot = vadd(r->pos, xf_dir(&(xf_t){ yaw_vec(r->yaw), yaw_vec(r->yaw + 90), V(0, 0, 1), V(0, 0, 0) }, r->big ? V(155, 0, 190) : V(0, 0, 70)));
        if (r->fixed) glow(pm.hot, xf_uscale(xf_at(hot), r->big ? 40 : 18), C3(0.3f, 1, 0.4f), 0.6f);
        else {
            float fl = frand() < 0.2f ? 0.1f : 1;
            glow(pm.hot, xf_uscale(xf_at(hot), r->big ? 50 : 26), C3(1, 0.5f, 0.15f), (r->enabled ? 0.8f : 0.3f) * fl * (0.6f + 0.4f * sinf(r->time * 20)));
        }
    }
    for (int i = 0; i < MAX_PODS; i++) {
        pod_t *p = &pods[i];
        if (p->alive && fmodf(p->time, 0.8f) < 0.5f && visible(vadd(p->pos, V(0, 0, 120)), 200)) glow(pm.pod_glow, xf_rot(p->pos, p->rot.x, p->rot.y, p->rot.z), WHITE, 1);
    }
    if (ship.alive && visible(ship.pos, 2200)) glow(pm.ship_glow, xf_rot(ship.pos, ship.pitch, 0, ship.roll), WHITE, 1);
    for (int i = 0; i < MAX_TELEPORTERS; i++) {
        teleporter_t *t = &teleporters[i];
        if (t->alive && visible(t->pos, 200)) glow(pm.tele, xf_rot(t->pos, 0, t->time * 120, 0), t->color, 1);
    }
    for (int i = 0; i < MAX_PADS; i++) {
        floorpad_t *p = &pads[i];
        if (p->alive && p->lit && visible(p->pos, 130)) glow(pm.pad_glow, xf_at(p->pos), WHITE, 1);
    }
    for (int i = 0; i < MAX_DOORS; i++) {
        door_t *d = &doors[i];
        if (!d->alive || d->k >= 1 || !visible(d->pos, vlen(d->half))) continue;
        // a force field: a sheet of violet, bars of light, flickering
        float a = (1 - d->k) * (0.85f + 0.15f * sinf(game.real_time * 25 + i));
        xf_t x = xf_rot(d->pos, 0, d->yaw, 0);
        glow(pm.box, xf_scale(x, d->half), C3(0.6f, 0.3f, 1), 0.35f * a);
        int bars = maxi(2, (int)(d->half.x / 35));
        for (int b = 0; b <= bars; b++) {
            vec3 p = xf_point(&x, V(-d->half.x + 2 * d->half.x * b / bars, 0, 0));
            glow(pm.box, xf_scale(xf_rot(p, 0, d->yaw, 0), V(3, d->half.y + 2, d->half.z)), C3(0.85f, 0.6f, 1), a);
        }
    }
    // effects
    for (int i = 0; i < MAX_FX; i++) {
        fx_t *f = &fxs[i];
        if (!f->alive || !visible(f->pos, 100 * f->size + (f->type == FX_TRACER ? vdist(f->pos, f->to) : 0))) continue;
        float K = clampf(f->age / f->life, 0, 1), inten = 1 - K, S = f->size;
        rstream R = rs_make(f->seed);
        switch (f->type) {
        case FX_POOF:
            for (int k = 0; k < 7; k++) {
                vec3 d = rs_unit(&R);
                d.z = fabsf(d.z) * 0.5f;
                float sc = 1 + 1.2f * K;
                glow(pm.diamond, xf_uscale(xf_at(vmad(f->pos, d, 22 * S * sc)), 7 * S * sc), cmul(f->color, 0.6f), inten);
            }
            break;
        case FX_BURST:
            for (int k = 0; k < 8; k++) {
                vec3 d = rs_unit(&R);
                float sc = 1 + 2.5f * K;
                xf_t x = xf_rot(vmad(f->pos, d, 16 * S * sc), vec_pitch(d), vec_yaw(d), 0);
                glow(pm.box, xf_scale(x, V(12 * S * sc, 1.5f * S * sc, 1.5f * S * sc)), f->color, inten);
            }
            glow(pm.diamond, xf_uscale(xf_at(f->pos), 8 * S * (1 + 2.5f * K)), f->color, inten * 0.6f);
            break;
        case FX_SPARKS:
            for (int k = 0; k < 6; k++) {
                float sc = 1 + 3 * K;
                vec3 d = vmul(rs_unit(&R), rs_range(&R, 5, 30) * S * sc);
                glow(pm.diamond, xf_uscale(xf_at(vadd(f->pos, d)), 4 * S * sc), f->color, inten);
            }
            break;
        case FX_TRACER:
            glow_bar(f->pos, f->to, 6, f->color, inten);
            break;
        case FX_SPLASH:
            for (int k = 0; k < 12; k++) {
                float a = 2 * PI * k / 12;
                vec3 p = vmul3(V(cosf(a) * 40, sinf(a) * 40, 10), V(S * (1 + K), S * (1 + K), S * (1 + 3 * sinf(K * PI))));
                glow(pm.diamond, xf_scale(xf_at(vadd(f->pos, p)), V(14 * S, 14 * S, 14 * S * 1.6f)), f->color, inten);
            }
            break;
        case FX_STARS:
            for (int k = 0; k < 5; k++) {
                float a = 2 * PI * k / 5 + DEG2RAD(f->age * 300);
                glow(pm.diamond, xf_uscale(xf_at(vadd(f->pos, V(cosf(a) * 30 * S, sinf(a) * 30 * S, 0))), 7 * S), f->color, inten);
            }
            break;
        }
    }
}

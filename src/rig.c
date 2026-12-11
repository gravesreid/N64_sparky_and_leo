#include <t3d/t3d.h>
#include "rig.h"
#include "draw.h"
#include "mesh.h"

struct model_s {
    rspq_block_t *whole;          // far models: every part (but the hat) in one, at rest
    rmesh *whole_mesh;
    rspq_block_t *block[P_COUNT];
    vec3 pivot[P_COUNT];
    float height;
    bool owns[P_COUNT];
    rmesh *mesh[P_COUNT];
};

static const col3 White = { 0.92f, 0.92f, 0.9f }, Black = { 0.06f, 0.06f, 0.07f }, Pink = { 0.95f, 0.55f, 0.6f };
static const col3 Brass = { 0.85f, 0.65f, 0.25f }, Chrome = { 0.75f, 0.78f, 0.82f }, Styro = { 0.97f, 0.97f, 0.93f };
static const col3 Cyan = { 0.3f, 0.95f, 1.f };

// ---------------------------------------------------------------- the cache

#define MAX_MODELS 96
static struct { int key; model_t *m; } cache[MAX_MODELS];
static int cache_n;

void rig_clear_cache(void)
{
    rspq_wait();
    for (int i = 0; i < cache_n; i++) {
        model_t *m = cache[i].m;
        for (int p = 0; p < P_COUNT; p++)
            if (m->owns[p]) { if (m->block[p]) rspq_block_free(m->block[p]); rm_free(m->mesh[p]); }
        if (m->whole) { rspq_block_free(m->whole); rm_free(m->whole_mesh); }
        free(m);
    }
    cache_n = 0;
}

// ---------------------------------------------------------------- building parts

static model_t *cur;
static rmesh *M;
// The far version of a model (rig_draw picks it beyond LOD_DIST): fewer sides and segments, no
// little details (whiskers, stripes, a hat's pips), and all one piece (no limbs swinging)
#define LOD_DIST 1200.0f
#define TINY 2.2f   // (and a model_tiny, this many times as far)
// On half a screen Sparky and Leo are some twenty pixels tall: a version with fewer sides, without
// the little details, but with its limbs apart to swing (beyond MID_DIST of their own camera)
#define MID_DIST 350.0f
#define SEGS(n) (mid ? maxi(mini(n, 5), (n) * 2 / 3) : lod ? maxi(4, (n) / 2) : (n))
#define RINGS(n) (lod ? maxi(2, (n) - 2) : (n))
#define SPH(c, r, rings, segs, col) rm_sphere(M, c, r, RINGS(rings), SEGS(segs), col, false)
#define PRI(base, r, h, sides, col, top) rm_prism(M, base, r, h, SEGS(sides), col, top)
#define DETAIL if (!lod)

static void part_begin(void) { M = rm_new(MODEL_PREC, 0); rm_no_bottoms(M); }

static int model_tris;
static bool lod, mid;   // (mid: lod too)
static void make_part(int p, vec3 pivot)
{
    model_tris += rm_tri_count(M);
    cur->pivot[p] = pivot;
    cur->mesh[p] = M;
    cur->owns[p] = true;
    if (!lod || mid || p == P_HAT) {
        rspq_block_begin();
        rm_draw(M);
        cur->block[p] = rspq_block_end();
    }
    M = NULL;
}

// another part with the same mesh as `from`
static void share_part(int p, int from, vec3 pivot)
{
    cur->pivot[p] = pivot;
    cur->block[p] = cur->block[from];
    cur->mesh[p] = cur->mesh[from];
}

// a far model: its parts merged into one mesh, in their places at rest
static void merge_parts(void)
{
    rmesh *w = rm_new(MODEL_PREC, 0);
    for (int p = 0; p < P_COUNT; p++) {
        if (p == P_HAT || !cur->mesh[p]) continue;
        xf_t x = xf_at(cur->pivot[p]);
        rm_merge(w, cur->mesh[p], &x);
    }
    for (int p = 0; p < P_COUNT; p++)
        if (cur->owns[p] && p != P_HAT) { rm_free(cur->mesh[p]); cur->owns[p] = false; }
    for (int p = 0; p < P_COUNT; p++) if (p != P_HAT) cur->mesh[p] = NULL;
    rspq_block_begin();
    rm_draw(w);
    cur->whole = rspq_block_end();
    cur->whole_mesh = w;
}

// Every block of a model is rounded off, as the N64's own characters were: smooth-shaded and
// pillowy, only as finely as its size warrants (the tiniest details stay plain boxes). Torsos and
// heads get 8 sides round and 4 rings; limbs and props 6 and 3 (a hexagonal profile, upright
// sides, domed ends); little things 4 and 3; far models a box with domed ends, or a plain box.
#define ROUND 0.55f
static void rbox_n(vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e, int rings, int segs)
{
    float big = maxf(h.x, maxf(h.y, h.z)), small = minf(h.x, minf(h.y, h.z));
#ifdef DEV_BOXY
    rings = 0;
#endif
    if (mid && big >= 4 && small >= 1.5f) rm_rbox_rot(M, c, h, pitch, yaw, roll, col, e, 3, 6);
    else if (!rings || lod || big < 1.8f || small < 0.45f) rm_soft_rot(M, c, h, pitch, yaw, roll, col, e, lod);
    else rm_rbox_rot(M, c, h, pitch, yaw, roll, col, e, rings, segs);
}
static void rbox(vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e) { rbox_n(c, h, pitch, yaw, roll, col, e, 0, 0); }
#define B(c, h, col) rbox(c, h, 0, 0, 0, col, ROUND)
#define BR(c, h, p, y, r, col) rbox(c, h, p, y, r, col, ROUND)
// with its own roundness (0.55 a rounded box, 0.8 nearly an egg)
#define RB(c, h, col, e) rbox(c, h, 0, 0, 0, col, e)
// ... and its own detail (rings x segs)
#define RBN(c, h, col, e, rings, segs) rbox_n(c, h, 0, 0, 0, col, e, rings, segs)
// an eye, a nose, a button: a little smooth ball
#define BALL(c, r, col) do { vec3 r_ = (r); float b_ = maxf(r_.x, maxf(r_.y, r_.z)); \
    if (lod && b_ < 3) rm_box(M, c, vmul(r_, 0.8f), col, 0); else rm_sphere(M, c, r_, 3, b_ < 2.5f || lod ? 4 : 6, col, false); } while (0)

// ---------------------------------------------------------------- cats

static void build_cat(float S, col3 fur, col3 stripe, col3 light, bool sparky, bool scarred, bool prof)
{
#define VS(x, y, z) V((x) * S, (y) * S, (z) * S)
    cur->height = 62 * S;
    // body (pivot at the middle of the back): a round barrel of a cat, a chest rising to the neck
    part_begin();
    RB(VS(-1, 0, 0.5f), VS(23, 12.5f, 11.5f), fur, 0.6f);
    RB(VS(16, 0, 3.5f), VS(9.5f, 11, 11), fur, 0.7f);
    RB(VS(1, 0, -4.5f), VS(19, 10.4f, 7.6f), light, 0.7f);
    float xs[3] = { -13, -4, 5 };
    DETAIL for (int i = 0; i < 3; i++) {
        // stripes: hoops round the back, just proud of the fur
        float k = 1 - sq(xs[i] / 26);
        RBN(VS(xs[i], 0, 1.5f), VS(2, 12.4f * k + 0.5f, 11 * k + 0.6f), stripe, 0.6f, 3, 8);
    }
    if (sparky) {
        RBN(VS(19.5f, 0, 4), VS(2.4f, 11.3f, 11.3f), C3(0.95f, 0.8f, 0.15f), 0.6f, 3, 8);   // collar
        rm_diamond(M, VS(24, 0, -6), 3 * S, Cyan, 1);                                          // tag
    }
    if (prof) {
        // the professor: a lab coat's collar and a chrome cybernetic spine, cables glowing red
        RB(VS(17, 0, 4.5f), VS(5.5f, 12, 11.8f), C3(0.93f, 0.93f, 0.96f), 0.6f);
        RB(VS(-4, 0, 11), VS(20, 3.4f, 2.4f), Chrome, 0.6f);
        for (int i = 0; i < 4; i++) B(VS(-16 + i * 9.f, 0, 12.6f), VS(2, 5, 1.4f), C3(0.85f, 0.15f, 0.12f));
    }
    make_part(P_BODY, VS(0, 0, 30));

    // head: round, a soft muzzle, big ball eyes
    part_begin();
    RB(VS(6, 0, 4), VS(10.5f, 11.5f, 9.8f), fur, 0.78f);
    RB(VS(14, 0, 0), VS(5.5f, 7, 4.6f), light, 0.85f);
    BALL(VS(19.2f, 0, 2.6f), VS(1.3f, 2.2f, 1.5f), Pink);
    col3 eye = sparky ? C3(0.2f, 0.75f, 0.35f) : prof ? C3(1, 0.2f, 0.15f) : C3(0.85f, 0.75f, 0.1f);
    for (int s = -1; s <= 1; s += 2) {
        float Y = 5.f * s;
        DETAIL BALL(VS(14.4f, Y, 6.2f), VS(2.4f, 3.3f, 3.7f), White);
        BALL(VS(16.2f, Y * 1.03f, 6.4f), VS(1.1f, 2.1f, 2.7f), lod ? cmul(eye, 0.6f) : eye);
        DETAIL BALL(VS(17.1f, Y * 1.03f, 6.6f), VS(0.5f, 1, 1.7f), Black);
        PRI(VS(3, Y * 1.4f, 11), 5 * S, 10 * S, 4, fur, 0);
        PRI(VS(3.8f, Y * 1.4f, 11.5f), 3 * S, 6.5f * S, 4, Pink, 0);
        DETAIL B(VS(17, Y * 1.75f, 0.5f), VS(0.3f, 5.5f, 0.3f), White);   // whiskers
    }
    if (sparky) {
        // the genius's goggles, pushed up on his forehead
        RBN(VS(6, 0, 10.6f), VS(9.4f, 10.4f, 1.6f), C3(0.35f, 0.22f, 0.12f), 0.6f, 3, 8);
        for (int s = -1; s <= 1; s += 2) {
            rm_prism_x(M, VS(12.4f, 4.8f * s, 11.2f), 3.4f * S, 2.6f * S, 8, Brass);
            rm_prism_x(M, VS(14.8f, 4.8f * s, 11.2f), 2.5f * S, 0.4f * S, 8, Cyan);
        }
    }
    if (scarred && !lod) B(VS(15.8f, -4, 9.5f), VS(0.5f, 0.6f, 3.5f), Pink);   // scar over one eye
    if (prof) {
        // a monocle of chrome and a red lens, and grey whiskers of authority
        rm_prism_x(M, VS(16.4f, -5, 6.4f), 3.8f * S, 1.2f * S, 8, Chrome);
        rm_prism_x(M, VS(17.4f, -5, 6.4f), 2.8f * S, 0.4f * S, 8, C3(1, 0.25f, 0.2f));
        RB(VS(4, 0, 12.4f), VS(6.5f, 8, 1.8f), Chrome, 0.6f);   // a steel plate on his skull
    }
    make_part(P_HEAD, VS(24, 0, 40));

    // legs (pivot at the hip / shoulder): round columns on soft paws
    part_begin();
    RB(VS(0, 0, -10), VS(4.3f, 4.3f, 12.5f), fur, 0.7f);
    DETAIL RB(VS(2, 0, -21.5f), VS(5.6f, 4.8f, 3.2f), light, 0.8f);
    make_part(P_LEGFL, VS(16, 8, 26));
    share_part(P_LEGFR, P_LEGFL, VS(16, -8, 26));
    share_part(P_LEGBL, P_LEGFL, VS(-16, 8, 26));
    share_part(P_LEGBR, P_LEGFL, VS(-16, -8, 26));

    // tail: a curl of eggs rising behind, the tip in the stripe's colour
    part_begin();
    vec3 seg[4] = { VS(-5, 0, 3), VS(-10, 0, 10), VS(-12, 0, 19), VS(-11, 0, 28) };
    float pitch[4] = { -30, -55, -80, -100 };
    for (int i = lod ? 1 : 0; i < 4; i += lod ? 2 : 1) rbox_n(seg[i], VS(6, 3.2f - i * 0.2f, 3.2f - i * 0.2f), pitch[i], 0, 0, i == 3 ? stripe : fur, 0.85f, 3, 6);
    make_part(P_TAIL, VS(-24, 0, 34));
#undef VS
}

// ---------------------------------------------------------------- people

static col3 skin_of(creature_t kind) { return kind == CR_VILLAGER ? C3(0.45f, 0.7f, 0.4f) : C3(0.78f, 0.27f, 0.38f); }
static col3 robe_of(creature_t kind, int variant)
{
    if (kind == CR_VILLAGER) return variant % 2 ? C3(0.55f, 0.4f, 0.22f) : C3(0.3f, 0.55f, 0.2f);
    if (kind == CR_ELDER) return C3(0.85f, 0.65f, 0.2f);
    return variant % 3 == 0 ? C3(0.45f, 0.25f, 0.6f) : variant % 3 == 1 ? C3(0.2f, 0.5f, 0.55f) : C3(0.55f, 0.5f, 0.2f);
}

static void build_human(creature_t kind, int variant)
{
    bool leo = kind == CR_LEO, elder = kind == CR_ELDER;
    if (leo) {
        cur->height = 178;
        col3 skin = C3(0.93f, 0.74f, 0.6f), shirt = C3(0.5f, 0.55f, 0.6f), jeans = C3(0.25f, 0.33f, 0.52f), hair = C3(0.38f, 0.25f, 0.15f);
        part_begin();
        RB(V(0, 0, -42), V(8.5f, 8.5f, 44), jeans, 0.6f);
        RB(V(5, 0, -85), V(12.5f, 8.8f, 5), C3(0.85f, 0.85f, 0.85f), 0.7f);   // sneakers
        make_part(P_LEGFL, V(0, 10, 90));
        share_part(P_LEGFR, P_LEGFL, V(0, -10, 90));
        // body: a plain t-shirt, the most average shirt in the galaxy
        part_begin();
        RBN(V(0, 0, 5), V(11.8f, 19.8f, 5), C3(0.3f, 0.25f, 0.2f), 0.6f, 3, 8);   // belt
        RB(V(0, 0, 34), V(12.5f, 21, 28), shirt, 0.6f);
        RB(V(0, 0, 63), V(5.5f, 5.5f, 5), skin, 0.8f);
        make_part(P_BODY, V(0, 0, 88));
        // arms (BL = left, BR = right)
        part_begin();
        RB(V(0, 0, -12), V(7, 7, 14), shirt, 0.65f);
        RB(V(0, 0, -38), V(5, 5, 16), skin, 0.75f);
        BALL(V(0.5f, 0, -54), V(5.5f, 5, 6.5f), skin);
        make_part(P_LEGBL, V(0, 27, 146));
        share_part(P_LEGBR, P_LEGBL, V(0, -27, 146));
        // head: an egg of a head under a mop of hair
        part_begin();
        RB(V(2, 0, 13.5f), V(11.5f, 10.5f, 13.5f), skin, 0.8f);
        RB(V(-1.5f, 0, 21), V(12, 11.3f, 8.5f), hair, 0.7f);
        RB(V(-7, 0, 13), V(5, 10.8f, 10), hair, 0.7f);
        for (int s = -1; s <= 1; s += 2) {
            BALL(V(12.4f, 4.5f * s, 16), V(1.2f, 1.8f, 2.2f), Black);
            BALL(V(5, 11 * s, 13), V(2.5f, 1.5f, 3.5f), cmul(skin, 0.92f));    // ears
            DETAIL B(V(12.6f, 4.5f * s, 19.6f), V(0.6f, 2.6f, 0.6f), hair);     // eyebrows
        }
        BALL(V(13.8f, 0, 11.5f), V(2.2f, 1.8f, 3), cmul(skin, 0.92f));        // nose
        B(V(12.6f, 0, 5.5f), V(0.6f, 3.4f, 0.6f), C3(0.6f, 0.3f, 0.3f));
        make_part(P_HEAD, V(0, 0, 152));
        // the can of soup he's never without
        part_begin();
        PRI(V(0, 0, -6), 5, 6, 8, C3(0.85f, 0.12f, 0.1f), -1);
        PRI(V(0, 0, 0), 5, 6, 8, White, -1);
        make_part(P_PROP, V(7, -27, 86));
        return;
    }
    // the people of Cranberry Plasma: tall, cranberry-skinned, in long robes; status is all in the
    // hat. The green planet's villagers (chapter 5) share the build: mossy skin, leaf tunics, feathers
    bool villager = kind == CR_VILLAGER;
    cur->height = elder ? 200 : 185;
    col3 skin = skin_of(kind), robe = robe_of(kind, variant);
    if (lod) {
        // far off: a robe, a head, two arms (the legs are all but hidden under the robe)
        part_begin();
        rm_prism(M, V(0, 0, -72), 31, 118, 5, robe, 15);
        make_part(P_BODY, V(0, 0, 90));
        part_begin();
        rm_box(M, V(0, 0, -22), V(5, 5, 24), robe, 32);
        make_part(P_LEGBL, V(0, 24, 140));
        share_part(P_LEGBR, P_LEGBL, V(0, -24, 140));
        part_begin();
        rm_sphere(M, V(2, 0, 16), V(13, 12, 17), 3, 5, skin, false);
        rm_box(M, V(12, 0, 18), V(2, 9, 4), Black, 0);   // the big dark eyes, as a band
        if (villager) rm_prism(M, V(2, 0, 24), 13.5f, 4, 5, C3(0.7f, 0.25f, 0.15f), -1);
        make_part(P_HEAD, V(0, 0, 140));
        return;
    }
    part_begin();
    B(V(0, 0, -40), V(6, 6, 40), skin);
    make_part(P_LEGFL, V(0, 10, 82));
    share_part(P_LEGFR, P_LEGFL, V(0, -10, 82));
    part_begin();
    PRI(V(0, 0, -70), 30, 110, 8, robe, 15);
    PRI(V(0, 0, -72), 31, 8, 8, cmul(robe, 0.6f), 30);   // hem
    B(V(0, 0, 42), V(4, 4, 6), skin);
    make_part(P_BODY, V(0, 0, 90));
    part_begin();
    B(V(0, 0, -10), V(6, 6, 12), robe);
    B(V(0, 0, -34), V(4, 4, 14), skin);
    make_part(P_LEGBL, V(0, 24, 140));
    share_part(P_LEGBR, P_LEGBL, V(0, -24, 140));
    part_begin();
    SPH(V(2, 0, 16), V(13, 12, 17), 4, 7, skin);
    for (int s = -1; s <= 1; s += 2) SPH(V(12, 5.5f * s, 18), V(3, 4, 5), 2, 5, Black);   // big dark alien eyes
    B(V(14, 0, 7), V(0.5f, 3, 0.6f), cmul(skin, 0.6f));
    if (villager) {
        // a headband with a feather or three (the chief, variant 0, has the most)
        PRI(V(2, 0, 24), 13.5f, 4, 8, C3(0.7f, 0.25f, 0.15f), -1);
        int n = variant == 0 ? 5 : 1 + variant % 3;
        for (int f = 0; f < n; f++)
            BR(V(-10, (f - 1) * 5.f, 36), V(1.5f, 2, 12), -15, 0, (f - 1) * 12.f, f % 2 ? C3(0.95f, 0.8f, 0.2f) : C3(0.2f, 0.6f, 0.9f));
    }
    make_part(P_HEAD, V(0, 0, 140));
}

static void build_dog(bool captain)
{
    cur->height = captain ? 175 : 150;
    float S = captain ? 1.15f : 1;
#define VS(x, y, z) V((x) * S, (y) * S, (z) * S)
    col3 fur = C3(0.72f, 0.55f, 0.35f), dark = C3(0.2f, 0.18f, 0.2f);
    part_begin();
    B(VS(0, 0, -25), VS(9, 9, 25), dark);
    B(VS(5, 0, -52), VS(13, 10, 4), Black);
    make_part(P_LEGFL, VS(0, 11, 55));
    share_part(P_LEGFR, P_LEGFL, VS(0, -11, 55));
    part_begin();
    if (captain) {
        B(VS(0, 0, 30), VS(18, 26, 34), C3(0.55f, 0.08f, 0.1f));   // captain's coat
        B(VS(0, 0, -5), VS(18.5f, 26.5f, 4), C3(0.2f, 0.12f, 0.06f));
        B(VS(18.6f, 0, 30), VS(0.5f, 4, 30), Brass);
    } else {
        RB(VS(0, 0, 31), VS(16, 24, 31.5f), White, 0.6f);
        for (int i = 0; i < 3; i++) RBN(VS(0, 0, 14.5f + i * 21), VS(16.3f, 24.3f, 5.25f), C3(0.75f, 0.1f, 0.1f), 0.6f, 3, 8);
    }
    make_part(P_BODY, VS(0, 0, 55));
    part_begin();
    B(VS(0, 0, -20), VS(7, 7, 20), captain ? C3(0.55f, 0.08f, 0.1f) : fur);
    B(VS(0, 0, -44), VS(7.5f, 7.5f, 5), fur);
    make_part(P_LEGBL, VS(0, 30, 120));
    share_part(P_LEGBR, P_LEGBL, VS(0, -30, 120));
    // bulldog head: wide, jowly, underbite
    part_begin();
    RB(VS(4, 0, 14), VS(14, 16, 13), fur, 0.72f);
    RB(VS(15, 0, 7), VS(7, 13, 7.5f), cmul(fur, 1.1f), 0.75f);              // jowls
    BALL(VS(21.5f, 0, 12), VS(2, 4, 3), Black);
    RBN(VS(20.5f, 0, 1.5f), VS(2, 9.5f, 1.6f), White, 0.6f, 3, 6);        // teeth
    for (int s = -1; s <= 1; s += 2) {
        BR(VS(0, s * 17.f, 17), VS(6, 2.2f, 9.5f), 0, 0, s * 25.f, cmul(fur, 0.6f));   // floppy ears
        BALL(VS(15.6f, s * 7.f, 19), VS(1.8f, 2.8f, 3), s < 0 && captain ? Black : White);
        DETAIL BALL(VS(17.2f, s * 7.f, 19), VS(0.5f, 1.3f, 1.6f), Black);
    }
    if (captain) {
        BALL(VS(16, -7, 19), VS(1.9f, 3.4f, 3.4f), Black);                  // eye patch
        BR(VS(4, 0, 26), VS(14.5f, 16.5f, 1.5f), 0, 0, -20, Black);          // patch strap
        PRI(VS(2, 0, 27), 26 * S, 9 * S, 3, Black, 12 * S);         // tricorn
        B(VS(14, 0, 32), VS(1, 4, 3), White);                                // bone emblem
    } else {
        B(VS(3, 0, 26), VS(14.6f, 16.6f, 4), C3(0.85f, 0.15f, 0.1f));       // bandana
    }
    make_part(P_HEAD, VS(0, 0, 125));
    // cutlass in the right paw
    part_begin();
    B(VS(4, 0, 0), VS(3, 6, 1.5f), Brass);
    B(VS(28, 0, 0), VS(24, 1.2f, 3), Chrome);
    B(VS(-4, 0, 0), VS(5, 2, 2), C3(0.3f, 0.18f, 0.08f));
    make_part(P_PROP, VS(6, -30, 76));
#undef VS
}

// Chapter 10: the station's mechanical guards, organic and cybernetic: a chrome biped with a
// glowing visor and a stun baton (built on the pirate dogs' frame, so they fight like them)
static void build_robot(void)
{
    cur->height = 160;
    col3 steel = C3(0.62f, 0.65f, 0.72f), dark = C3(0.22f, 0.23f, 0.28f), glow = C3(0.75f, 0.35f, 1.f);
    part_begin();
    B(V(0, 0, -14), V(8, 8, 14), steel);
    B(V(0, 0, -36), V(6, 6, 12), dark);
    B(V(5, 0, -52), V(14, 10, 4), steel);
    make_part(P_LEGFL, V(0, 12, 56));
    share_part(P_LEGFR, P_LEGFL, V(0, -12, 56));
    part_begin();
    B(V(0, 0, 32), V(15, 24, 30), steel);
    B(V(0, 0, 4), V(12, 18, 6), dark);
    B(V(15.5f, 0, 40), V(0.6f, 10, 10), glow);              // the power core in its chest
    B(V(15.8f, 0, 40), V(0.5f, 5, 5), C3(1, 0.9f, 1));
    for (int s = -1; s <= 1; s += 2) B(V(0, s * 26.f, 58), V(10, 7, 6), dark);   // shoulder pads
    make_part(P_BODY, V(0, 0, 56));
    part_begin();
    B(V(0, 0, -18), V(6, 6, 18), dark);
    B(V(0, 0, -42), V(7, 7, 6), steel);
    make_part(P_LEGBL, V(0, 30, 118));
    share_part(P_LEGBR, P_LEGBL, V(0, -30, 118));
    part_begin();
    B(V(2, 0, 12), V(12, 12, 12), steel);
    B(V(13, 0, 14), V(1.5f, 10, 3), glow);                  // visor
    B(V(14, 0, 14), V(0.8f, 6, 1.4f), C3(1, 0.85f, 1));
    PRI(V(-2, 0, 24), 1.2f, 16, 4, dark, -1);       // antenna
    rm_diamond(M, V(-2, 0, 41), 2.5f, glow, 1);
    make_part(P_HEAD, V(0, 0, 122));
    // stun baton
    part_begin();
    B(V(4, 0, 0), V(4, 4, 3), dark);
    B(V(24, 0, 0), V(18, 2.5f, 2.5f), steel);
    B(V(43, 0, 0), V(3, 3.5f, 3.5f), glow);
    make_part(P_PROP, V(6, -30, 74));
}

static void build_blob(int variant)
{
    cur->height = 70;
    col3 jelly = variant == 1 ? C3(0.35f, 0.85f, 0.25f) : C3(0.85f, 0.1f, 0.25f);   // 1: jungle spore blob
    part_begin();
    SPH(V(0, 0, 38), V(42, 42, 38), 5, 9, jelly);
    SPH(V(10, 12, 62), V(12, 10, 8), 3, 6, cmul(jelly, 1.25f));    // shine
    for (int s = -1; s <= 1; s += 2) {
        SPH(V(36, 12.f * s, 48), V(4, 7, 9), 3, 5, White);
        SPH(V(39, 12.f * s, 47), V(2, 3.5f, 5), 2, 5, Black);
    }
    B(V(39, 0, 30), V(1, 9, 1.5f), Black);
    make_part(P_BODY, V(0, 0, 0));
}

// ---------------------------------------------------------------- Fluffernutter and the luminous beings

static void build_fluff(bool big)
{
    col3 fur = C3(0.88f, 0.66f, 0.4f), cream = C3(0.98f, 0.9f, 0.75f), pinkish = C3(0.95f, 0.6f, 0.62f);
    if (!big) {
        // small, round and furry, rodent-like, with big soulful eyes (cat-style parts, so it scampers)
        cur->height = 42;
        part_begin();
        SPH(V(0, 0, 0), V(20, 16, 14), 5, 8, fur);
        SPH(V(4, 0, -5), V(15, 12, 9), 4, 8, cream);
        DETAIL for (int i = 0; i < 6; i++) B(V(-14 + i * 5.f, (i % 2 ? 1 : -1) * 13.f, 6), V(3, 2, 3), cmul(fur, 1.1f));   // tufts
        make_part(P_BODY, V(0, 0, 18));
        part_begin();
        SPH(V(6, 0, 6), V(13, 14, 12), 5, 8, fur);
        SPH(V(15, 0, 2), V(5, 7, 5), 3, 6, cream);
        B(V(19.5f, 0, 4), V(1, 2, 1.5f), pinkish);
        for (int s = -1; s <= 1; s += 2) {
            SPH(V(15, s * 6.5f, 9), V(3, 5, 6), 3, 6, Black);            // huge eyes
            SPH(V(17.5f, s * 5.f, 11.5f), V(1, 1.6f, 1.6f), 2, 4, White); // shine
            SPH(V(2, s * 11.f, 18), V(3, 6, 6), 3, 6, fur);               // round ears
            SPH(V(2.8f, s * 11.f, 18), V(2, 4, 4), 3, 6, pinkish);
            DETAIL B(V(18, s * 9.f, 1), V(0.3f, 5, 0.3f), White);                         // whiskers
        }
        make_part(P_HEAD, V(16, 0, 24));
        part_begin();
        B(V(0, 0, -4), V(3, 3, 5), cmul(fur, 0.85f));
        B(V(1.5f, 0, -9), V(4, 3.5f, 1.5f), pinkish);
        make_part(P_LEGFL, V(9, 8, 10));
        share_part(P_LEGFR, P_LEGFL, V(9, -8, 10));
        share_part(P_LEGBL, P_LEGFL, V(-9, 8, 10));
        share_part(P_LEGBR, P_LEGFL, V(-9, -8, 10));
        part_begin();
        SPH(V(-8, 0, 8), V(9, 7, 11), 4, 6, fur);   // a fluffy tail
        SPH(V(-11, 0, 15), V(6, 5, 6), 3, 6, cream);
        make_part(P_TAIL, V(-18, 0, 20));
        return;
    }
    // TRANSFORMED: the same fur, stretched over a mountain of muscle, eyes glowing
    cur->height = 190;
    col3 dark = cmul(fur, 0.75f);
    part_begin();
    B(V(0, 0, -30), V(16, 16, 32), dark);
    B(V(8, 0, -60), V(22, 17, 6), cmul(pinkish, 0.8f));
    make_part(P_LEGFL, V(0, 26, 66));
    share_part(P_LEGFR, P_LEGFL, V(0, -26, 66));
    part_begin();
    SPH(V(0, 0, 50), V(48, 58, 56), 6, 10, fur);
    SPH(V(18, 0, 40), V(32, 40, 40), 5, 8, cream);
    for (int i = 0; i < 10; i++) {
        float a = i * 0.62f;
        BR(V(-30 + cosf(a) * 10, sinf(a) * 50, 70 + (i % 3) * 12.f), V(8, 5, 8), 0, 0, i * 20.f, cmul(fur, 1.12f));
    }
    make_part(P_BODY, V(0, 0, 60));
    part_begin();
    B(V(0, 0, -30), V(17, 17, 32), fur);
    SPH(V(4, 0, -68), V(20, 19, 17), 4, 8, dark);   // fists
    make_part(P_LEGBL, V(0, 66, 150));
    share_part(P_LEGBR, P_LEGBL, V(0, -66, 150));
    part_begin();
    SPH(V(8, 0, 10), V(22, 24, 20), 5, 8, fur);
    B(V(26, 0, 4), V(4, 14, 5), White);   // fangs
    for (int s = -1; s <= 1; s += 2) {
        SPH(V(25, s * 9.f, 16), V(3, 6, 4), 3, 6, C3(1, 1, 0.45f));   // glowing eyes
        SPH(V(4, s * 19.f, 28), V(4, 8, 8), 3, 6, fur);
    }
    make_part(P_HEAD, V(18, 0, 168));
}

// part two: a rocket turret (base, a housing that turns, twin barrels) and the Null's shield orbs
static void build_turret(void)
{
    cur->height = 170;
    col3 steel = C3(0.45f, 0.47f, 0.52f), dark = C3(0.18f, 0.18f, 0.21f), red = C3(0.95f, 0.2f, 0.12f);
    part_begin();
    PRI(V(0, 0, 0), 60, 50, 10, dark, 50);
    PRI(V(0, 0, 50), 42, 30, 10, steel, 36);
    make_part(P_BODY, V(0, 0, 0));
    part_begin();
    B(V(0, 0, 25), V(38, 34, 25), steel);
    B(V(-30, 0, 30), V(12, 30, 18), dark);
    B(V(36, 0, 38), V(3, 14, 6), red);                 // its eye
    PRI(V(0, 0, 50), 3, 25, 4, dark, -1);               // antenna
    make_part(P_HEAD, V(0, 0, 80));
    part_begin();
    for (int s = -1; s <= 1; s += 2) {
        B(V(35, s * 16.f, 0), V(35, 7, 7), dark);
        B(V(72, s * 16.f, 0), V(3, 9, 9), steel);
    }
    make_part(P_PROP, V(20, 0, 105));
}

static void build_orb(void)
{
    cur->height = 100;
    col3 shell = C3(0.12f, 0.06f, 0.2f), glow = C3(0.85f, 0.4f, 1), hot = C3(1, 0.85f, 1);
    part_begin();
    SPH(V(0, 0, 0), V(45, 45, 45), 4, 8, shell);
    B(V(0, 0, 0), V(47, 47, 5), glow);
    for (int i = 0; i < 6; i++) {
        float a = 2 * PI * i / 6;
        rm_diamond(M, V(cosf(a) * 55, sinf(a) * 55, 0), 10, glow, 1.6f);
    }
    B(V(44, 0, 10), V(4, 12, 12), hot);                 // its eye
    make_part(P_BODY, V(0, 0, 50));
}

static void build_being(int variant)
{
    // a being of light: a glowing orb in slowly turning rings (colour by variant)
    static const col3 cols[4] = { { 0.6f, 0.9f, 1.f }, { 1.f, 0.7f, 0.95f }, { 0.75f, 1.f, 0.6f }, { 1.f, 0.9f, 0.5f } };
    col3 c = cols[variant % 4];
    cur->height = 150;
    part_begin();
    SPH(V(0, 0, 0), V(30, 30, 30), 6, 10, c);
    make_part(P_BODY, V(0, 0, 110));
    part_begin();
    for (int r = 0; r < 2; r++) {
        xf_t saved = *rm_xf(M);
        *rm_xf(M) = xf_rot(V(0, 0, 0), r ? 60 : -30, r * 90.f, 0);
        for (int i = 0; i < 16; i++) {
            float a = 2 * PI * i / 16;
            BR(V(cosf(a) * 52, sinf(a) * 52, 0), V(8, 2.5f, 2.5f), 0, RAD2DEG(a) + 90, 0, cmul(c, 0.9f));
        }
        *rm_xf(M) = saved;
    }
    make_part(P_TAIL, V(0, 0, 110));
}

// ---------------------------------------------------------------- hats

// Hats are models of their own (a single part), by level: 0 Sparky's, 1..5 the locals', 6 the elder's
static void build_hat(int level)
{
    part_begin();
    if (level == 0) {
        // Sparky's design: aesthetically pleasing and mechanically brilliant
        PRI(V(0, 0, 0), 14, 3, 10, Styro, -1);
        PRI(V(0, 0, 3), 9, 16, 10, Styro, 8);
        PRI(V(0, 0, 19), 8, 2, 10, Brass, -1);
        PRI(V(0, 0, 21), 6, 8, 8, Styro, 4);
        for (int s = -1; s <= 1; s += 2) {
            xf_t saved = *rm_xf(M);
            *rm_xf(M) = xf_rot(V(0, s * 9.5f, 11), 0, 0, 90);
            PRI(V(0, 0, -1), 6, 2, 8, Brass, -1);
            DETAIL for (int t = 0; t < 8; t++) {
                float a = t * PI / 4;
                B(V(cosf(a) * 6.5f, sinf(a) * 6.5f, 0), V(1.5f, 1.5f, 1.2f), Brass);
            }
            *rm_xf(M) = saved;
        }
        PRI(V(0, 0, 29), 0.8f, 14, 4, Chrome, -1);
        rm_diamond(M, V(0, 0, 45), 2.5f, Cyan, 1);
        make_part(P_HAT, V(0, 0, 0));
        return;
    }
    // styrofoam towers: the more tiers and twiddly bits, the higher the status
    float z = 0, r = 15 + level * 1.5f;
    PRI(V(0, 0, z), r + 6, 3, 8, Styro, -1);
    z += 3;
    for (int i = 0; i < level; i++) {
        float h = 10 + 2.f * i;
        rm_prism(M, V(0, 0, z), r, h, lod ? 5 : 8, i % 2 ? cmul(Styro, 0.92f) : Styro, r * 0.85f);
        z += h;
        r *= 0.85f;
        if (i >= 1 && !lod) {
            // little styrofoam balls stuck round the rim
            for (int b = 0; b < 4 + i; b++) {
                float a = 2 * PI * b / (4 + i) + i;
                rm_pip(M, V(cosf(a) * r, sinf(a) * r, z - 2), 3.5f, Styro);
            }
        }
    }
    PRI(V(0, 0, z), r * 0.6f, 8 + level * 2.f, 6, Styro, 0);
    if (level == 6) {
        for (int s = 0; s < 4; s++) {
            float a = s * PI / 2 + PI / 4;
            PRI(V(cosf(a) * 20, sinf(a) * 20, 10), 4, 40, 5, Styro, 0);
        }
        PRI(V(0, 0, 3), 22, 4, 8, Brass, -1);
    }
    make_part(P_HAT, V(0, 0, 0));
}

// The same people a dozen pixels tall: a robe, a head and a hat, all one piece (arg: their kind,
// their hat's level, their variant)
static int hat_level(const rig_t *r) { return r->kind == CR_ELDER ? 6 : r->kind == CR_LOCAL ? clampi(r->variant % 5 + 1, 1, 5) : 0; }

static void build_tiny(int arg)
{
    creature_t kind = arg >> 8;
    int level = (arg >> 4) & 15, variant = arg & 15;
    cur->height = kind == CR_ELDER ? 200 : 185;
    part_begin();
    rm_prism(M, V(0, 0, 0), 33, 160, 4, robe_of(kind, variant), 0);
    rm_sphere(M, V(2, 0, 156), V(13, 12, 17), 2, 4, skin_of(kind), false);
    if (level) {
        float h = 11 + 2.f * level, r = 15 + level * 1.5f;
        for (int i = 0; i < level; i++) h += 10 + 2.f * i;
        rm_prism(M, V(2, 0, 168), r + 5, h * 1.15f, 4, Styro, 0);
    }
    make_part(P_BODY, V(0, 0, 0));
}

// ---------------------------------------------------------------- building

static const model_t *get_model(int key, void (*build)(int), int arg)
{
    if (lod) key |= 0x100000;
    if (mid) key |= 0x400000;
    for (int i = 0; i < cache_n; i++)
        if (cache[i].key == key) return cache[i].m;
    assertf(cache_n < MAX_MODELS, "too many models");
    cur = calloc(1, sizeof *cur);
    model_tris = 0;
    build(arg);
    if (lod && !mid && !(key & 0x10000)) merge_parts();
#ifdef DEV_CHAPTER
    debugf("model %05x%s: %d tris\n", key & 0x6FFFFF, lod ? " (far)" : "", model_tris);   // (2xxxxx: tiny, 4xxxxx: for half a screen)
#endif
    cache[cache_n].key = key;
    cache[cache_n].m = cur;
    cache_n++;
    return cur;
}

static void build_kind(int key)
{
    creature_t kind = key >> 8;
    int variant = key & 0xFF;
    switch (kind) {
    case CR_SPARKY: build_cat(1.3f, C3(0.52f, 0.56f, 0.64f), C3(0.3f, 0.33f, 0.4f), White, true, false, false); break;
    case CR_ALLEYCAT: {
        static const col3 furs[4] = { { 0.85f, 0.45f, 0.15f }, { 0.14f, 0.13f, 0.15f }, { 0.55f, 0.42f, 0.3f }, { 0.75f, 0.72f, 0.65f } };
        static const col3 stripes[4] = { { 0.6f, 0.28f, 0.08f }, { 0.05f, 0.05f, 0.06f }, { 0.3f, 0.2f, 0.12f }, { 0.35f, 0.3f, 0.25f } };
        build_cat(1.05f, furs[variant % 4], stripes[variant % 4], C3(0.8f, 0.75f, 0.7f), false, true, false);
        break;
    }
    case CR_MEATBALL: build_cat(2.3f, C3(0.66f, 0.52f, 0.4f), C3(0.42f, 0.32f, 0.25f), C3(0.85f, 0.78f, 0.7f), false, true, false); break;
    case CR_WHISKERTRON: build_cat(1.9f, C3(0.82f, 0.8f, 0.78f), C3(0.55f, 0.53f, 0.55f), C3(0.95f, 0.93f, 0.9f), false, false, true); break;
    case CR_LEO: case CR_LOCAL: case CR_ELDER: case CR_VILLAGER: build_human(kind, variant); break;
    case CR_PIRATEDOG: build_dog(false); break;
    case CR_CAPTAIN: build_dog(true); break;
    case CR_ROBOT: build_robot(); break;
    case CR_TURRET: build_turret(); break;
    case CR_ORB: build_orb(); break;
    case CR_BOGBLOB: build_blob(variant); break;
    case CR_FLUFF: build_fluff(false); break;
    case CR_FLUFFBIG: build_fluff(true); break;
    case CR_BEING: build_being(variant); break;
    default: break;
    }
}

void rig_build(rig_t *r, creature_t kind, int variant)
{
    // only what tells them apart picks the model
    int v = 0;
    switch (kind) {
    case CR_ALLEYCAT: v = variant % 4; break;
    case CR_LOCAL: v = variant % 3; break;
    case CR_VILLAGER: v = variant <= 3 ? variant : 1 + variant % 3; break;
    case CR_BOGBLOB: v = variant == 1; break;
    case CR_BEING: v = variant % 4; break;
    default: break;
    }
    *r = (rig_t){ .kind = kind, .variant = variant, .scale = 1, .lod = 1, .tint = WHITE, .flash_color = C3(1, 0.2f, 0.1f) };
    r->model = get_model((kind << 8) | v, build_kind, (kind << 8) | v);
    r->model_far = NULL;
    if (kind != CR_SPARKY && kind != CR_FLUFFBIG) {
        lod = true;
        r->model_far = get_model((kind << 8) | v, build_kind, (kind << 8) | v);
        lod = false;
    }
    r->model_mid = NULL;
    if (kind == CR_SPARKY || kind == CR_LEO) {
        lod = mid = true;
        r->model_mid = get_model((kind << 8) | v, build_kind, (kind << 8) | v);
        lod = mid = false;
    }
    r->height = r->model->height;
    for (int p = 0; p < P_COUNT; p++) r->part[p] = xf_ident();
    r->whole = xf_ident();
    if (kind == CR_LOCAL || kind == CR_ELDER) rig_set_hat(r, true);
}

void rig_set_hat(rig_t *r, bool on)
{
    r->model_tiny = NULL;
    if (!on) { r->hat = r->hat_far = r->hat_mid = NULL; return; }
    int level = r->kind == CR_SPARKY ? 0 : hat_level(r) ? hat_level(r) : -1;
    r->hat = level < 0 ? NULL : get_model(0x10000 | level, build_hat, level);
    r->hat_far = r->hat_mid = NULL;
    if (level == 0) {
        lod = mid = true;
        r->hat_mid = get_model(0x10000 | level, build_hat, level);
        lod = mid = false;
    }
    if (level > 0) {
        lod = true;
        r->hat_far = get_model(0x10000 | level, build_hat, level);
        int who = (r->kind << 8) | (level << 4) | (r->kind == CR_LOCAL ? r->variant % 3 : 0);
        r->model_tiny = get_model(0x200000 | who, build_tiny, who);
        lod = false;
    }
}

// ---------------------------------------------------------------- animation

static float ease_in_out(float a, float b, float t, float exp)
{
    // FMath::InterpEaseInOut
    float k = t < 0.5f ? 0.5f * powf(2 * t, exp) : 1 - 0.5f * powf(2 * (1 - t), exp);
    return lerpf(a, b, k);
}

void rig_animate(rig_t *r, float dt, const pose_t *P)
{
    const model_t *m = r->model;
    r->time += dt;
    float move = clampf(P->speed / 600, 0, 1.2f);
    creature_t k = r->kind;
    bool cat = k == CR_SPARKY || k == CR_ALLEYCAT || k == CR_MEATBALL || k == CR_FLUFF || k == CR_WHISKERTRON;
    float size = k == CR_MEATBALL ? 2.3f : k == CR_WHISKERTRON ? 1.9f : 1;
    r->phase += dt * (cat ? 14 : 9) * maxf(move, 0) / sqrtf(size);
    float sw = sinf(r->phase);

    float rot[P_COUNT][3] = { { 0 } };
    vec3 off[P_COUNT] = { { 0 } };
    vec3 pscale[P_COUNT];
    for (int i = 0; i < P_COUNT; i++) pscale[i] = V(1, 1, 1);

    // whole-body tumbles: somersault, velcro cling, crouch
    float whole_pitch = 0;
    if (P->flip > 0) whole_pitch = -360 * ease_in_out(0, 1, P->flip, 1.6f);
    if (P->cling) whole_pitch = 70;
    vec3 center = V(0, 0, r->height * 0.45f * r->scale);
    xf_t q = xf_rot(V(0, 0, 0), whole_pitch, 0, 0);
    vec3 qc = xf_dir(&q, center);
    q.p = vadd(V(0, 0, r->base_z), vsub(center, qc));
    r->whole = xf_scale(q, vmul(V(1 + 0.15f * P->crouch, 1 + 0.15f * P->crouch, 1 - 0.35f * P->crouch), r->scale));
    if (r->model_far && !r->posed && r->settled) return;   // (too far off for its limbs to show)
    r->posed = false;
    r->settled = true;

    if (k == CR_TURRET) {
        // recoil (attack), the housing nodding toward its aim
        off[P_PROP] = V(-14 * P->attack, 0, 0);
        off[P_HEAD] = V(-4 * P->attack, 0, 0);
    } else if (k == CR_ORB) {
        off[P_BODY] = V(0, 0, sinf(r->time * 2.2f) * 14);
        rot[P_BODY][1] = r->time * 70;
        float s = 1 + 0.08f * sinf(r->time * 5);
        pscale[P_BODY] = V(s, s, s);
    } else if (k == CR_BEING) {
        float bob = sinf(r->time * 1.8f) * 12;
        off[P_BODY] = V(0, 0, bob);
        off[P_TAIL] = V(0, 0, bob);
        rot[P_TAIL][0] = 0; rot[P_TAIL][1] = r->time * 40; rot[P_TAIL][2] = sinf(r->time) * 10;
        float s = 1 + 0.06f * sinf(r->time * 3) + 0.2f * P->talk / 3;
        pscale[P_BODY] = V(s, s, s);
    } else if (k == CR_BOGBLOB) {
        float sqz = P->air ? 1 + clampf(P->vz / 1500, -0.3f, 0.4f) : 1 + 0.12f * sinf(r->time * 7);
        pscale[P_BODY] = V(1 / sqrtf(sqz), 1 / sqrtf(sqz), sqz);
    } else {
        float bob = fabsf(sw) * 3 * move * size;
        float talk_nod = P->talk > 0 ? sinf(r->time * 14) * 6 : 0;
        float dizzy = P->dizzy ? sinf(r->time * 6) * 20 : 0;
        if (cat) {
            float leg = 38 * sw * minf(move, 1);
            if (P->air && !P->cling) {
                // stretched out mid-leap
                float st = P->vz > 0 ? 1 : 0.6f;
                rot[P_LEGFL][0] = rot[P_LEGFR][0] = 50 * st;
                rot[P_LEGBL][0] = rot[P_LEGBR][0] = -45 * st;
            } else {
                rot[P_LEGFL][0] = leg; rot[P_LEGBR][0] = leg;
                rot[P_LEGFR][0] = -leg; rot[P_LEGBL][0] = -leg;
            }
            if (P->attack > 0) {
                // a big right hook
                float a = sinf(P->attack * PI);
                rot[P_LEGFR][0] = 110 * a; rot[P_LEGFR][1] = -30 * a;
                rot[P_BODY][0] = 8 * a; rot[P_BODY][2] = -10 * a;
            } else {
                rot[P_BODY][0] = P->air ? clampf(P->vz / 40, -15, 15) : 0;
            }
            if (P->weld) {
                float w = sinf(r->time * 30) * 6;
                rot[P_LEGFL][0] = 70 + w;
                rot[P_LEGFR][0] = 70 - w;
            }
            off[P_BODY] = V(0, 0, bob);
            off[P_HEAD] = V(0, 0, bob * 0.7f);
            rot[P_HEAD][0] = talk_nod + (P->weld ? -15 : 0);
            rot[P_HEAD][2] = dizzy;
            rot[P_TAIL][0] = P->air ? 25 : 0;
            rot[P_TAIL][1] = sinf(r->time * 2.5f) * 18 + sw * 10 * move;
        } else {
            // two-legged: people, pirate dogs, robots. LegFL/FR are legs, LegBL/BR are arms
            float leg = 32 * sw * minf(move, 1);
            rot[P_LEGFL][0] = P->air ? 25 : leg;
            rot[P_LEGFR][0] = P->air ? -20 : -leg;
            rot[P_LEGBL][0] = -leg * 0.8f;
            rot[P_LEGBL][2] = P->air ? 40 : 0;
            float arm_r = leg * 0.8f;
            if (P->attack > 0) {
                // raise, then hack down
                arm_r = P->attack < 0.4f ? lerpf(0, 160, P->attack / 0.4f) : lerpf(160, 50, (P->attack - 0.4f) / 0.6f);
            } else if (k == CR_LEO) {
                arm_r = 45 + leg * 0.3f;   // soup can held up, always
            }
            rot[P_LEGBR][0] = arm_r;
            rot[P_LEGBR][2] = P->air ? -40 : 0;
            float slouch = k == CR_LEO ? 6 : 0;
            rot[P_BODY][0] = -slouch;
            rot[P_BODY][2] = sw * 3 * move;
            off[P_BODY] = V(0, 0, bob);
            off[P_HEAD] = V(slouch * 0.8f, 0, bob);
            off[P_LEGBL] = V(0, 0, bob);
            off[P_LEGBR] = V(0, 0, bob);
            rot[P_HEAD][0] = talk_nod - slouch * 0.5f;
            rot[P_HEAD][2] = dizzy;
            if (m->block[P_PROP]) {
                // the prop rides along with the right hand
                vec3 shoulder = m->pivot[P_LEGBR];
                vec3 hand = vsub(m->pivot[P_PROP], shoulder);
                xf_t aq = xf_rot(V(0, 0, 0), arm_r, 0, P->air ? -40 : 0);
                aq.p = vadd(shoulder, xf_dir(&aq, hand));
                r->part[P_PROP] = aq;
            }
        }
    }
    for (int i = 0; i < P_COUNT; i++) {
        if (i == P_PROP && k != CR_BEING && k != CR_BOGBLOB && k != CR_TURRET && k != CR_ORB && !cat && m->block[P_PROP]) continue;   // (worked out above)
        xf_t x = xf_rot(vadd(m->pivot[i], off[i]), rot[i][0], rot[i][1], rot[i][2]);
        r->part[i] = xf_scale(x, pscale[i]);
    }
}

static vec3 eye;
static float eye_lod = 1;
void rig_set_eye(vec3 e, float lod)
{
    eye = e;
    eye_lod = lod;
}

void rig_draw(rig_t *r, vec3 at, float yaw)
{
    if (r->hidden) return;
    float d2 = vdot(vsub(at, eye), vsub(at, eye)), far_d = LOD_DIST * (r->model_mid ? 1 : eye_lod) * r->lod * maxf(1, r->scale);
    bool far = r->model_far && d2 > sq(far_d), tiny = far && r->model_tiny && d2 > sq(far_d * TINY);
    if (!far) r->posed = true;
    bool half = !far && eye_lod < 1 && r->model_mid && d2 > sq(MID_DIST);
    const model_t *m = tiny ? r->model_tiny : far ? r->model_far : half ? r->model_mid : r->model;
    const model_t *hat = tiny ? NULL : far && r->hat_far ? r->hat_far : half && r->hat_mid ? r->hat_mid : r->hat;
    xf_t actor = xf_rot(at, 0, yaw, 0);
    xf_t root = xf_mul(actor, r->whole);
    // tint above 1 (ghosts) brightens: what the tint can't reach goes into the flash
    col3 t = r->tint, extra = C3(maxf(0, t.r - 1) * 0.35f, maxf(0, t.g - 1) * 0.35f, maxf(0, t.b - 1) * 0.35f);
    col3 fl = cadd(extra, cmul(r->flash_color, clampf(r->flash, 0, 1)));
    draw_tint(C3(minf(t.r, 1), minf(t.g, 1), minf(t.b, 1)), fl);
    xf_t head = xf_ident();
    if (m->whole) {
        draw_block(m->whole, &root);
        head = xf_mul(root, xf_at(m->pivot[P_HEAD]));
    } else {
        for (int i = 0; i < P_COUNT; i++) {
            if (!m->block[i] || i == P_HAT) continue;
            xf_t x = xf_mul(root, r->part[i]);
            if (i == P_HEAD) head = x;
            draw_block(m->block[i], &x);
        }
    }
    if (hat && hat->block[P_HAT]) {
        // on the head (or where a head would be)
        xf_t at_head;
        if (r->kind == CR_SPARKY) at_head = xf_uscale(xf_at(vmul(V(6, 0, 13), 1.3f)), 1.3f);
        else at_head = xf_at(V(2, 0, 30));
        xf_t x = (m->block[P_HEAD] || m->whole) ? xf_mul(head, at_head) : xf_mul(root, at_head);
        draw_block(hat->block[P_HAT], &x);
    }
}

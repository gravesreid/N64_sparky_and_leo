// The chapters' worlds, built in code as the Unreal version's Levels.cpp built them (and with
// the same numbers): blocks into the level geometry, then the actors. Chapter 10 is the N64's own.

#include "game.h"

#define W WHITE
static col3 rgb(float r, float g, float b) { return C3(r, g, b); }

// ---------------------------------------------------------------- building helpers

static void Block(vec3 c, vec3 h, tex_id t, col3 col, float ts, float yaw) { w_block(c, h, t, col, ts, yaw, true, 0); }
// a block given by its bottom-centre and top height: easier for floors and walls
static void Slab(float x, float y, float hx, float hy, float z0, float z1, tex_id t, col3 col, float ts)
{
    w_block(V(x, y, (z0 + z1) * 0.5f), V(hx, hy, (z1 - z0) * 0.5f), t, col, ts, 0, true, 0);
}
#define SLAB(x, y, hx, hy, z0, z1, t) Slab(x, y, hx, hy, z0, z1, t, W, 256)
static void Deco(vec3 c, vec3 h, tex_id t, col3 col, float ts, float yaw) { w_block(c, h, t, col, ts, yaw, false, 0); }
static void Wall(vec3 c, vec3 h, float yaw) { w_block(c, h, T_INVISIBLE, W, 256, yaw, true, 0); }
static void Cyl(vec3 base, float r, float h, int sides, tex_id t, col3 col, bool solid, float top_r) { w_cyl(base, r, h, sides, t, col, solid, top_r); }
#define CYL(base, r, h, sides, t) Cyl(base, r, h, sides, t, W, true, -1)
static void Ramp(vec3 bc, float hx, float hy, float rise, tex_id t, float yaw, col3 col) { w_ramp(bc, hx, hy, rise, t, yaw, col); }
static void Lamp(vec3 p, col3 c, float r, float bulb) { w_lamp(p, c, r, bulb); }
static void GBox(vec3 c, vec3 h, col3 col) { rm_box(w_glow(c), c, h, col, 0); }
static void GBoxR(vec3 c, vec3 h, float p, float y, float r, col3 col) { rm_box_rot(w_glow(c), c, h, p, y, r, col); }
static void GSphere(vec3 c, vec3 r, int rings, int segs, col3 col) { rm_sphere(w_glow(c), c, r, rings, segs, col, false); }
static void GDiamond(vec3 c, float r, col3 col, float tall) { rm_diamond(w_glow(c), c, r, col, tall); }
static void DSphere(tex_id t, vec3 c, vec3 r, int rings, int segs, col3 col) { rm_sphere(w_detail(t, c), c, r, rings, segs, col, false); }

static void Nip(vec3 p) { spawn_pickup(PK_CATNIP, p, true); }
static void NipLine(vec3 a, vec3 b, int n)
{
    for (int i = 0; i < n; i++) Nip(vlerp(a, b, n == 1 ? 0.5f : (float)i / (n - 1)));
}
static void NipRing(vec3 c, float r, int n, float phase)
{
    for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n + phase;
        Nip(vadd(c, V(cosf(a) * r, sinf(a) * r, 0)));
    }
}
static enemy_t *Foe(enemy_kind t, vec3 feet, int var, float leash)
{
    enemy_t *e = spawn_enemy(t, feet, frange(0, 360), var);
    if (e && leash >= 0) enemy_set_leash(e, leash);
    return e;
}
static npc_t *Ghost(creature_t k, vec3 feet, float yaw, const char *id, col3 tint)
{
    npc_t *n = spawn_npc(k, 1, feet, yaw, id, true, false);
    if (n) {
        rig_set_hat(&n->rig, false);
        n->rig.tint = tint;
    }
    return n;
}

// ================================================================ chapter 1: Cranberry Plasma

// Sparky's ship, parked at base facing +X
static void SparkyShip(vec3 base)
{
    col3 hull = rgb(0.85f, 0.88f, 0.92f), trim = rgb(0.95f, 0.75f, 0.2f), dark = rgb(0.4f, 0.42f, 0.48f);
    Block(vadd(base, V(0, 0, 200)), V(420, 150, 110), T_HULL, hull, 256, 0);
    Block(vadd(base, V(500, 0, 190)), V(90, 115, 85), T_HULL, hull, 256, 0);
    Block(vadd(base, V(620, 0, 180)), V(40, 70, 55), T_HULL, trim, 256, 0);
    Deco(vadd(base, V(420, 0, 300)), V(110, 100, 30), T_GLASS, W, 256, 0);
    Block(vadd(base, V(-50, 0, 102)), V(380, 155, 12), T_HULL, trim, 256, 0);
    Block(vadd(base, V(-60, 0, 312)), V(300, 120, 6), T_HULL, trim, 256, 0);
    for (int k = -1; k <= 1; k += 2) {
        float S = (float)k;
        Block(vadd(base, V(-80, S * 330, 170)), V(220, 180, 14), T_HULL, hull, 256, 0);   // wings
        Block(vadd(base, V(-200, S * 505, 230)), V(110, 10, 80), T_HULL, trim, 256, 0);   // wingtip fins
        Block(vadd(base, V(-470, S * 95, 200)), V(70, 60, 60), T_HULL, dark, 256, 0);     // engines
        GBox(vadd(base, V(-545, S * 95, 200)), V(8, 45, 45), rgb(0.4f, 0.8f, 1));
        for (int x = -1; x <= 1; x += 2) Block(vadd(base, V(x * 250.f, S * 100, 45)), V(14, 14, 50), T_HULL, dark, 256, 0);   // landing legs
    }
    Block(vadd(base, V(-500, 0, 380)), V(70, 14, 120), T_HULL, trim, 256, 0);   // tail fin
    // the boarding ramp, down to the pad on the -Y side
    Ramp(vadd(base, V(0, -280, 0)), 60, 140, 90, T_HULL, 90, rgb(0.6f, 0.62f, 0.68f));
}

// A round hut with a styrofoam roof
static void Hut(vec3 base, float r, float h)
{
    CYL(base, r, h, 10, T_STUCCO);
    Cyl(vadd(base, V(0, 0, h)), r + 50, r * 0.9f, 10, T_STYRO, W, true, 20);
    Deco(vadd(base, V(r - 5, 0, 90)), V(8, 55, 90), T_PLANKS, rgb(0.5f, 0.3f, 0.25f), 256, 0);   // door
    Lamp(vadd(base, V(r + 40, 0, 220)), rgb(1, 0.4f, 0.7f), 600, 14);
}

// An alien plant: a curly stalk with a glowing bulb
static void Plant(vec3 base, float h, col3 glow)
{
    Cyl(base, 14, h, 6, T_WHITE, rgb(0.3f, 0.6f, 0.35f), false, 8);
    GDiamond(vadd(base, V(0, 0, h + 20)), 26, glow, 1);
    GDiamond(vadd(base, V(0, 0, h + 20)), 50, cmul(glow, 0.25f), 0.8f);
}

// A merchant's stall with its keeper and (after the hat) its wares
static void Stall(vec3 base, float yaw, pickup_kind ware, const char *id, int var)
{
    vec3 F = yaw_vec(yaw), R = yaw_vec(yaw + 90);
    Block(vadd(base, V(0, 0, 50)), V(80, 160, 50), T_PLANKS, rgb(0.75f, 0.5f, 0.35f), 128, yaw);
    for (int s = -1; s <= 1; s += 2)
        Block(vadd(vadd(vmad(base, R, 150.f * s), vmul(F, -60)), V(0, 0, 160)), V(8, 8, 160), T_PLANKS, rgb(0.6f, 0.4f, 0.3f), 128, yaw);
    Deco(vadd(vmad(base, F, -40), V(0, 0, 330)), V(130, 190, 10), T_AWNING, W, 128, yaw);
    spawn_npc(CR_LOCAL, var, vmad(base, F, -140), yaw, id, true, false);
    spawn_pickup(ware, vadd(base, V(0, 0, 135)), false);
}

static level_setup_t Chapter1(void)
{
    theme.ambient = rgb(0.62f, 0.56f, 0.62f);
    theme.sun = rgb(0.5f, 0.42f, 0.38f);
    theme.sun_dir = vnorm(V(0.3f, 0.5f, 0.8f));
    theme.fog = rgb(0.7f, 0.38f, 0.5f);
    theme.fog_start = 5000;
    theme.fog_end = 28000;
    theme.sky_top = rgb(0.12f, 0.04f, 0.24f);
    theme.sky_horizon = rgb(0.95f, 0.45f, 0.45f);
    theme.sky_bottom = rgb(0.35f, 0.08f, 0.15f);
    theme.stars = 250;
    theme.kill_z = -40;
    theme.gravity = 2.4f;

    // the cranberry bog everything stands in (its top: nobody sees the rest)
    // (in pieces, so only those in sight are drawn)
    for (int gx = 0; gx < 15; gx++)
        for (int gy = 0; gy < 15; gy++) {
            float S = 5632, x = (gx - 7.5f) * S + 2500, y = (gy - 7.5f) * S;   // (11 of its tiles)
            vec3 mid = V((gx / 3 * 3 - 6) * S + 2500, (gy / 3 * 3 - 6) * S, 0);
            rm_grid(w_deco(T_BOG, mid), V(x, y, -58), V(S, 0, 0), V(0, S, 0), 1, 1, V(0, 0, 1), W, 0, 0, 11, 11);
        }
    rstream R = rs_make(11);
    for (int i = 0; i < 60; i++) {
        // giant cranberries bobbing in the bog
        vec3 P = V(rs_range(&R, -9000, 14000), rs_range(&R, -9000, 9000), -70);
        if (fabsf(P.y) < (P.x > -5600 && P.x <= -1500 ? 1100 : 2200) && P.x > -5600 && P.x < 8000) continue;
        float S = rs_range(&R, 60, 160);
        DSphere(T_WHITE, P, V(S, S, S), 3, 6, rgb(0.75f, 0.08f, 0.2f));
    }
    // distant mesas
    for (int i = 0; i < 14; i++) {
        float A = 2 * PI * i / 14 + 0.2f;
        float D = rs_range(&R, 14000, 20000);
        vec3 P = vadd(V(3000, 0, 0), V(cosf(A) * D, sinf(A) * D, -400));
        float r = rs_range(&R, 1200, 2500), h = rs_range(&R, 1500, 4000), tr = rs_range(&R, 600, 1200);
        Cyl(P, r, h, 7, T_ROCK, rgb(0.8f, 0.5f, 0.55f), false, tr);
    }
    // two moons
    w_sky_body(V(-30000, 60000, 40000), V(5000, 5000, 5000), cmul(rgb(0.95f, 0.85f, 0.7f), 0.8f));
    w_sky_body(V(40000, 45000, 25000), V(2500, 2500, 2500), cmul(rgb(0.6f, 0.9f, 1), 0.7f));

    // ---- landing pad island, with jelly hill to the north
    Slab(0, 0, 1200, 1200, -400, 0, T_GRASS, W, 384);
    Slab(0, 1700, 900, 500, -400, 0, T_GRASS, W, 384);
    CYL(V(-300, 0, 0), 520, 16, 12, T_PAD);
    for (int i = 0; i < 8; i++) {
        float A = 2 * PI * i / 8;
        Lamp(V(-300 + cosf(A) * 500, sinf(A) * 500, 40), rgb(0.3f, 0.7f, 1), 350, 10);
    }
    SparkyShip(V(-300, 0, 16));
    spawn_goal("Ship", V(-300, -470, 0), 170, false);
    spawn_buddy(CR_LEO, V(300, -700, 120), 0);
    spawn_checkpoint(V(500, 500, 0), 0, T_WHITE);
    NipLine(V(300, -500, 40), V(1000, -500, 40), 4);
    for (int k = -1; k <= 1; k += 2) {
        float X = 900.f * k;
        Plant(V(X, -900, 0), 240, rgb(1, 0.4f, 0.8f));
        Plant(V(X * 0.7f, 950, 0), 300, rgb(0.4f, 1, 0.8f));
    }

    // jelly hill: terraces up to styrofoam #5, with bog blobs
    SLAB(-100, 1650, 650, 420, 0, 140, T_JELLY);
    SLAB(-50, 1750, 450, 300, 140, 280, T_JELLY);
    SLAB(0, 1850, 280, 200, 280, 420, T_JELLY);
    SLAB(50, 1900, 130, 110, 420, 560, T_JELLY);
    Ramp(V(-300, 1090, 0), 140, 120, 140, T_JELLY, 90, W);
    spawn_pickup(PK_STYRO, V(50, 1900, 620), true);
    Foe(EN_BOGBLOB, V(-300, 1500, 140), 0, 700);
    Foe(EN_BOGBLOB, V(200, 1650, 280), 0, 600);
    Foe(EN_SPIKER, V(-200, 1850, 420), 0, 500);
    NipLine(V(-500, 1450, 190), V(-100, 1650, 330), 3);
    NipLine(V(150, 1750, 470), V(-80, 1900, 470), 2);

    // ---- the bridge to the village
    Slab(1700, 0, 520, 150, -30, 0, T_PLANKS, W, 128);
    for (float X = 1200; X <= 2200; X += 250)
        for (int s = -1; s <= 1; s += 2) Cyl(V(X, s * 150.f, -60), 12, 170, 4, T_PLANKS, rgb(0.6f, 0.4f, 0.3f), true, -1);
    Deco(V(1700, 150, 90), V(520, 3, 3), T_WHITE, rgb(0.8f, 0.7f, 0.5f), 256, 0);
    Deco(V(1700, -150, 90), V(520, 3, 3), T_WHITE, rgb(0.8f, 0.7f, 0.5f), 256, 0);
    NipLine(V(1300, 0, 40), V(2100, 0, 40), 5);

    // ---- the village plaza
    Slab(4000, 0, 1800, 1800, -400, 0, T_GRASS, W, 384);
    SLAB(4000, 0, 900, 900, 0, 8, T_TILE);
    spawn_checkpoint(V(2900, -350, 0), 0, T_WHITE);
    NipRing(V(4000, 0, 50), 450, 8, 0);
    // the elder's dais and the great hat hall behind it
    CYL(V(4750, 0, 8), 360, 60, 12, T_TILE);
    CYL(V(4750, 0, 68), 260, 50, 12, T_TILE);
    Ramp(V(4300, 0, 8), 100, 140, 60, T_TILE, 0, W);
    spawn_npc(CR_ELDER, 0, V(4800, 0, 118), 180, "Elder", true, false);
    CYL(V(5450, 0, 0), 420, 700, 12, T_STUCCO);
    Cyl(V(5450, 0, 700), 500, 300, 12, T_STYRO, W, true, 320);
    Cyl(V(5450, 0, 1000), 320, 250, 12, T_STYRO, W, true, 170);
    Cyl(V(5450, 0, 1250), 170, 300, 10, T_STYRO, W, true, 0);
    Lamp(V(4750, 0, 500), rgb(1, 0.85f, 0.6f), 900, 0);
    for (int i = 0; i < 6; i++) {
        float A = PI * 0.6f + PI * 0.8f * i / 5.f;
        Lamp(vadd(V(4750, 0, 0), V(cosf(A) * 420, sinf(A) * 420, 220)), i % 2 ? rgb(1, 0.3f, 0.6f) : rgb(0.3f, 0.8f, 1), 500, 14);
        Cyl(vadd(V(4750, 0, 0), V(cosf(A) * 420, sinf(A) * 420, 0)), 10, 210, 6, T_STYRO, W, true, -1);
    }
    // huts round the edge
    Hut(V(4300, 1450, 0), 260, 360);
    Hut(V(5000, 1300, 0), 220, 300);
    Hut(V(4000, -1450, 0), 260, 340);
    Hut(V(5100, -1350, 0), 230, 320);
    // merchants (wares appear once Sparky has his hat)
    Stall(V(3650, 600, 8), -90, PK_PEANUTBUTTER, "Merchant0", 1);
    Stall(V(4350, 600, 8), -90, PK_CATFOOD, "Merchant1", 2);
    Stall(V(3650, -600, 8), 90, PK_TANG, "Merchant2", 3);
    Stall(V(4350, -600, 8), 90, PK_SOUP, "Merchant3", 4);
    spawn_pickup(PK_DRIVEPART, V(4600, 0, 150), false);
    // townsfolk
    spawn_npc(CR_LOCAL, 0, V(3700, 250, 8), 30, "Local0", true, false);
    spawn_npc(CR_LOCAL, 2, V(3800, -200, 8), -60, "Local1", true, false);
    spawn_npc(CR_LOCAL, 3, V(4400, 300, 8), 200, "Local2", true, false);
    spawn_npc(CR_LOCAL, 1, V(3200, 0, 8), 0, "Local3", true, false);

    // ---- styrofoam #1: the old hat tower (a spiral of hat-brim platforms)
    vec3 tower = V(2900, -1250, 0);
    CYL(tower, 130, 1050, 10, T_STYRO);
    for (int i = 0; i < 7; i++) {
        float A = -PI * 0.5f + i * PI / 3.f;
        vec3 P = vadd(tower, V(cosf(A) * 380, sinf(A) * 380, 0));
        float Z = 150.f * (i + 1);
        Cyl(vadd(P, V(0, 0, Z - 40)), 150, 40, 10, T_STYRO, i % 2 ? rgb(0.92f, 0.92f, 0.88f) : W, true, -1);
        Cyl(vadd(P, V(0, 0, Z - 150)), 30, 110, 6, T_STYRO, rgb(0.85f, 0.85f, 0.8f), false, -1);
        Nip(vadd(P, V(0, 0, Z + 40)));
    }
    CYL(vadd(tower, V(0, 0, 1160)), 230, 40, 12, T_STYRO);
    spawn_pickup(PK_STYRO, vadd(tower, V(0, 0, 1260)), true);
    spawn_npc(CR_LOCAL, 4, vadd(tower, V(-400, 300, 0)), 0, "Tower", true, false);

    // ---- styrofoam #2: the velcro party hall
    vec3 hall = V(3200, 1350, 0);
    SLAB(hall.x, hall.y + 380, 520, 30, 0, 1500, T_STUCCO);   // back wall
    SLAB(hall.x - 520, hall.y, 30, 400, 0, 1500, T_STUCCO);   // side walls
    SLAB(hall.x + 520, hall.y, 30, 400, 0, 1500, T_STUCCO);
    Slab(hall.x, hall.y, 520, 400, 0, 10, T_TILE, rgb(0.8f, 0.6f, 0.9f), 256);
    w_velcro(V(hall.x - 230, hall.y + 100, 760), V(40, 220, 600));
    w_velcro(V(hall.x + 190, hall.y + 100, 660), V(40, 220, 600));
    spawn_pickup(PK_STYRO, V(hall.x - 230, hall.y + 100, 1430), true);
    NipLine(V(hall.x - 20, hall.y + 100, 450), V(hall.x - 20, hall.y + 100, 1050), 4);
    rstream RD = rs_make(21);
    for (int i = 0; i < 5; i++) {
        spawn_npc(CR_LOCAL, i + 1, V(hall.x - 350 + i * 170.f, hall.y - 250 + (i % 2) * 80.f, 10), rs_range(&RD, 0, 360), "", false, true);
        Lamp(V(hall.x - 400 + i * 200.f, hall.y + 300, 900), i % 2 ? rgb(1, 0.2f, 0.8f) : rgb(0.2f, 1, 0.6f), 700, 20);
    }
    spawn_npc(CR_LOCAL, 3, V(hall.x + 100, hall.y - 520, 0), -90, "Velcro", true, false);
    Deco(V(hall.x, hall.y - 395, 1300), V(500, 6, 60), T_VELCRO, rgb(1, 0.6f, 0.8f), 256, 0);

    // ---- styrofoam #3: across the bog on sinking lily pads
    spawn_npc(CR_LOCAL, 2, V(5650, -900, 0), 0, "Bog", true, false);
    vec3 pads_at[4] = { V(6100, -1000, -25), V(6450, -1180, -25), V(6800, -950, -25), V(7150, -1150, -25) };
    for (int i = 0; i < 4; i++) {
        spawn_mover(pads_at[i], V(110, 110, 15), T_LILY, W, MV_SINKER, V(0, 0, 90), 3 + i * 0.3f, 0, false);
        Nip(vadd(pads_at[i], V(0, 0, 80)));
    }
    CYL(V(7750, -1200, -400), 520, 400, 12, T_GRASS);
    Cyl(V(7850, -1250, 0), 90, 140, 8, T_PLANKS, rgb(0.55f, 0.35f, 0.25f), true, -1);   // stump
    spawn_pickup(PK_STYRO, V(7850, -1250, 220), true);
    spawn_checkpoint(V(7550, -1000, 0), 180, T_WHITE);
    Foe(EN_BOGBLOB, V(7700, -1400, 0), 0, 500);
    Foe(EN_BOGBLOB, V(8000, -1000, 0), 0, 500);
    Plant(V(8050, -1500, 0), 260, rgb(1, 0.8f, 0.3f));

    // ---- styrofoam #4: up the floating rocks, on plasma platforms
    SLAB(6050, 1300, 180, 180, 0, 150, T_ROCK);
    spawn_mover(V(6450, 1350, 250), V(120, 120, 15), T_PLASMA, W, MV_LINEAR, V(0, 0, 250), 4, 0, true);
    SLAB(6850, 1550, 170, 170, 400, 520, T_ROCK);
    spawn_mover(V(6900, 1150, 600), V(110, 110, 15), T_PLASMA, W, MV_LINEAR, V(450, 0, 0), 5, 0, true);
    SLAB(7550, 1150, 200, 200, 640, 760, T_ROCK);
    spawn_mover(V(7550, 1600, 850), V(110, 110, 15), T_PLASMA, W, MV_BOB, V(0, 0, 120), 3, 0, true);
    SLAB(7550, 2050, 260, 220, 900, 1020, T_ROCK);
    spawn_pickup(PK_STYRO, V(7550, 2050, 1100), true);
    Nip(V(6050, 1300, 200));
    Nip(V(6850, 1550, 570));
    Nip(V(7550, 1150, 810));
    NipRing(V(7550, 2050, 1060), 150, 4, 0);
    vec3 tails[3] = { V(6850, 1550, 400), V(7550, 1150, 640), V(7550, 2050, 900) };
    for (int i = 0; i < 3; i++) Cyl(vsub(tails[i], V(0, 0, 300)), 60, 300, 6, T_ROCK, W, false, 150);   // rock tails underneath
    // ---- ... and on up, over the village, for another (#6)
    spawn_checkpoint(V(7400, 1950, 1020), 180, T_WHITE);
    static const plat_t climb[] = {
        { 'c', 6850, 2200, 1130, 110 }, { 's', 6230, 1980, 1250, 90 }, { 'b', 5610, 2200, 1370, 120, .period = 4.4f },
        { 'B', 4990, 2000, 1480, 120, .period = 4.4f }, { 'm', 4400, 2150, 1580, 120, -550, 0, 0, 4.5f }, { 's', 3180, 2250, 1690, 230 },
    };
    COURSE(climb, T_ROCK, T_PLASMA, T_WHITE);
    spawn_pickup(PK_STYRO, V(3180, 2250, 1770), true);

    // ---- #7: round and round the great hat hall
    {
        static const char kinds[7] = { 's', 'c', 's', 'c', 's', 'b', 's' };
        plat_t hat[7];
        for (int i = 0; i < 7; i++) {
            float A = DEG2RAD(-100 + 47.f * i);
            hat[i] = (plat_t){ kinds[i], 5450 + cosf(A) * 690, sinf(A) * 690, 180 + 165.f * i, i == 6 ? 150 : 105, .period = 4 };
            Nip(V(hat[i].x, hat[i].y, hat[i].z + 60));
        }
        COURSE(hat, T_STYRO, T_AWNING, T_WHITE);
        spawn_pickup(PK_STYRO, V(hat[6].x, hat[6].y, hat[6].z + 90), true);
    }

    // ---- #8: out west, past the sinking pads, where the blobs live
    static const float west[4][2] = { { -1650, 0 }, { -2270, 160 }, { -2890, -80 }, { -3490, 80 } };
    for (int i = 0; i < 4; i++) {
        spawn_mover(V(west[i][0], west[i][1], -25), V(100, 100, 15), T_LILY, W, MV_SINKER, V(0, 0, 90), 3 + i * 0.3f, 0, false);
        Nip(V(west[i][0], west[i][1], 60));
    }
    CYL(V(-4500, 0, -400), 700, 400, 14, T_GRASS);
    Plant(V(-4900, 420, 0), 300, rgb(1, 0.4f, 0.8f));
    Plant(V(-4850, -450, 0), 260, rgb(1, 0.8f, 0.3f));
    spawn_checkpoint(V(-3950, 0, 0), 180, T_WHITE);
    ambush_add("Blobs", V(-4500, 0, 0), 620, "bbb|bsbs|Bss", true);
    // and when he's got his hat, and the food's out: who can smell it?
    ambush_add("Feast", V(4000, 0, 8), 850, "bbbs|sbsbs|Bbbb", false);
    return (level_setup_t){ V(450, -550, 60), 0, MUS_CRANBERRY };
}

// ================================================================ chapter 2: Chinatown, years ago

static void Building(float x0, float x1, float y, float depth, float h, col3 tint, int seed)
{
    float cx = (x0 + x1) * 0.5f, hx = (x1 - x0) * 0.5f;
    Slab(cx, y, hx, depth, 0, h, T_BRICK, tint, 256);
    // lit windows on the alley side
    rstream R = rs_make(seed);
    float face = y > 0 ? y - depth - 2 : y + depth + 2;
    for (float Z = 300; Z < h - 100; Z += 260)
        for (float X = x0 + 120; X < x1 - 80; X += 220) {
            if (rs_frand(&R) < 0.55f) GBox(V(X, face, Z), V(45, 2, 55), rs_frand(&R) < 0.7f ? rgb(0.9f, 0.7f, 0.35f) : rgb(0.5f, 0.8f, 0.9f));
            else Deco(V(X, face, Z), V(45, 2, 55), T_WHITE, rgb(0.08f, 0.08f, 0.12f), 256, 0);
        }
    // a neon sign
    col3 neon = rs_frand(&R) < 0.5f ? rgb(1, 0.25f, 0.4f) : rgb(0.3f, 1, 0.6f);
    GBox(V(cx, face + (y > 0 ? -30 : 30), 420), V(14, 6, 120), neon);
    Lamp(V(cx, face + (y > 0 ? -80 : 80), 420), cmul(neon, 0.8f), 450, 0);
}

static level_setup_t Chapter2(void)
{
    theme.ambient = rgb(0.36f, 0.33f, 0.44f);
    theme.sun = rgb(0.15f, 0.15f, 0.25f);
    theme.sun_dir = vnorm(V(-0.3f, 0.4f, 0.85f));
    theme.fog = rgb(0.07f, 0.04f, 0.1f);
    theme.fog_start = 2500;
    theme.fog_end = 12000;
    theme.sky_top = rgb(0.02f, 0.02f, 0.06f);
    theme.sky_horizon = rgb(0.2f, 0.1f, 0.2f);
    theme.sky_bottom = rgb(0.05f, 0.02f, 0.05f);
    theme.stars = 60;
    theme.kill_z = -2000;
    theme.gravity = 2.4f;

    // ---- the alley
    SLAB(-3200, 0, 2000, 350, -100, 0, T_ASPHALT);
    Building(-5200, -4000, 650, 300, 1400, rgb(0.9f, 0.6f, 0.55f), 1);
    Building(-4000, -2600, 700, 350, 1100, rgb(0.7f, 0.7f, 0.75f), 2);
    Building(-2600, -1300, 650, 300, 1600, rgb(1, 0.75f, 0.6f), 3);
    Building(-5200, -3600, -650, 300, 1200, rgb(0.8f, 0.8f, 0.7f), 4);
    Building(-3600, -2200, -700, 350, 1500, rgb(0.95f, 0.6f, 0.5f), 5);
    Building(-2200, -1300, -650, 300, 1000, rgb(0.75f, 0.65f, 0.8f), 6);
    Slab(-5300, 0, 100, 400, 0, 1500, T_BRICK, rgb(0.6f, 0.55f, 0.6f), 256);   // dead end behind the start
    // lanterns strung across
    for (float X = -4800; X < -1400; X += 500) {
        Deco(V(X, 0, 560), V(2, 350, 2), T_WHITE, rgb(0.2f, 0.15f, 0.1f), 256, 0);
        for (int k = -1; k <= 1; k++) {
            float Y = 200.f * k;
            GSphere(V(X, Y, 520), V(26, 26, 32), 4, 6, rgb(1, 0.25f, 0.12f));
            GBox(V(X, Y, 485), V(4, 4, 8), rgb(0.9f, 0.7f, 0.2f));
        }
        Lamp(V(X, 0, 480), rgb(1, 0.35f, 0.15f), 650, 0);
    }
    // crates, dumpsters and fire escapes to clamber on
    SLAB(-4300, 230, 110, 80, 0, 160, T_CRATE);
    SLAB(-4300, 230, 70, 60, 160, 290, T_CRATE);
    SLAB(-3600, -240, 160, 90, 0, 180, T_DUMPSTER);
    SLAB(-2900, 250, 120, 80, 0, 140, T_CRATE);
    SLAB(-2000, -250, 90, 80, 0, 170, T_CRATE);
    SLAB(-3900, 300, 400, 50, 420, 440, T_GRATE);   // fire escape
    SLAB(-2900, -300, 500, 50, 380, 400, T_GRATE);
    SLAB(-2900, -300, 300, 50, 700, 720, T_GRATE);
    Nip(V(-4300, 230, 340));
    NipLine(V(-4200, 300, 490), V(-3600, 300, 490), 4);
    NipLine(V(-3300, -300, 450), V(-2500, -300, 450), 4);
    NipLine(V(-3100, -300, 770), V(-2700, -300, 770), 3);
    NipLine(V(-4600, 0, 40), V(-1500, 0, 40), 6);
    spawn_npc(CR_ALLEYCAT, 3, V(-4500, -200, 0), 30, "Bookie", true, false);
    Foe(EN_ALLEYCAT, V(-3000, 0, 0), 1, 1200);
    Foe(EN_ALLEYCAT, V(-2200, 100, 0), 2, 1200);
    spawn_checkpoint(V(-2400, 100, 0), 0, T_WHITE);

    // ---- the courtyard and the cage
    SLAB(0, 0, 1700, 1700, -100, 0, T_ASPHALT);
    Building(-1300, 1300, 1950, 250, 1300, rgb(0.85f, 0.6f, 0.55f), 7);
    Building(-1300, 1300, -1950, 250, 1300, rgb(0.7f, 0.7f, 0.8f), 8);
    Slab(1950, 0, 250, 1700, 0, 1400, T_BRICK, rgb(0.8f, 0.65f, 0.6f), 256);
    Slab(-1450, 1050, 150, 650, 0, 1300, T_BRICK, rgb(0.9f, 0.6f, 0.55f), 256);
    Slab(-1450, -1050, 150, 650, 0, 1300, T_BRICK, rgb(0.7f, 0.7f, 0.8f), 256);
    float cage_r = 1028;   // octagon: flat sides 950 from the middle
    CYL(V(0, 0, 0), 960, 30, 16, T_MAT);
    for (int s = 0; s < 8; s++) {
        // side s faces s x 45 degrees; side 4 faces the alley (-X) and has the gate
        float A0 = 2 * PI * (s - 0.5f) / 8, A1 = 2 * PI * (s + 0.5f) / 8;
        vec3 P0 = V(cosf(A0) * cage_r, sinf(A0) * cage_r, 0), P1 = V(cosf(A1) * cage_r, sinf(A1) * cage_r, 0);
        vec3 mid = vmul(vadd(P0, P1), 0.5f);
        float yaw = RAD2DEG((A0 + A1) * 0.5f);
        bool gate = s == 4;
        // bars every 60 cm and a top rail; the gate gap is the middle of the -X side
        for (int b = 0; b <= 12; b++) {
            vec3 P = vlerp(P0, P1, b / 12.f);
            if (gate && fabsf(P.y) < 180) continue;
            Cyl(vadd(P, V(0, 0, 30)), 4, 420, 4, T_WHITE, rgb(0.6f, 0.62f, 0.66f), false, -1);
        }
        Deco(vadd(mid, V(0, 0, 450)), V(10, vdist(P0, P1) * 0.5f, 6), T_WHITE, rgb(0.5f, 0.52f, 0.55f), 256, yaw);
        Cyl(vadd(P0, V(0, 0, 30)), 12, 440, 6, T_WHITE, rgb(0.4f, 0.42f, 0.45f), true, -1);
    }
    // the cage's invisible walls (the -X side has its gate gap)
    float side = 2 * cage_r * sinf(PI / 8);
    for (int s = 0; s < 8; s++) {
        float A = 2 * PI * s / 8;
        vec3 N = V(cosf(A), sinf(A), 0);
        if (s == 4) {
            float half = (side * 0.5f - 180) * 0.5f;
            for (int k = -1; k <= 1; k += 2) Wall(V(-975, k * (180 + half), 400), V(25, half, 400), 0);
            continue;
        }
        Wall(vadd(vmul(N, 975), V(0, 0, 400)), V(25, side * 0.5f, 400), RAD2DEG(A));
    }
    spawn_goal("Cage", V(-700, 0, 30), 160, true);
    for (int i = 0; i < 4; i++) {
        float A = 2 * PI * i / 4 + PI / 4;
        Lamp(V(cosf(A) * 600, sinf(A) * 600, 900), rgb(1, 0.95f, 0.85f), 1400, 30);
    }
    // the crowd: alley cats round the cage, cheering
    for (int i = 0; i < 12; i++) {
        float A = 2 * PI * (i + 0.5f) / 12;
        if (fabsf(cosf(A)) > 0.9f && cosf(A) < 0) continue;
        spawn_npc(CR_ALLEYCAT, i, V(cosf(A) * 1250, sinf(A) * 1250, 0), RAD2DEG(A) + 180, "", false, true);
    }
    // ---- the rooftops: three fight tickets, and the gangs who've got them. The courtyard's gate stays
    // down till Sparky has all three
    {
        mover_t *gate = spawn_mover(V(-1290, 0, 450), V(20, 420, 450), T_CAGE, C3(0.7f, 0.7f, 0.75f), MV_BOB, V(0, 0, 0), 10, 0, false);
        if (gate) gate->gate = true;
    }
    static const plat_t roofs[] = {
        { 's', -2300, -290, 560, 60 },                                                       // up from the fire escape
        { 'c', -2900, 40, 860, 90 }, { 'c', -3200, 230, 990, 85 },                            // ... over the alley to the north roofs
        { 's', -3880, 620, 1250, 80 },                                                       // up to the next
        { 'b', -4450, 60, 1400, 100, .period = 4 }, { 'B', -4550, -260, 1330, 80, .period = 4 },   // back across to the south ones
        { 's', -3700, -650, 1350, 80 },
        { 's', -1700, -130, 1120, 65 }, { 'm', -2150, 60, 1270, 90, 500, 0, 0, 4.5f }, { 'c', -1950, 240, 1430, 85 },   // and over again, up to the tallest
    };
    COURSE(roofs, T_PLANKS, T_PLANKS, T_PLANKS);
    ambush_add("Roof1", V(-3300, 700, 1100), 330, "cc|ccc", true);
    ambush_add("Roof2", V(-4250, -650, 1200), 285, "cc|Cc", true);
    spawn_pickup(PK_KEYCARD, V(-1800, 650, 1670), true);
    Foe(EN_ALLEYCAT, V(-1600, 600, 1600), 1, 500);
    Foe(EN_ALLEYCAT, V(-2100, 700, 1600), 2, 500);
    NipLine(V(-3700, 500, 1150), V(-2800, 900, 1150), 4);
    NipLine(V(-5000, 600, 1450), V(-4300, 600, 1450), 4);
    NipLine(V(-3400, -700, 1550), V(-2400, -700, 1550), 4);
    spawn_npc(CR_LEO, 0, V(-1250, 380, 0), 0, "YoungLeo", true, false);
    NipRing(V(0, 0, 80), 600, 8, 0.2f);
    return (level_setup_t){ V(-4800, 0, 60), 0, MUS_CHINATOWN };
}

// ================================================================ chapter 3: pirates on the hull

static level_setup_t Chapter3(void)
{
    theme.ambient = rgb(0.45f, 0.45f, 0.56f);
    theme.sun = rgb(0.65f, 0.62f, 0.7f);
    theme.sun_dir = vnorm(V(-0.4f, -0.6f, 0.7f));
    theme.fog = rgb(0.02f, 0.01f, 0.05f);
    theme.fog_start = 9000;
    theme.fog_end = 70000;
    theme.sky_top = rgb(0.01f, 0.01f, 0.03f);
    theme.sky_horizon = rgb(0.08f, 0.03f, 0.14f);
    theme.sky_bottom = rgb(0.03f, 0, 0.06f);
    theme.stars = 800;
    theme.kill_z = -1800;
    theme.gravity = 1.15f;
    // a ringed planet and a nebula, far off
    w_sky_body(V(20000, -70000, -20000), V(16000, 16000, 16000), rgb(0.22f, 0.16f, 0.32f));
    w_sky_body(V(-60000, 40000, 30000), V(25000, 25000, 9000), rgb(0.15f, 0.04f, 0.18f));

    col3 hull = rgb(0.85f, 0.88f, 0.92f), trim = rgb(0.95f, 0.75f, 0.2f), dark = rgb(0.4f, 0.42f, 0.48f);
    // the spine
    Slab(0, 0, 2600, 450, -200, 0, T_HULL, hull, 384);
    Slab(0, 0, 2600, 460, -260, -200, T_HULL, trim, 256);
    for (float X = -2200; X <= 2200; X += 800) Slab(X, 0, 60, 300, 0, 40, T_HULL, dark, 256);   // raised ribs
    SLAB(-1200, 280, 300, 90, 0, 160, T_CRATE);   // cargo lashed to the hull: cover from the lasers
    SLAB(700, -280, 200, 90, 0, 200, T_CRATE);
    SLAB(1800, 250, 150, 120, 0, 140, T_CRATE);
    // the cockpit at the nose
    Slab(2900, 0, 320, 380, -200, 20, T_HULL, hull, 256);
    Cyl(V(2950, 0, 20), 300, 200, 12, T_GLASS, W, true, 120);
    SLAB(2500, 0, 90, 130, 0, 12, T_HAZARD);
    spawn_goal("Cockpit", V(2500, 0, 12), 140, false);
    // Leo's gun turret
    vec3 turret = V(300, 0, 0);
    Cyl(turret, 230, 110, 12, T_HULL, dark, true, -1);
    Cyl(vadd(turret, V(0, 0, 110)), 200, 40, 12, T_HULL, trim, true, -1);
    for (int k = -1; k <= 1; k += 2) Block(vadd(turret, V(k * 40.f, 300, 230)), V(14, 140, 14), T_HULL, dark, 256, 0);
    spawn_npc(CR_LEO, 0, vadd(turret, V(0, 0, 150)), 90, "", false, false);
    turret_pos = vadd(turret, V(0, 400, 170));
    // sensor mast
    Cyl(V(1400, -200, 0), 30, 500, 6, T_HULL, dark, true, -1);
    Cyl(V(1400, -200, 500), 140, 40, 10, T_HULL, trim, true, 60);
    // the wings, a level below
    for (int k = -1; k <= 1; k += 2) {
        float S = (float)k;
        Slab(-700, S * 1150, 1000, 520, -320, -250, T_HULL, hull, 384);
        Slab(-700, S * 1670, 1000, 20, -330, -180, T_HULL, trim, 256);
        Slab(-300, S * 600, 160, 160, -250, -120, T_HULL, dark, 256);   // step back up
        SLAB(-1500, S * 1350, 120, 120, -250, -100, T_CRATE);
        GBox(V(-700, S * 1700, -250), V(900, 4, 6), cadd(cmul(rgb(1, 0.3f, 0.3f), S > 0 ? 0.3f : 1), cmul(rgb(0, 1, 0.3f), S > 0 ? 1 : 0)));
    }
    // engines at the tail
    for (int k = -1; k <= 1; k += 2) {
        float S = (float)k;
        Slab(-2850, S * 430, 380, 230, -260, 100, T_HULL, dark, 256);
        GBox(V(-3240, S * 430, -80), V(10, 180, 150), rgb(0.4f, 0.75f, 1));
        GBox(V(-3300, S * 430, -80), V(40, 130, 100), rgb(0.15f, 0.3f, 0.6f));
    }
    // boarding pods, with pirate dogs
    struct { vec3 p, out; } pd[3] = {
        { V(-800, -1250, -250), V(0, -1, 0.3f) },
        { V(-200, 1250, -250), V(0, 1, 0.3f) },
        { V(-2200, 0, 0), V(-1, 0, 0.5f) },
    };
    for (int i = 0; i < 3; i++) {
        spawn_pod(pd[i].p, pd[i].out);
        for (int k = 0; k < 2; k++) {
            float A = PI * k + 0.6f;
            Foe(EN_PIRATEDOG, vadd(pd[i].p, V(cosf(A) * 300, sinf(A) * 300, 0)), k, 1100);
        }
        NipRing(vadd(pd[i].p, V(0, 0, 290)), 90, 3, 0);
    }
    ambush_add("Mate", V(1850, -60, 0), 400, "dd|D", false);
    spawn_checkpoint(V(1000, -100, 0), 0, T_HULL);
    spawn_checkpoint(V(-1700, -150, 0), 0, T_HULL);
    NipLine(V(2000, 0, 60), V(800, 0, 60), 5);
    NipLine(V(-400, -800, -190), V(-1400, -1000, -190), 4);
    NipLine(V(-400, 800, -190), V(-1400, 1000, -190), 4);
    NipLine(V(-1200, 280, 220), V(-1200, 280, 360), 2);
    // the pirate ship cruising alongside
    spawn_ship(V(0, 6000, 400));
    return (level_setup_t){ V(1700, 0, 60), 180, MUS_PIRATES };
}

// ================================================================ chapter 4: the freezing ship

// A box-shaped room: floor, ceiling, and walls with door gaps (a door's half width, centred at
// door_cx_y on the X walls and door_cy_x on the Y walls)
static void Room(float x0, float x1, float y0, float y1, float h, tex_id floor, tex_id walltex,
                 float dxn, float dxp, float dyn, float dyp, float door_cx_y, float door_cy_x)
{
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, hx = (x1 - x0) * 0.5f, hy = (y1 - y0) * 0.5f;
    const float T = 30;
    SLAB(cx, cy, hx, hy, -60, 0, floor);
    Slab(cx, cy, hx + T, hy + T, h, h + 40, walltex, rgb(0.7f, 0.72f, 0.78f), 256);
    for (int side = 0; side < 4; side++) {
        bool xwall = side < 2;
        float pos = side == 0 ? x0 - T : side == 1 ? x1 + T : side == 2 ? y0 - T : y1 + T;
        float dw = side == 0 ? dxn : side == 1 ? dxp : side == 2 ? dyn : dyp;
        if (xwall) {
            if (dw <= 0) { SLAB(pos, cy, T, hy + T, 0, h, walltex); continue; }
            float d0 = door_cx_y - dw, d1 = door_cx_y + dw;
            SLAB(pos, (y0 - T + d0) * 0.5f, T, (d0 - (y0 - T)) * 0.5f, 0, h, walltex);
            SLAB(pos, (d1 + y1 + T) * 0.5f, T, ((y1 + T) - d1) * 0.5f, 0, h, walltex);
            SLAB(pos, door_cx_y, T, dw, 380, h, walltex);
        } else {
            if (dw <= 0) { SLAB(cx, pos, hx + T, T, 0, h, walltex); continue; }
            float d0 = door_cy_x - dw, d1 = door_cy_x + dw;
            SLAB((x0 - T + d0) * 0.5f, pos, (d0 - (x0 - T)) * 0.5f, T, 0, h, walltex);
            SLAB((d1 + x1 + T) * 0.5f, pos, ((x1 + T) - d1) * 0.5f, T, 0, h, walltex);
            SLAB(door_cy_x, pos, dw, T, 380, h, walltex);
        }
    }
}

static level_setup_t Chapter4(void)
{
    theme.ambient = rgb(0.52f, 0.5f, 0.56f);
    theme.sun = rgb(0.2f, 0.2f, 0.22f);
    theme.sun_dir = V(0, 0, 1);
    theme.fog = rgb(0.05f, 0.05f, 0.08f);
    theme.fog_start = 2500;
    theme.fog_end = 9000;
    theme.sky_top = theme.sky_horizon = theme.sky_bottom = rgb(0.01f, 0.01f, 0.02f);
    theme.stars = 0;
    theme.kill_z = -1000;
    theme.gravity = 2.4f;
    col3 alarm = rgb(1, 0.15f, 0.1f);

    // ---- Sparky's quarters
    Room(-600, 600, -500, 500, 520, T_CARPET, T_PANEL, 0, 160, 0, 0, 0, 0);
    SLAB(-350, 330, 220, 140, 0, 80, T_BLANKET);   // bed
    Slab(-560, 330, 30, 150, 0, 160, T_PLANKS, rgb(0.6f, 0.4f, 0.3f), 256);
    Slab(-350, 470, 200, 30, 330, 350, T_PLANKS, rgb(0.6f, 0.4f, 0.3f), 256);   // the shelf
    spawn_pickup(PK_WELDER, V(-350, 460, 400), true);
    SLAB(300, 400, 200, 80, 0, 90, T_COMPUTER);   // desk
    SLAB(300, 470, 150, 10, 120, 260, T_COMPUTER);
    SLAB(-100, -350, 60, 60, 0, 60, T_CRATE);
    Cyl(V(450, -380, 0), 50, 60, 8, T_WHITE, rgb(0.7f, 0.4f, 0.25f), true, -1);   // catnip plant
    Nip(V(450, -380, 120));
    Nip(V(-350, 330, 140));
    Lamp(V(0, 0, 480), rgb(0.5f, 0.45f, 0.4f), 900, 0);
    Lamp(V(500, 0, 450), alarm, 600, 14);

    // ---- corridor
    Room(630, 3000, -200, 200, 400, T_GRATE, T_PANEL, 160, 160, 0, 260, 0, 1900);
    spawn_hazard(HZ_SPARKS, V(1250, -190, 50), V(0, 380, 0), 3, 0);
    spawn_hazard(HZ_SPARKS, V(2500, -190, 50), V(0, 380, 0), 2.6f, 0.5f);
    spawn_repair("C1", V(1500, -150, 0), 0, false);
    NipLine(V(800, 0, 40), V(2900, 0, 40), 6);
    for (float X = 900; X < 3000; X += 500) Lamp(V(X, 0, 370), fabsf(fmodf(X - 900, 1000)) < 1 ? alarm : rgb(0.4f, 0.45f, 0.5f), 450, 10);
    spawn_checkpoint(V(1000, 100, 0), 0, T_PANEL);

    // ---- cockpit (off the corridor), with Leo at the controls
    Room(1500, 2300, 260, 900, 450, T_GRATE, T_PANEL, 0, 0, 260, 0, 0, 1900);
    SLAB(1900, 820, 350, 60, 0, 110, T_COMPUTER);
    GBox(V(1900, 925, 280), V(330, 4, 120), rgb(0.08f, 0.1f, 0.25f));   // the big window
    for (int i = 0; i < 30; i++) GDiamond(V(1600 + (i * 37) % 600, 921, 180 + (i * 53) % 200), 3, W, 1);
    spawn_npc(CR_LEO, 0, V(1900, 700, 0), 90, "Leo", true, false);
    Lamp(V(1900, 600, 400), alarm, 700, 14);

    // ---- cargo bay: crates, a catwalk, steam vents, crates that float as gravity fails
    Room(3060, 5200, -900, 900, 1300, T_GRATE, T_PANEL, 160, 220, 0, 200, 0, 4130);
    for (int k = -1; k <= 1; k += 2) SLAB(4130, k * 780.f, 1070, 120, 680, 720, T_GRATE);   // catwalks along both long walls
    SLAB(5080, 0, 120, 660, 680, 720, T_GRATE);
    SLAB(3400, -600, 140, 140, 0, 220, T_CRATE);
    SLAB(3700, -650, 120, 120, 0, 420, T_CRATE);
    SLAB(3400, 400, 160, 160, 0, 180, T_CRATE);
    SLAB(4400, -200, 200, 120, 0, 160, T_CRATE);
    SLAB(4400, -200, 120, 100, 160, 300, T_CRATE);
    spawn_hazard(HZ_STEAM, V(3950, 450, 0), V(0, 0, 900), 4, 0);
    spawn_hazard(HZ_STEAM, V(4800, -450, 0), V(0, 0, 900), 4, 0.5f);
    spawn_mover(V(4000, -350, 80), V(90, 90, 80), T_CRATE, W, MV_FLOAT, V(0, 0, 420), 5, 0, false);
    spawn_mover(V(4600, 300, 80), V(90, 90, 80), T_CRATE, W, MV_FLOAT, V(0, 0, 560), 6, 0.3f, false);
    spawn_mover(V(3600, 100, 80), V(80, 80, 80), T_CRATE, W, MV_FLOAT, V(0, 0, 300), 4.5f, 0.6f, false);
    spawn_repair("C2", V(3500, 760, 0), 0, false);
    spawn_repair("C3", V(4700, -790, 720), 0, false);
    spawn_hazard(HZ_SPARKS, V(4200, -880, 760), V(0, 200, 0), 3.2f, 0.2f);
    NipLine(V(3500, -780, 780), V(4900, -780, 780), 5);
    NipLine(V(3500, 780, 780), V(4900, 780, 780), 5);
    Nip(V(3700, -650, 480));
    Lamp(V(4130, 0, 1250), rgb(0.5f, 0.5f, 0.55f), 1500, 0);
    Lamp(V(3300, 0, 1000), alarm, 900, 18);
    Lamp(V(5000, 0, 1000), alarm, 900, 18);
    spawn_checkpoint(V(3300, 0, 0), 0, T_PANEL);

    // ---- engine room: the climate control module
    Room(5260, 7000, -700, 700, 1000, T_GRATE, T_PANEL, 220, 0, 0, 0, 0, 0);
    spawn_repair("Module", V(6650, 0, 0), 180, true);
    SLAB(5900, 520, 300, 150, 380, 420, T_GRATE);
    SLAB(5450, 300, 120, 120, 0, 200, T_CRATE);
    spawn_repair("C4", V(5950, 600, 420), 0, false);
    spawn_hazard(HZ_STEAM, V(6000, -300, 0), V(0, 0, 700), 3.5f, 0.2f);
    spawn_hazard(HZ_SPARKS, V(5700, -680, 60), V(0, 0, 300), 2, 0);
    for (int k = -1; k <= 1; k += 2) {
        Cyl(V(6200, k * 520.f, 0), 110, 1000, 10, T_HULL, rgb(0.5f, 0.5f, 0.55f), true, -1);
        GBox(V(6200, k * 520.f, 500), V(112, 112, 30), rgb(0.3f, 0.7f, 1));
    }
    NipRing(V(6100, 0, 60), 250, 6, 0);
    Lamp(V(6100, 0, 900), rgb(0.55f, 0.55f, 0.6f), 1300, 0);
    Lamp(V(6600, 0, 700), alarm, 900, 16);
    // ---- the coolant shaft, north of the cargo bay: a long drop, and two more conduits
    theme.kill_z = -700;
    SLAB(4130, 1110, 1070, 150, -60, 0, T_GRATE);
    SLAB(4130, 2850, 1070, 150, -60, 0, T_GRATE);
    for (int k = -1; k <= 1; k += 2) SLAB(4130 + k * 1100.f, 1980, 30, 1050, -690, 1300, T_PANEL);
    SLAB(4130, 3030, 1130, 30, -690, 1300, T_PANEL);
    Slab(4130, 1980, 1130, 1050, 1300, 1340, T_PANEL, rgb(0.6f, 0.62f, 0.7f), 256);
    w_block(V(4130, 1980, -680), V(1080, 1020, 10), T_ENERGY, W, 512, 0, false, 63 & ~16);
    SLAB(5050, 1980, 150, 280, 640, 700, T_GRATE);
    static const plat_t shaft[] = {
        { 's', 3500, 1600, 0, 65 }, { 'm', 3450, 2080, 20, 95, 800, 0, 0, 4.5f }, { 'c', 4650, 2420, 30, 90 },
        { 'b', 4950, 2540, 170, 90, .period = 3.8f }, { 'B', 4620, 2400, 340, 90, .period = 3.8f }, { 'c', 4600, 2060, 520, 90 },
    };
    COURSE(shaft, T_GRATE, T_GRATE, T_PANEL);
    spawn_repair("C5", V(3400, 2880, 0), 0, false);
    spawn_repair("C6", V(5080, 2100, 700), 0, false);
    spawn_checkpoint(V(4130, 1080, 0), 90, T_PANEL);
    spawn_checkpoint(V(4200, 2900, 0), -90, T_PANEL);
    Lamp(V(4130, 1980, 1200), rgb(0.35f, 0.5f, 0.7f), 1700, 0);
    // ---- and one up in the engine room (the steam'll carry him), where somebody's been hiding
    SLAB(6520, -420, 160, 160, 560, 600, T_GRATE);
    spawn_repair("C7", V(6560, -440, 600), 0, false);
    spawn_checkpoint(V(5400, -100, 0), 0, T_PANEL);
    ambush_add("Stow", V(6020, 60, 0), 560, "dd|dgg", true);
    ambush_add("Stow2", V(5980, 0, 0), 560, "ddg|Dd|ggd", false);
    spawn_hazard(HZ_SPARKS, V(2050, -190, 50), V(0, 380, 0), 2.2f, 0.3f);
    spawn_hazard(HZ_SPARKS, V(3900, -880, 760), V(0, 200, 0), 2.6f, 0.6f);
    spawn_pickup(PK_OXYGEN, V(2900, -120, 60), true);
    spawn_pickup(PK_OXYGEN, V(5000, -780, 780), true);
    spawn_pickup(PK_OXYGEN, V(5000, 2880, 60), true);
    spawn_pickup(PK_OXYGEN, V(5900, 520, 480), true);
    // the module can't be fixed until the conduits are
    for (int i = 0; i < MAX_REPAIRS; i++)
        if (repairs[i].alive) repairs[i].enabled = strcmp(repairs[i].id, "Module") != 0;
    return (level_setup_t){ V(-150, 120, 60), 0, MUS_CRISIS };
}

// ================================================================ chapter 5: Fluffer-Nutter

const vec3 spot_ch5_forest = { 3000, 1100, 0 };
const vec3 spot_ch5_fluff[3] = { { 1450, -1350, 0 }, { 2300, -1500, 0 }, { 2150, -500, 0 } };
const vec3 spot_ch6_wave1[4] = { { 1700, 500, 0 }, { 1700, -500, 0 }, { 2000, 0, 0 }, { 1200, -700, 0 } };
const vec3 spot_ch6_wave2[4] = { { 3000, 0, 0 }, { 4300, 450, 0 }, { 4300, -450, 0 }, { 4800, 0, 0 } };
const vec3 spot_ch6_captain = { 4500, 0, 0 };
const vec3 spot_ch8_hub = { 0, 0, 0 };
const vec3 spot_ch8_lab = { 0, -6000, 0 };
const vec3 spot_ch8_arena = { 6000, 0, 0 };
const vec3 spot_ch8_riddles = { -6000, 0, 0 };
const vec3 spot_ch9_sprite_mote = { 3500, 0, 100 };

// A jungle tree; with climb, shelf fungi spiral up the trunk to the canopy
static void JungleTree(vec3 base, float r, float h, float canopy, bool climb)
{
    Cyl(base, r, h, 9, T_BARK, W, true, r * 0.8f);
    CYL(vadd(base, V(0, 0, h)), canopy, 40, 12, T_LEAVES);
    rmesh *L = w_deco(T_LEAVES, vadd(base, V(0, 0, h)));
    if (climb) {
        // (somebody's going to stand on top: leaves round the rim, hanging below it, so that he's seen)
        for (int i = 0; i < 6; i++) {
            float A = i * PI / 3 + 0.4f;
            rm_sphere(L, vadd(base, V(cosf(A) * canopy * 0.8f, sinf(A) * canopy * 0.8f, h - 60)), V(canopy * 0.45f, canopy * 0.45f, 90), 3, 6, i % 2 ? W : rgb(0.85f, 1, 0.85f), false);
        }
    } else {
        rm_sphere(L, vadd(base, V(0, 0, h + 160)), V(canopy * 1.1f, canopy * 1.1f, 220), 4, 8, rgb(0.85f, 1, 0.85f), false);
        for (int i = 0; i < 4; i++) {
            float A = i * PI / 2 + 0.4f;
            rm_sphere(L, vadd(base, V(cosf(A) * canopy * 0.7f, sinf(A) * canopy * 0.7f, h + 60)), V(canopy * 0.5f, canopy * 0.5f, 140), 3, 6, W, false);
        }
    }
    if (climb)
        for (int i = 0; i < 7; i++) {
            // (the last one's out past the canopy's edge: there's no getting up through it)
            float A = (i == 6 ? 5.5f : i) * PI / 3.f, d = i == 6 ? canopy + 130 : r + 110;
            vec3 P = vadd(base, V(cosf(A) * d, sinf(A) * d, i == 6 ? h - 150 : 150.f * (i + 1) - 30));
            CYL(P, 120, 30, 8, T_FUNGUS);
            Nip(vadd(P, V(0, 0, 90)));
        }
}

static void ThatchHut(vec3 base, float r)
{
    Cyl(base, r, 260, 10, T_BARK, rgb(0.9f, 0.8f, 0.7f), true, -1);
    Cyl(vadd(base, V(0, 0, 260)), r + 80, r * 1.1f, 10, T_THATCH, W, true, 0);
    Deco(vadd(base, V(r - 4, 0, 85)), V(8, 50, 85), T_WHITE, rgb(0.15f, 0.1f, 0.06f), 256, 0);
}

static level_setup_t Chapter5(void)
{
    theme.ambient = rgb(0.62f, 0.66f, 0.6f);
    theme.sun = rgb(0.55f, 0.5f, 0.4f);
    theme.sun_dir = vnorm(V(0.4f, 0.3f, 0.85f));
    theme.fog = rgb(0.6f, 0.8f, 0.8f);
    theme.fog_start = 6000;
    theme.fog_end = 32000;
    theme.sky_top = rgb(0.25f, 0.5f, 0.95f);
    theme.sky_horizon = rgb(0.8f, 0.92f, 1);
    theme.sky_bottom = rgb(0.3f, 0.5f, 0.6f);
    theme.stars = 0;
    theme.kill_z = -40;
    theme.gravity = 2.4f;

    w_block(V(0, 0, -60), V(40000, 40000, 2), T_WATER, W, 512, 0, false, 63 & ~16);
    rstream R = rs_make(55);
    for (int i = 0; i < 12; i++) {
        float A = 2 * PI * i / 12;
        vec3 P = vadd(V(2500, 0, -400), vmul(V(cosf(A), sinf(A), 0), rs_range(&R, 12000, 18000)));
        float r = rs_range(&R, 1500, 3000), h = rs_range(&R, 2500, 5000), tr = rs_range(&R, 300, 800);
        Cyl(P, r, h, 7, T_JUNGLEGRASS, rgb(0.6f, 0.75f, 0.65f), false, tr);
    }

    // ---- the island, the ship's landing spot
    Slab(2000, 0, 2600, 2200, -400, 0, T_JUNGLEGRASS, W, 384);
    SparkyShip(V(-100, 0, 0));
    spawn_goal("Ship", V(-100, -470, 0), 170, false);
    spawn_buddy(CR_LEO, V(300, -750, 120), -160);
    spawn_checkpoint(V(500, 300, 0), 0, T_WHITE);
    for (int i = 0; i < 40; i++) {
        // bushes and flowers
        vec3 P = V(rs_range(&R, -500, 4500), rs_range(&R, -2100, 2100), 0);
        float sx = rs_range(&R, 60, 140), sy = rs_range(&R, 60, 140), sz = rs_range(&R, 40, 90);
        bool pink = rs_frand(&R) < 0.5f;
        if (vdist2d(P, V(-100, 0, 0)) < 700 || vdist2d(P, V(1800, -1100, 0)) < 900 || vdist2d(P, spot_ch5_forest) < 450) continue;
        DSphere(T_LEAVES, P, V(sx, sy, sz), 3, 6, W);
        if (i % 3 == 0) GDiamond(vadd(P, V(0, 0, 100)), 12, pink ? rgb(1, 0.5f, 0.7f) : rgb(1, 0.9f, 0.3f), 1);
    }

    // ---- the village
    vec3 village = V(1800, -1100, 0);
    ThatchHut(V(1200, -1750, 0), 220);
    ThatchHut(V(1850, -1850, 0), 240);
    ThatchHut(V(2650, -1250, 0), 220);
    ThatchHut(V(1250, -600, 0), 200);
    ThatchHut(V(2700, -500, 0), 210);
    for (int i = 0; i < 8; i++) {
        float A = 2 * PI * i / 8;
        Block(vadd(village, V(cosf(A) * 90, sinf(A) * 90, 15)), V(22, 22, 15), T_ROCK, W, 256, 0);
    }
    GDiamond(vadd(village, V(0, 0, 60)), 40, rgb(1, 0.55f, 0.15f), 1.5f);
    Lamp(vadd(village, V(0, 0, 120)), rgb(1, 0.55f, 0.2f), 900, 0);
    for (int r = 0; r < 4; r++) Deco(V(2250, -1050 + r * 110.f, 15), V(220, 25, 15), T_LEAVES, rgb(0.8f, 1, 0.6f), 256, 0);   // the gardens
    spawn_npc(CR_VILLAGER, 0, vadd(village, V(0, 220, 0)), 180, "Chief", true, false);
    spawn_npc(CR_VILLAGER, 1, V(1500, -1000, 0), 30, "Villager0", true, false);
    spawn_npc(CR_VILLAGER, 2, V(2100, -1500, 0), 120, "Villager1", true, false);
    spawn_npc(CR_VILLAGER, 3, V(2400, -800, 0), -60, "Villager2", true, false);
    spawn_npc(CR_VILLAGER, 4, V(1100, -1250, 0), 0, "Villager3", true, false);
    spawn_checkpoint(V(1100, -900, 0), 0, T_WHITE);
    NipLine(V(700, -400, 40), V(1500, -900, 40), 5);
    NipRing(vadd(village, V(0, 0, 40)), 260, 6, 0);

    // ---- the forest
    JungleTree(V(2400, 600, 0), 110, 900, 380, false);
    JungleTree(V(2450, 1650, 0), 130, 1000, 420, false);
    JungleTree(V(2950, 1950, 0), 120, 950, 380, false);
    JungleTree(V(3500, 550, 0), 140, 1050, 420, false);
    JungleTree(V(4200, 1100, 0), 120, 900, 380, false);
    JungleTree(V(2150, 1150, 0), 100, 850, 340, false);
    JungleTree(V(4250, 1950, 0), 110, 900, 360, false);
    JungleTree(V(3600, 1500, 0), 150, 1100, 450, true);   // the great tree
    spawn_pickup(PK_BERRY, V(3600, 1500, 1200), true);
    spawn_goal("Forest", spot_ch5_forest, 260, true);
    spawn_npc(CR_FLUFF, 0, vadd(spot_ch5_forest, V(80, 60, 0)), 200, "Fluff", false, false);
    Foe(EN_BOGBLOB, V(3300, 1750, 0), 1, 600);
    Foe(EN_BOGBLOB, V(2650, 750, 0), 1, 600);
    spawn_checkpoint(V(2600, 1100, 0), 0, T_WHITE);
    NipLine(V(1800, 300, 40), V(2700, 1000, 40), 5);
    Lamp(vadd(spot_ch5_forest, V(0, 0, 400)), rgb(0.6f, 1, 0.6f), 900, 0);

    // ---- the cliff and the falls
    Slab(4200, -1300, 400, 600, 0, 700, T_ROCK, rgb(0.8f, 0.9f, 0.8f), 256);
    GBox(V(3796, -1300, 350), V(3, 180, 350), rgb(0.35f, 0.6f, 0.9f));
    GBox(V(3700, -1300, 5), V(100, 220, 3), rgb(0.4f, 0.6f, 0.8f));
    SLAB(3950, -600, 100, 100, 0, 180, T_ROCK);
    SLAB(4150, -600, 100, 100, 0, 360, T_ROCK);
    SLAB(4350, -600, 100, 100, 0, 540, T_ROCK);
    spawn_pickup(PK_BERRY, V(3880, -1500, 790), true);
    Foe(EN_BOGBLOB, V(4300, -1100, 700), 1, 400);
    Foe(EN_BOGBLOB, V(4100, -1700, 700), 1, 400);
    spawn_checkpoint(V(3700, -800, 0), 0, T_WHITE);
    Nip(V(3950, -600, 240));
    Nip(V(4150, -600, 420));
    Nip(V(4350, -600, 600));

    // ---- the rock in the lagoon, over floating logs
    for (int i = 0; i < 3; i++) {
        vec3 P = V(4850 + i * 300.f, i % 2 ? 700 : 500, -25);
        spawn_mover(P, V(110, 70, 15), T_BARK, W, MV_BOB, V(0, 0, 10), 2.5f + i * 0.4f, i * 0.3f, false);
        Nip(vadd(P, V(0, 0, 80)));
    }
    CYL(V(5650, 330, -400), 130, 620, 8, T_ROCK);
    CYL(V(5900, 620, -400), 260, 820, 9, T_ROCK);
    spawn_pickup(PK_BERRY, V(5900, 620, 520), true);

    // ---- from the top of the great tree, out over the lagoon
    spawn_checkpoint(V(3800, 1440, 1140), 0, T_LEAVES);
    static const plat_t leaves[] = {
        { 'c', 4330, 1520, 1220, 100 }, { 's', 4950, 1350, 1310, 75 }, { 'm', 5550, 1150, 1390, 110, 0, 550, 0, 4.5f },
        { 's', 6150, 1600, 1470, 70 }, { 'b', 6750, 1450, 1550, 110, .period = 4 },
    };
    COURSE(leaves, T_BARK, T_LEAVES, T_LEAVES);
    Cyl(V(7400, 1500, -400), 260, 2020, 9, T_ROCK, rgb(0.8f, 0.9f, 0.8f), true, 220);
    spawn_pickup(PK_BERRY, V(7400, 1500, 1700), true);
    for (int i = 0; i < 5; i++) Nip(V(leaves[i].x, leaves[i].y, leaves[i].z + 70));

    // ---- the spore-puffs' isle, north over the logs
    spawn_checkpoint(V(1200, 2000, 0), 90, T_WHITE);
    static const plat_t logs[] = {
        { 'm', 1100, 2650, 0, 100, 700, 0, 0, 4.5f }, { 's', 1500, 3230, 0, 65 }, { 'm', 1900, 3800, 0, 100, -700, 0, 0, 4 },
    };
    COURSE(logs, T_BARK, T_BARK, T_BARK);
    CYL(V(1500, 4800, -400), 720, 400, 14, T_JUNGLEGRASS);
    spawn_checkpoint(V(1500, 4230, 0), 90, T_WHITE);
    JungleTree(V(1000, 5200, 0), 90, 700, 300, false);
    JungleTree(V(2050, 5150, 0), 90, 760, 300, false);
    ambush_add("Isle", V(1500, 4850, 0), 560, "bbbs|bsbsb|Bss", true);
    // and on the way home: somebody else has found the green planet
    ambush_add("Scouts", V(800, -500, 0), 600, "ddd|dgdg|Dgd", false);
    return (level_setup_t){ V(650, -950, 60), 0, MUS_JUNGLE };
}

// ================================================================ chapter 6: Fluffernutter's revenge

static level_setup_t Chapter6(void)
{
    theme.ambient = rgb(0.5f, 0.46f, 0.5f);
    theme.sun = rgb(0.2f, 0.18f, 0.2f);
    theme.sun_dir = V(0, 0, 1);
    theme.fog = rgb(0.08f, 0.03f, 0.04f);
    theme.fog_start = 3000;
    theme.fog_end = 10000;
    theme.sky_top = theme.sky_horizon = theme.sky_bottom = rgb(0.01f, 0.01f, 0.02f);
    theme.stars = 0;
    theme.kill_z = -1000;
    theme.gravity = 2.4f;
    col3 alarm = rgb(1, 0.15f, 0.1f);

    // the cargo bay (the pirates came in through the wall), a corridor, the engine room
    Room(0, 2400, -1000, 1000, 1200, T_GRATE, T_PANEL, 0, 220, 0, 0, 0, 0);
    Room(2460, 3600, -220, 220, 420, T_GRATE, T_PANEL, 220, 220, 0, 0, 0, 0);
    Room(3660, 5400, -800, 800, 1000, T_GRATE, T_PANEL, 220, 0, 0, 0, 0, 0);
    SLAB(900, 600, 140, 140, 0, 200, T_CRATE);
    SLAB(1500, -650, 120, 160, 0, 180, T_CRATE);
    SLAB(500, -550, 100, 100, 0, 150, T_CRATE);
    SLAB(2000, 750, 160, 110, 0, 240, T_CRATE);
    // the breach: a boarding tube punched through the hull
    for (int i = 0; i < 16; i++) {
        float A = 2 * PI * i / 16;
        GBox(V(1300 + cosf(A) * 220, 1028, 320 + sinf(A) * 220), V(30, 4, 8), rgb(1, 0.4f, 0.1f));
    }
    Deco(V(1300, 1029, 320), V(200, 2, 200), T_WHITE, rgb(0.05f, 0.02f, 0.02f), 256, 0);
    spawn_npc(CR_SPARKY, 0, V(250, 780, 0), -60, "Sparky", true, false);
    spawn_npc(CR_LEO, 0, V(420, 820, 0), -80, "Leo", true, false);
    spawn_npc(CR_FLUFF, 0, V(700, 0, 0), 0, "FluffSmall", false, false);
    for (int k = -1; k <= 1; k += 2) {
        Cyl(V(4700, k * 520.f, 0), 110, 1000, 10, T_HULL, rgb(0.5f, 0.5f, 0.55f), true, -1);
        GBox(V(4700, k * 520.f, 500), V(112, 112, 30), rgb(0.3f, 0.7f, 1));
    }
    SLAB(5200, 0, 150, 300, 0, 280, T_COMPUTER);
    NipRing(V(1200, 0, 60), 500, 8, 0);
    NipLine(V(2600, 0, 60), V(3500, 0, 60), 4);
    Lamp(V(1200, 0, 1150), rgb(0.5f, 0.45f, 0.45f), 1500, 0);
    Lamp(V(300, 0, 900), alarm, 1000, 18);
    Lamp(V(2200, 0, 900), alarm, 1000, 18);
    Lamp(V(3000, 0, 380), alarm, 600, 12);
    Lamp(V(4500, 0, 900), rgb(0.5f, 0.5f, 0.6f), 1300, 0);
    Lamp(V(5000, 0, 700), alarm, 900, 16);
    return (level_setup_t){ V(700, 0, 120), 0, MUS_PIRATES };
}

// ================================================================ chapter 7: the Labyrinth of Time

static void VoidTheme(col3 horizon)
{
    theme.ambient = rgb(0.52f, 0.5f, 0.62f);
    theme.sun = rgb(0.4f, 0.36f, 0.5f);
    theme.sun_dir = vnorm(V(0.3f, -0.5f, 0.8f));
    theme.fog = rgb(0.08f, 0.03f, 0.12f);
    theme.fog_start = 5000;
    theme.fog_end = 40000;
    theme.sky_top = rgb(0.02f, 0, 0.06f);
    theme.sky_horizon = horizon;
    theme.sky_bottom = rgb(0.05f, 0.02f, 0.15f);
    theme.stars = 600;
    theme.kill_z = -1200;
}

// Old time-worn ornaments drifting in the void: broken pillars and clock rings
static void VoidRuins(int seed, vec3 center, float spread)
{
    rstream R = rs_make(seed);
    for (int i = 0; i < 18; i++) {
        vec3 P = vadd(center, V(rs_range(&R, -spread, spread), rs_range(&R, -spread, spread), rs_range(&R, -1500, 1500)));
        if (i % 2) {
            float r = rs_range(&R, 60, 140), h = rs_range(&R, 300, 900);
            Cyl(P, r, h, 8, T_RUNE, rgb(0.7f, 0.7f, 0.8f), false, -1);
        } else {
            float rad = rs_range(&R, 200, 600);
            for (int k = 0; k < 12; k++) {
                float A = 2 * PI * k / 12;
                GBoxR(vadd(P, V(cosf(A) * rad, 0, sinf(A) * rad)), V(6, 6, rad * 0.2f), 0, 0, -RAD2DEG(A), rgb(0.4f, 0.3f, 0.7f));
            }
            GBox(vadd(P, V(0, 0, rad * 0.35f)), V(4, 4, rad * 0.35f), rgb(0.6f, 0.5f, 0.9f));
        }
    }
}

static level_setup_t Chapter7(void)
{
    VoidTheme(rgb(0.28f, 0.1f, 0.4f));
    theme.gravity = 2.2f;
    col3 ghostly = C3(0.5f, 1.1f, 1.3f);
    VoidRuins(7, V(0, 3000, 0), 6000);

    // ---- the start, and the bridge north to the heart
    SLAB(0, 0, 400, 400, -100, 0, T_RUNE);
    spawn_buddy(CR_LEO, V(-200, -200, 120), -170);
    spawn_buddy(CR_FLUFF, V(200, -200, 60), 170);
    spawn_checkpoint(V(0, -250, 0), 90, T_RUNE);
    SLAB(0, 900, 150, 500, -60, 0, T_RUNE);
    CYL(V(0, 2100, -200), 700, 200, 16, T_RUNE);
    spawn_goal("Core", V(0, 2100, 0), 230, false);
    for (int i = 0; i < 24; i++) {
        float A = 2 * PI * i / 24;
        GBoxR(V(cosf(A) * 500, 2100 + sinf(A) * 500, 4), V(40, 6, 3), 0, RAD2DEG(A) + 90, 0, rgb(0.5f, 0.3f, 0.9f));
    }
    Ghost(CR_FLUFF, V(400, 2300, 0), 180, "EchoFluff", ghostly);
    NipLine(V(0, 450, 50), V(0, 1350, 50), 4);

    // ---- west: narrow walkways, rifts drifting across
    SLAB(-750, 0, 250, 120, -60, 0, T_RUNE);
    SLAB(-1500, 0, 250, 100, -60, 0, T_RUNE);
    spawn_mover(V(-2150, 0, -15), V(95, 95, 15), T_RUNE, C3(0.85f, 0.75f, 0.7f), MV_CRUMBLE, V(0, 0, 0), 3, 0, false);
    spawn_hazard(HZ_RIFT, V(-1150, 450, 60), V(0, -900, 0), 2.2f, 0.5f);
    spawn_hazard(HZ_RIFT, V(-1650, 450, 60), V(0, -900, 0), 2.4f, 0.1f);
    SLAB(-3000, 0, 350, 350, -100, 0, T_RUNE);
    spawn_hazard(HZ_RIFT, V(-1500, -450, 60), V(0, 900, 0), 3, 0);
    spawn_hazard(HZ_RIFT, V(-2250, 450, 60), V(0, -900, 0), 2.6f, 0.3f);
    spawn_hazard(HZ_RIFT, V(-2450, -450, 60), V(0, 900, 0), 3.4f, 0.7f);
    spawn_pickup(PK_SHARD, V(-3100, 0, 120), true);
    Ghost(CR_SPARKY, V(-2850, 200, 0), 0, "EchoSparky", ghostly);
    spawn_checkpoint(V(-750, 0, 0), 180, T_RUNE);
    NipLine(V(-600, 0, 50), V(-2400, 0, 50), 6);

    // ---- east: across the gap inside a gravity distortion
    SLAB(800, 0, 400, 120, -60, 0, T_RUNE);
    SLAB(1600, 0, 250, 250, -80, 0, T_RUNE);
    spawn_checkpoint(V(1600, -150, 0), 0, T_RUNE);
    Ghost(CR_LEO, V(1700, 150, 0), 180, "EchoLeo", ghostly);
    spawn_hazard(HZ_GRAVITY, V(2650, 0, 350), V(950, 0, 0), 1, 0);
    SLAB(2250, 0, 100, 100, 100, 160, T_RUNE);
    SLAB(2700, 200, 100, 100, 330, 390, T_RUNE);
    SLAB(3100, -150, 100, 100, 560, 620, T_RUNE);
    SLAB(3650, 0, 300, 300, 700, 800, T_RUNE);
    spawn_pickup(PK_SHARD, V(3700, 0, 900), true);
    Nip(V(2250, 0, 220));
    Nip(V(2700, 200, 450));
    Nip(V(3100, -150, 680));

    // ---- through the wormhole: a far-off island of moving stones
    spawn_teleporter("C", V(0, 2650, 0), 90, rgb(0.6f, 0.4f, 1));
    spawn_teleporter("C", V(0, 7000, 0), 90, rgb(0.6f, 0.4f, 1));
    SLAB(0, 7000, 300, 300, -100, 0, T_RUNE);
    SLAB(0, 7650, 120, 300, -60, 0, T_RUNE);
    spawn_mover(V(-450, 8250, -15), V(130, 130, 15), T_RUNE, W, MV_LINEAR, V(900, 0, 0), 4, 0, true);
    SLAB(0, 8850, 220, 220, -60, 0, T_RUNE);
    spawn_checkpoint(V(0, 8750, 0), 0, T_RUNE);
    spawn_hazard(HZ_RIFT, V(-400, 8850, 60), V(800, 0, 0), 2.8f, 0);
    SLAB(450, 8850, 100, 100, 0, 150, T_RUNE);
    SLAB(750, 8850, 100, 100, 0, 300, T_RUNE);
    SLAB(1050, 8850, 100, 100, 0, 450, T_RUNE);
    SLAB(1450, 8850, 220, 220, 0, 600, T_RUNE);
    spawn_pickup(PK_SHARD, V(1450, 8850, 720), true);
    spawn_teleporter("Home", V(1450, 9000, 600), 90, rgb(0.3f, 1, 0.7f));
    spawn_teleporter("Home", V(250, -250, 0), 90, rgb(0.3f, 1, 0.7f));
    NipLine(V(0, 7400, 50), V(0, 7900, 50), 3);
    VoidRuins(77, V(0, 8000, 0), 3000);

    // ---- south: the broken clock
    static const plat_t clock[] = {
        { 's', 0, -850, 0, 80 }, { 'c', 0, -1350, 40, 100 }, { 'o', 0, -2050, 90, 110, 330, 0, 0, 6 },
        { 'K', 0, -2950, 120, 140, -90 }, { 'b', -480, -3300, 220, 120, .period = 4 }, { 'B', -1020, -3500, 320, 120, .period = 4 },
        { 's', -1500, -3650, 400, 70 }, { 'o', -2200, -3650, 450, 110, 330, 0, 60, 5 }, { 's', -3050, -3650, 520, 260 },
    };
    COURSE(clock, T_RUNE, T_MARBLE, T_RUNE);
    spawn_hazard(HZ_RIFT, V(-300, -1350, 100), V(600, 0, 0), 2.4f, 0);
    spawn_hazard(HZ_RIFT, V(-1500, -3950, 460), V(0, 600, 0), 2.2f, 0.4f);
    spawn_pickup(PK_SHARD, V(-3050, -3750, 640), true);
    spawn_teleporter("Clock", V(-3180, -3540, 520), 0, rgb(0.3f, 1, 0.7f));
    spawn_teleporter("Clock", V(-280, 250, 0), 0, rgb(0.3f, 1, 0.7f));
    for (int i = 0; i < 8; i++) Nip(V(clock[i].x, clock[i].y, clock[i].z + 70));

    // ---- over the heart: a tower that's only there for a while after the switch is stepped on
    {
        plat_t tower[10];
        tower[0] = (plat_t){ 'W', -480, 2100, 12, 100, 0, .period = 17 };
        for (int i = 0; i < 8; i++) {
            float a = DEG2RAD(230 + i * 55.f);
            tower[i + 1] = (plat_t){ 't', cosf(a) * 430, 2100 + sinf(a) * 430, 170 + i * 165.f, 110, 0 };
            Nip(V(tower[i + 1].x, tower[i + 1].y, tower[i + 1].z + 70));
        }
        tower[9] = (plat_t){ 's', 0, 2100, 1480, 150 };
        course(tower, 10, T_RUNE, T_RUNE, T_RUNE);
        spawn_pickup(PK_SHARD, V(0, 2100, 1570), true);
    }

    // ---- through another wormhole: an isle of echoes
    spawn_teleporter("Isle", V(520, 1750, 0), -135, rgb(1, 0.4f, 0.8f));
    spawn_teleporter("Isle", V(6000, 5080, 0), 90, rgb(1, 0.4f, 0.8f));
    CYL(V(6000, 6000, -150), 1000, 150, 16, T_RUNE);
    ambush_add("Echoes", V(6000, 6050, 0), 640, "www|wwo|Wwoo", true);
    spawn_checkpoint(V(5900, 5280, 0), 90, T_RUNE);
    return (level_setup_t){ V(0, -100, 60), 90, MUS_LABYRINTH };
}

// ================================================================ chapter 8: Riddles of the Ancients

// A round of invisible wall, to keep fights from spilling into the void
static void Ring(vec3 c, float r, int sides, float h)
{
    for (int s = 0; s < sides; s++) {
        float A = 2 * PI * s / sides;
        vec3 N = V(cosf(A), sinf(A), 0);
        Wall(vadd(vadd(c, vmul(N, r + 25)), V(0, 0, h * 0.5f)), V(25, r * tanf(PI / sides) + 10, h * 0.5f), RAD2DEG(A));
    }
}

static level_setup_t Chapter8(void)
{
    VoidTheme(rgb(0.08f, 0.2f, 0.3f));
    theme.gravity = 2.4f;
    VoidRuins(8, V(0, 0, 0), 8000);

    // ---- the hub: a round chamber, its hologram, three portals
    CYL(vsub(spot_ch8_hub, V(0, 0, 200)), 1100, 200, 16, T_MARBLE);
    Ring(spot_ch8_hub, 1100, 16, 600);
    for (int i = 0; i < 8; i++) {
        float A = 2 * PI * i / 8 + PI / 8;
        vec3 d = V(cosf(A), sinf(A), 0);
        CYL(vmad(spot_ch8_hub, d, 1000), 60, 700, 8, T_MARBLE);
        Lamp(vadd(vmad(spot_ch8_hub, d, 900), V(0, 0, 500)), rgb(0.3f, 0.8f, 0.9f), 700, 14);
    }
    for (int r = 0; r < 3; r++) {
        // the holographic interface: rings of ancient symbols
        float rad = 140 + r * 60.f;
        for (int k = 0; k < 16; k++) {
            float A = 2 * PI * k / 16 + r;
            GBoxR(vadd(spot_ch8_hub, V(cosf(A) * rad, sinf(A) * rad, 420 + r * 50.f)), V(10, 3, 14), 0, RAD2DEG(A), 0, cmul(rgb(0.3f, 0.9f, 1), 1 - r * 0.2f));
        }
    }
    Lamp(vadd(spot_ch8_hub, V(0, 0, 450)), rgb(0.4f, 0.9f, 1), 1200, 30);
    spawn_buddy(CR_LEO, V(-300, -500, 120), -170);
    spawn_buddy(CR_FLUFF, V(300, -500, 60), 170);
    spawn_checkpoint(V(0, -400, 0), 90, T_MARBLE);
    spawn_teleporter("A", vadd(spot_ch8_hub, V(0, -800, 0)), 90, rgb(0.3f, 0.9f, 1));
    spawn_teleporter("B", vadd(spot_ch8_hub, V(800, 0, 0)), 180, rgb(1, 0.4f, 0.8f));
    spawn_teleporter("C", vadd(spot_ch8_hub, V(-800, 0, 0)), 0, rgb(1, 0.85f, 0.3f));
    NipRing(vadd(spot_ch8_hub, V(0, 0, 50)), 600, 8, 0.4f);

    // ---- the lost scientist's laboratory: the quantum tiles
    SLAB(spot_ch8_lab.x, spot_ch8_lab.y, 800, 800, -100, 0, T_MARBLE);
    Ring(spot_ch8_lab, 820, 12, 400);
    spawn_teleporter("A", vadd(spot_ch8_lab, V(0, -620, 0)), 90, rgb(0.3f, 0.9f, 1));
    for (int i = 0; i < 9; i++) spawn_pad(vadd(spot_ch8_lab, V((i % 3 - 1) * 200.f, (i / 3 - 1) * 200.f, 12)), i);
    Ghost(CR_ELDER, vadd(spot_ch8_lab, V(-500, -400, 0)), 45, "Scientist", C3(0.5f, 1.1f, 1.3f));
    Lamp(vadd(spot_ch8_lab, V(0, 0, 500)), rgb(0.4f, 0.9f, 1), 1100, 0);

    // ---- the warrior princess's arena
    CYL(vsub(spot_ch8_arena, V(0, 0, 200)), 1000, 200, 16, T_MARBLE);
    Ring(spot_ch8_arena, 1000, 16, 600);
    spawn_teleporter("B", vadd(spot_ch8_arena, V(-780, 0, 0)), 0, rgb(1, 0.4f, 0.8f));
    Ghost(CR_LOCAL, vadd(spot_ch8_arena, V(-500, 450, 0)), -45, "Princess", C3(1.2f, 0.75f, 1.2f));
    for (int i = 0; i < 6; i++) {
        float A = 2 * PI * i / 6;
        vec3 d = V(cosf(A), sinf(A), 0);
        CYL(vmad(spot_ch8_arena, d, 900), 50, 500, 8, T_MARBLE);
        // the hidden arsenal: ancient weapons along the walls
        Block(vadd(vmad(spot_ch8_arena, d, 960), V(0, 0, 250)), V(6, 20, 160), T_WHITE, rgb(0.8f, 0.7f, 0.4f), 256, RAD2DEG(A));
    }
    Lamp(vadd(spot_ch8_arena, V(0, 0, 600)), rgb(1, 0.6f, 0.9f), 1300, 0);

    // ---- the trial of the leap
    spawn_teleporter("D", vadd(spot_ch8_hub, V(0, 800, 0)), -90, rgb(0.5f, 1, 0.5f));
    SLAB(0, 7000, 320, 320, -100, 0, T_MARBLE);
    spawn_teleporter("D", V(0, 6800, 0), 90, rgb(0.5f, 1, 0.5f));
    spawn_checkpoint(V(220, 7050, 0), 90, T_MARBLE);
    static const plat_t leap[] = {
        { 's', 0, 7700, 40, 75 }, { 'b', -100, 8250, 110, 115, .period = 4 }, { 'B', 150, 8800, 190, 115, .period = 4 },
        { 's', 0, 9350, 260, 70 }, { 'm', -450, 9950, 300, 115, 900, 0, 0, 4.4f }, { 's', 0, 10550, 340, 70 }, { 'c', 100, 11080, 410, 95 },
        { 'K', 0, 11650, 480, 150, 90 }, { 'o', 0, 12400, 520, 115, 340, 0, 0, 5 }, { 's', 0, 13150, 580, 70 },
        { 'c', -250, 13600, 650, 90 }, { 'c', 100, 14050, 720, 90 }, { 's', -100, 14550, 780, 70 },
        { 'b', 200, 15050, 850, 110, .period = 3.6f }, { 'B', -50, 15600, 920, 110, .period = 3.6f }, { 's', 0, 16250, 980, 270 },
    };
    COURSE(leap, T_MARBLE, T_RUNE, T_MARBLE);
    spawn_hazard(HZ_RIFT, V(-450, 9350, 330), V(900, 0, 0), 2.6f, 0);
    spawn_hazard(HZ_RIFT, V(450, 10550, 410), V(-900, 0, 0), 2.3f, 0.3f);
    spawn_hazard(HZ_RIFT, V(-450, 13150, 650), V(900, 0, 0), 2.1f, 0.6f);
    spawn_hazard(HZ_RIFT, V(400, 14550, 850), V(-900, 0, 0), 2, 0.2f);
    for (int i = 0; i < 15; i++) Nip(V(leap[i].x, leap[i].y, leap[i].z + 70));
    spawn_pickup(PK_KEY, V(0, 16350, 1090), true);
    spawn_teleporter("E", V(0, 16100, 980), 90, rgb(0.5f, 1, 0.5f));
    spawn_teleporter("E", vadd(spot_ch8_hub, V(560, 560, 0)), -135, rgb(0.5f, 1, 0.5f));

    spawn_checkpoint(vadd(spot_ch8_arena, V(-560, 120, 0)), 0, T_MARBLE);
    spawn_checkpoint(vadd(spot_ch8_riddles, V(400, 120, 0)), 180, T_MARBLE);
    // ---- the riddle stones
    SLAB(spot_ch8_riddles.x, spot_ch8_riddles.y, 700, 500, -100, 0, T_MARBLE);
    Ring(spot_ch8_riddles, 720, 12, 400);
    spawn_teleporter("C", vadd(spot_ch8_riddles, V(600, 0, 0)), 180, rgb(1, 0.85f, 0.3f));
    for (int i = 0; i < 3; i++) {
        CYL(vadd(spot_ch8_riddles, V(-400, (i - 1) * 300.f, 0)), 70, 60, 8, T_MARBLE);
        static const char *ids[3] = { "Riddle0", "Riddle1", "Riddle2" };
        spawn_npc(CR_BEING, i, vadd(spot_ch8_riddles, V(-400, (i - 1) * 300.f, 60)), 0, ids[i], true, false);
    }
    Lamp(vadd(spot_ch8_riddles, V(0, 0, 500)), rgb(1, 0.85f, 0.5f), 1100, 0);
    return (level_setup_t){ V(0, -250, 60), 90, MUS_LABYRINTH };
}

// ================================================================ chapter 9: another dimension

// A floating island: a disc on top, a rocky cone hanging under it, maybe some crystals
static void Isle(vec3 top, float r, int crystals)
{
    CYL(vsub(top, V(0, 0, 60)), r, 60, 14, T_ISLAND);
    Cyl(vsub(top, V(0, 0, 60 + r * 0.9f)), 40, r * 0.9f, 10, T_ROCK, rgb(0.6f, 0.5f, 0.75f), false, r * 0.95f);
    rstream R = rs_make((int)(top.x * 7 + top.y * 3));
    for (int i = 0; i < crystals; i++) {
        float A = rs_range(&R, 0, 2 * PI), D = rs_range(&R, r * 0.5f, r * 0.85f);
        vec3 P = vadd(top, V(cosf(A) * D, sinf(A) * D, 0));
        float cr = rs_range(&R, 25, 50), ch = rs_range(&R, 120, 280);
        Cyl(P, cr, ch, 6, T_CRYSTAL, W, true, 0);
        GDiamond(vadd(P, V(0, 0, 60)), 20, rgb(0.6f, 0.4f, 1), 1.6f);
    }
}

static level_setup_t Chapter9(void)
{
    theme.ambient = rgb(0.7f, 0.65f, 0.75f);
    theme.sun = rgb(0.4f, 0.4f, 0.5f);
    theme.sun_dir = vnorm(V(-0.3f, 0.4f, 0.85f));
    theme.fog = rgb(0.45f, 0.3f, 0.58f);
    theme.fog_start = 7000;
    theme.fog_end = 45000;
    theme.sky_top = rgb(0.12f, 0.04f, 0.3f);
    theme.sky_horizon = rgb(0.8f, 0.45f, 0.75f);
    theme.sky_bottom = rgb(0.2f, 0.6f, 0.75f);
    theme.stars = 300;
    theme.kill_z = -350;
    theme.gravity = 1.6f;

    // the sea of glowing energy
    w_block(V(0, 0, -400), V(40000, 40000, 2), T_ENERGY, W, 1024, 0, false, 63 & ~16);
    rstream R = rs_make(99);
    for (int i = 0; i < 40; i++) {
        vec3 p = V(rs_range(&R, -9000, 9000), rs_range(&R, -9000, 9000), rs_range(&R, -200, 3000));
        GDiamond(p, rs_range(&R, 10, 30), rgb(0.8f, 0.7f, 1), 1);
    }
    for (int i = 0; i < 10; i++) {
        // distant islands drifting
        float A = 2 * PI * i / 10;
        float z = rs_range(&R, -200, 2500), r = rs_range(&R, 800, 1800);
        Isle(V(cosf(A) * 12000, sinf(A) * 12000, z), r, 3);
    }

    // ---- the start
    Isle(V(0, 0, 0), 700, 4);
    spawn_buddy(CR_LEO, V(-200, -250, 120), -170);
    spawn_buddy(CR_FLUFF, V(200, -250, 60), 170);
    spawn_checkpoint(V(0, -300, 0), 90, T_CRYSTAL);

    // ---- east: the sprites' island
    Isle(V(1100, 0, 0), 230, 0);
    Isle(V(1700, 150, 80), 230, 0);
    Isle(V(2300, -100, 40), 230, 0);
    Isle(V(3500, 0, 100), 1100, 6);
    spawn_npc(CR_BEING, 0, V(2550, 250, 100), 180, "Being0", true, false);
    for (int i = 0; i < SPRITES_ALL; i++) {
        float A = 2 * PI * i / SPRITES_ALL + 0.3f;
        spawn_pickup(PK_SPRITE, V(3500 + cosf(A) * 550, sinf(A) * 550, 180), true);
    }
    spawn_checkpoint(V(2700, -200, 100), 0, T_CRYSTAL);
    NipLine(V(700, 0, 60), V(2300, -100, 110), 5);

    // ---- north: the crystal spire
    Isle(V(0, 1000, 0), 250, 0);
    Isle(V(200, 1700, 50), 250, 0);
    Isle(V(0, 2400, 100), 250, 0);
    vec3 spire = V(0, 3500, 0);
    Isle(spire, 800, 3);
    Cyl(spire, 160, 1600, 8, T_CRYSTAL, W, true, 60);
    for (int i = 0; i < 7; i++) {
        float A = i * PI / 3.f + PI;
        vec3 P = vadd(spire, V(cosf(A) * 400, sinf(A) * 400, 200.f * (i + 1) - 30));
        CYL(P, 140, 30, 6, T_CRYSTAL);
        GDiamond(vsub(P, V(0, 0, 20)), 30, rgb(0.6f, 0.4f, 1), 0.6f);
        Nip(vadd(P, V(0, 0, 90)));
    }
    CYL(vadd(spire, V(0, 0, 1600)), 260, 30, 10, T_CRYSTAL);
    spawn_pickup(PK_MOTE, vadd(spire, V(0, 0, 1720)), true);
    spawn_mover(vadd(spire, V(600, 300, 200)), V(110, 110, 15), T_CRYSTAL, W, MV_LINEAR, V(0, 0, 800), 5, 0, true);
    spawn_npc(CR_BEING, 1, vadd(spire, V(450, -450, 0)), 200, "Being1", true, false);
    spawn_checkpoint(V(0, 2900, 0), 90, T_CRYSTAL);

    // ---- west: beams of light up to the island in the sky
    Isle(V(-900, 300, 0), 230, 0);
    Isle(V(-1500, 650, 0), 230, 0);
    Isle(V(-2000, 800, 0), 550, 3);
    spawn_hazard(HZ_LIFT, V(-2000, 800, 0), V(0, 0, 1950), 1, 0);
    Isle(V(-2000, 1450, 1800), 450, 4);
    spawn_pickup(PK_MOTE, V(-2000, 1550, 1900), true);
    spawn_npc(CR_BEING, 2, V(-2200, 450, 0), 60, "Being2", true, false);
    spawn_hazard(HZ_LIFT, V(-2250, 1550, 1800), V(0, 0, 500), 1, 0);   // a little one for the view
    NipLine(V(-2000, 800, 300), V(-2000, 800, 1500), 5);

    // ---- south: across a gravity well to the temple in the crystal cavern
    Isle(V(0, -1000, 0), 260, 0);
    Isle(V(-200, -1700, 50), 260, 0);
    spawn_hazard(HZ_GRAVITY, V(-100, -2350, 150), V(550, 0, 0), 1, 0);
    vec3 temple = V(0, -3300, 0);
    Isle(temple, 1000, 0);
    for (int i = 0; i < 12; i++) {
        float A = 2 * PI * i / 12;
        if (sinf(A) > 0.6f) continue;   // leave the way in open
        Cyl(vadd(temple, vmul(V(cosf(A), sinf(A), 0), 900)), 110, 700 + 300.f * (i % 3), 6, T_CRYSTAL, W, true, 0);
    }
    SLAB(temple.x, temple.y - 300, 450, 350, 0, 60, T_MARBLE);
    SLAB(temple.x, temple.y - 630, 450, 20, 60, 600, T_MARBLE);
    SLAB(temple.x - 430, temple.y - 330, 20, 330, 60, 600, T_MARBLE);
    SLAB(temple.x + 430, temple.y - 330, 20, 330, 60, 600, T_MARBLE);
    SLAB(temple.x, temple.y - 330, 470, 360, 600, 650, T_CRYSTAL);
    spawn_goal("Temple", vadd(temple, V(0, -300, 60)), 200, false);
    npc_t *ent = spawn_npc(CR_BEING, 3, vadd(temple, V(0, -520, 60)), 90, "Entity", false, false);
    if (ent) ent->rig.scale = 1.8f;
    spawn_npc(CR_BEING, 3, vadd(temple, V(350, 400, 0)), 200, "Being3", true, false);
    Lamp(vadd(temple, V(0, -330, 400)), rgb(1, 0.85f, 0.55f), 1000, 24);
    spawn_checkpoint(V(-200, -1700, 50), -90, T_CRYSTAL);
    // (and what's got there first)
    ambush_add("Temple", vadd(temple, V(0, 330, 0)), 470, "www|wwoo|Ww", true);

    // ---- beyond the spire, east: the crystal gauntlet
    static const plat_t gauntlet[] = {
        { 's', 1150, 3600, 60, 80 }, { 'o', 1850, 3600, 110, 110, 300, 0, 0, 5.4f }, { 's', 2560, 3600, 170, 75 },
        { 'b', 3100, 3750, 250, 115, .period = 4 }, { 'B', 3680, 3550, 330, 115, .period = 4 }, { 'K', 4250, 3600, 380, 160, 0 },
        { 'c', 4850, 3700, 450, 95 }, { 's', 5400, 3550, 520, 70 }, { 'm', 5900, 3200, 590, 115, 0, 800, 0, 4.4f },
        { 's', 6500, 3600, 640, 70 }, { 'b', 7000, 3750, 720, 110, .period = 3.6f }, { 'B', 7520, 3500, 800, 110, .period = 3.6f }, { 's', 8200, 3600, 860, 270 },
    };
    COURSE(gauntlet, T_CRYSTAL, T_CRYSTAL, T_CRYSTAL);
    spawn_hazard(HZ_RIFT, V(2560, 3200, 240), V(0, 800, 0), 2.6f, 0);
    spawn_hazard(HZ_RIFT, V(5400, 3950, 590), V(0, -800, 0), 2.3f, 0.4f);
    spawn_hazard(HZ_RIFT, V(6500, 3200, 710), V(0, 800, 0), 2.1f, 0.7f);
    for (int i = 0; i < 12; i++) Nip(V(gauntlet[i].x, gauntlet[i].y, gauntlet[i].z + 70));
    spawn_pickup(PK_MOTE, V(8280, 3600, 970), true);
    spawn_teleporter("G", V(8100, 3780, 860), 180, rgb(1, 0.8f, 0.4f));
    spawn_teleporter("G", V(350, 250, 0), -135, rgb(1, 0.8f, 0.4f));

    // ---- south-west: where the light doesn't reach
    Isle(V(-950, -750, 0), 230, 0);
    Isle(V(-1650, -1300, 40), 220, 0);
    Isle(V(-2900, -2300, 0), 950, 5);
    spawn_checkpoint(V(-2250, -1850, 0), -135, T_CRYSTAL);
    ambush_add("Shadows", V(-2950, -2350, 0), 640, "wwo|wwww|Wwoo", true);
    return (level_setup_t){ V(0, -150, 60), 90, MUS_DIMENSION };
}

// ================================================================ chapter 10: the Laser Trap
// (made for the N64: the story's last chapter, which the Unreal version left "to be continued")

const vec3 spot_ch10_cell = { 0, 980, 0 };
const vec3 spot_ch10_bridge = { 4200, 2600, 0 };
const vec3 spot_ch10_prof = { 4200, 3100, 0 };

// A wall of the station: circuitry, with a strip of violet light along the top
static void StationWall(float x, float y, float hx, float hy, float h)
{
    SLAB(x, y, hx, hy, 0, h, T_CIRCUIT);
    GBox(V(x, y, h - 30), V(hx + 1, hy + 1, 4), rgb(0.6f, 0.3f, 1));
}

// A force field across a doorway (opened by a keycard or a lock)
static void FieldDoor(const char *id, vec3 c, vec3 half, float yaw)
{
    spawn_door(id, c, half, yaw);
}

static level_setup_t Chapter10(void)
{
    theme.ambient = rgb(0.46f, 0.42f, 0.56f);
    theme.sun = rgb(0.22f, 0.2f, 0.3f);
    theme.sun_dir = V(0, 0, 1);
    theme.fog = rgb(0.04f, 0.02f, 0.08f);
    theme.fog_start = 3000;
    theme.fog_end = 12000;
    theme.sky_top = rgb(0.01f, 0.01f, 0.03f);
    theme.sky_horizon = rgb(0.1f, 0.03f, 0.16f);
    theme.sky_bottom = rgb(0.03f, 0, 0.05f);
    theme.stars = 500;
    theme.kill_z = -900;
    theme.gravity = 2.4f;
    col3 violet = rgb(0.7f, 0.35f, 1), alarm = rgb(1, 0.15f, 0.25f), cold = rgb(0.45f, 0.5f, 0.7f);

    // ---- the cell: Sparky, Leo and Fluffernutter, behind a force field
    SLAB(0, 1050, 300, 300, -60, 0, T_STATION);
    SLAB(0, 1050, 330, 330, 450, 490, T_STATION);
    StationWall(0, 1380, 330, 30, 450);                     // back wall
    StationWall(-330, 1050, 30, 330, 450);                  // sides
    StationWall(330, 1050, 30, 330, 450);
    StationWall(-215, 735, 145, 15, 450);                   // front, either side of the field
    StationWall(215, 735, 145, 15, 450);
    SLAB(0, 735, 70, 15, 380, 450, T_CIRCUIT);
    SLAB(-200, 1250, 90, 110, 0, 60, T_BLANKET);            // bunks
    SLAB(200, 1250, 90, 110, 0, 60, T_BLANKET);
    FieldDoor("Cell", V(0, 735, 190), V(70, 12, 190), 0);
    spawn_repair("Lock", V(-250, 900, 0), 0, false);       // the cell's lock: Sparky rewires it
    spawn_npc(CR_LEO, 0, V(170, 1050, 0), -120, "Leo", true, false);
    spawn_npc(CR_FLUFF, 0, V(120, 880, 0), -90, "Fluff", true, false);
    Lamp(V(0, 1050, 420), rgb(0.6f, 0.4f, 0.9f), 700, 10);
    Nip(V(-200, 1250, 110));
    Nip(V(200, 1250, 110));

    // ---- the cell block: a long hall, two empty cells, guards, tripwire lasers
    SLAB(500, 100, 1900, 600, -60, 0, T_STATION);
    SLAB(500, 100, 1930, 630, 600, 640, T_STATION);
    StationWall(500, -530, 1930, 30, 600);                  // south wall
    StationWall(-1430, 100, 30, 600, 600);                  // west end
    // north wall, with the doorway out of the cell
    StationWall(-750, 700, 680, 20, 600);
    StationWall(1235, 700, 1165, 20, 600);
    SLAB(0, 700, 70, 20, 380, 600, T_CIRCUIT);
    // east end, with the doorway to the core
    StationWall(2400, -330, 30, 200, 600);
    StationWall(2400, 465, 30, 235, 600);
    SLAB(2400, 50, 30, 180, 380, 600, T_CIRCUIT);
    // the empty cells either side: force fields over dark doorways
    for (int k = 0; k < 2; k++) {
        float x = k ? 1000 : -1000;
        Deco(V(x, 678, 190), V(180, 1, 190), T_WHITE, rgb(0.06f, 0.04f, 0.1f), 256, 0);
        GBox(V(x, 676, 190), V(180, 1, 190), cmul(violet, 0.3f));
        for (int b = -2; b <= 2; b++) GBox(V(x + b * 70.f, 675, 190), V(4, 2, 190), violet);
    }
    for (float x = -1100; x <= 2100; x += 800) Lamp(V(x, 100, 560), cold, 900, 12);
    Lamp(V(500, -450, 300), alarm, 700, 10);
    // crates stacked at the west end: up to the first access card
    SLAB(-1250, -300, 140, 140, 0, 150, T_CRATE);
    SLAB(-1250, -50, 140, 110, 0, 300, T_CRATE);
    SLAB(-1250, 250, 140, 140, 0, 450, T_CRATE);
    spawn_pickup(PK_KEYCARD, V(-1250, 250, 540), true);
    spawn_checkpoint(V(0, 400, 0), -90, T_STATION);
    ambush_add("Hall", V(130, 80, 0), 450, "rr|rrh|Rr", true);
    Foe(EN_GUNNER, V(-900, -350, 0), BRUTE_ROBOT, 1200);
    spawn_goal("Dock", V(-700, -250, 0), 200, false);       // where the ship's held
    Foe(EN_ROBOT, V(-600, -100, 0), 0, 900);
    Foe(EN_ROBOT, V(1600, 200, 0), 1, 900);
    spawn_hazard(HZ_SWEEP, V(600, -500, 0), V(500, 1150, 0), 3.2f, 0);
    spawn_hazard(HZ_SWEEP, V(1500, -500, 0), V(500, 1150, 0), 2.6f, 0.5f);
    NipLine(V(-1000, 100, 40), V(2200, 100, 40), 8);
    NipRing(V(-1250, 250, 500), 80, 3, 0);

    // ---- the core: walkways round the energy column, over a long drop
    SLAB(2700, 100, 270, 330, -60, 0, T_STATION);           // landing
    SLAB(2850, -500, 150, 300, -60, 0, T_STATION);          // ... and the walkway south from it
    StationWall(4130, -1430, 1730, 30, 1400);               // south
    StationWall(5860, -35, 30, 1395, 1400);                 // east
    StationWall(2400, -995, 30, 435, 1400);                 // west, either side of the hall
    StationWall(2400, 1045, 30, 315, 1400);
    SLAB(2400, 85, 30, 645, 640, 1400, T_CIRCUIT);          // ... and over its end
    StationWall(3235, 1340, 805, 20, 1400);                 // north, either side of the bridge's door
    StationWall(5095, 1340, 735, 20, 1400);
    SLAB(4200, 1340, 160, 20, 680, 1400, T_CIRCUIT);
    Slab(4130, -35, 1730, 1415, 1400, 1440, T_STATION, rgb(0.6f, 0.6f, 0.7f), 256);
    // the energy column, and the far floor of the shaft
    Cyl(V(4200, 0, -1300), 260, 2700, 12, T_ENERGY, W, true, 260);
    for (int i = 0; i < 4; i++) GBox(V(4200, 0, -900 + i * 600.f), V(280, 280, 12), violet);
    w_block(V(4130, -35, -1300), V(1700, 1395, 10), T_ENERGY, W, 512, 0, false, 63 & ~16);
    Lamp(V(4200, 0, 600), violet, 2200, 0);
    // south: a moving walkway to the second card's ledge
    spawn_mover(V(3150, -800, -15), V(140, 140, 15), T_STATION, W, MV_LINEAR, V(850, 0, 0), 5, 0, true);
    SLAB(4300, -1000, 300, 300, -60, 0, T_STATION);
    SLAB(4500, -1150, 90, 90, 0, 150, T_COMPUTER);
    spawn_pickup(PK_KEYCARD, V(4500, -1150, 240), true);
    Foe(EN_ROBOT, V(4250, -950, 0), 2, 500);
    spawn_hazard(HZ_SPARKS, V(4050, -1250, 40), V(0, 500, 0), 2.8f, 0.3f);
    spawn_checkpoint(V(4300, -800, 0), 180, T_STATION);
    NipLine(V(3300, -800, 60), V(3900, -800, 60), 4);
    // north: stepping stones up to the bridge's door
    SLAB(3250, 600, 120, 120, -60, 60, T_STATION);
    SLAB(3600, 850, 110, 110, -60, 180, T_STATION);
    spawn_mover(V(3950, 1000, 200), V(110, 110, 15), T_STATION, W, MV_BOB, V(0, 0, 110), 3, 0, true);
    SLAB(4200, 1150, 320, 160, -60, 300, T_STATION);
    Nip(V(3250, 600, 120));
    Nip(V(3600, 850, 240));
    Nip(V(3950, 1000, 330));
    spawn_checkpoint(V(4050, 1150, 300), 90, T_STATION);
    FieldDoor("Bridge", V(4200, 1340, 490), V(160, 12, 190), 0);
    // round the far side of the core, to a third card; and up, to a fourth
    static const plat_t far_side[] = {
        { 's', 4950, -860, 20, 75 }, { 'b', 5400, -640, 60, 105, .period = 4 }, { 's', 5480, -60, 40, 240 },
        { 'c', 5560, 480, 130, 95 }, { 's', 5450, 900, 230, 70 }, { 'b', 5050, 700, 350, 105, .period = 3.8f }, { 'B', 5150, 1080, 470, 105, .period = 3.8f }, { 's', 5600, 1150, 590, 170 },
    };
    COURSE(far_side, T_STATION, T_STATION, T_STATION);
    spawn_pickup(PK_KEYCARD, V(5520, -60, 120), true);
    spawn_checkpoint(V(5380, -190, 40), 90, T_STATION);
    Foe(EN_DRONE, V(5300, -300, 40), 0, 0);
    Foe(EN_DRONE, V(5500, 100, 40), 0, 0);
    spawn_pickup(PK_KEYCARD, V(5640, 1170, 680), true);
    Foe(EN_DRONE, V(5300, 900, 500), 0, 0);

    // ---- the bridge: Professor Whiskertron's control room, the laser trap's console
    SLAB(4200, 1420, 160, 80, 240, 300, T_STATION);         // a short walkway in
    spawn_checkpoint(V(4200, 1480, 300), 90, T_STATION);
    CYL(V(4200, 2600, 100), 1150, 200, 16, T_STATION);
    for (int i = 0; i < 16; i++) {
        float A = 2 * PI * i / 16;
        if (i == 12) continue;   // the way in
        vec3 d = V(cosf(A), sinf(A), 0);
        Wall(vadd(vmad(V(4200, 2600, 0), d, 1175), V(0, 0, 650)), V(25, 1150 * tanf(PI / 16) + 10, 350), RAD2DEG(A));
        Block(vadd(vmad(V(4200, 2600, 0), d, 1180), V(0, 0, 650)), V(30, 235, 350), T_CIRCUIT, W, 256, RAD2DEG(A));
        GBoxR(vadd(vmad(V(4200, 2600, 0), d, 1140), V(0, 0, 900)), V(4, 200, 5), 0, RAD2DEG(A), 0, violet);
    }
    // consoles round the edge, and the trap's own in the middle
    for (int i = 0; i < 6; i++) {
        float A = 2 * PI * i / 6 + PI / 6;
        vec3 d = V(cosf(A), sinf(A), 0);
        Block(vadd(vmad(V(4200, 2600, 0), d, 900), V(0, 0, 360)), V(60, 110, 60), T_COMPUTER, W, 256, RAD2DEG(A));
    }
    CYL(V(4200, 2600, 300), 160, 90, 10, T_CHROME);
    spawn_goal("Console", V(4200, 2600, 390), 200, false);
    // the giant laser, seen through the dome: a column of light rising through the roof
    Cyl(V(4200, 2600, 1200), 120, 2400, 10, T_WHITE, rgb(0.9f, 0.6f, 1), false, 30);
    GSphere(V(4200, 2600, 2400), V(220, 220, 220), 5, 8, rgb(1, 0.7f, 1));
    Lamp(V(4200, 2600, 900), violet, 1800, 30);
    Lamp(V(4200, 2000, 700), alarm, 900, 14);
    NipRing(V(4200, 2600, 360), 650, 10, 0);
    return (level_setup_t){ V(0, 980, 80), -90, MUS_STATION };
}

level_setup_t levels_build(int chapter)
{
    switch (chapter) {
    case 2: return Chapter2();
    case 3: return Chapter3();
    case 4: return Chapter4();
    case 5: return Chapter5();
    case 6: return Chapter6();
    case 7: return Chapter7();
    case 8: return Chapter8();
    case 9: return Chapter9();
    case 10: return Chapter10();
    case 1: return Chapter1();
    default: return levels2_build(chapter);
    }
}

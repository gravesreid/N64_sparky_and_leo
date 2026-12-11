// Part two's worlds (chapters 11-24): race tracks on Purrsia, a comet and round a neutron star;
// a colony on a crumbling asteroid; the junk moon's monster truck arena; a pirate harbour; an
// asteroid belt and the pirate armada in space; the wreckage at the singularity's edge; a city
// breaking up; the Professor's station; and the heart of the singularity itself.

#include "game.h"

#define W WHITE
static col3 rgb(float r, float g, float b) { return C3(r, g, b); }

// ---------------------------------------------------------------- building helpers (as levels.c's)

static void Block(vec3 c, vec3 h, tex_id t, col3 col, float ts, float yaw) { w_block(c, h, t, col, ts, yaw, true, 0); }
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

static void Theme(col3 amb, col3 sun, vec3 sun_dir, col3 fog, float fs, float fe, col3 top, col3 hor, col3 bot, int stars, float kill, float grav)
{
    theme.ambient = amb;
    theme.sun = sun;
    theme.sun_dir = vnorm(sun_dir);
    theme.fog = fog;
    theme.fog_start = fs;
    theme.fog_end = fe;
    theme.sky_top = top;
    theme.sky_horizon = hor;
    theme.sky_bottom = bot;
    theme.stars = stars;
    theme.kill_z = kill;
    theme.gravity = grav;
}

// what the chapter starts in, once Sparky's been put at the start (part2_placed)
static ride_kind start_ride;
static bool start_race;

// ---------------------------------------------------------------- shared pieces

// a grandstand along +X at base, facing +Y (turned by yaw): tiers, and a crowd of coloured dots
static void Grandstand(vec3 base, float len, float yaw, int seed)
{
    vec3 F = yaw_vec(yaw), R = yaw_vec(yaw - 90);
    rstream rs = rs_make(seed);
    for (int k = 0; k < 4; k++) {
        vec3 c = vmad(base, R, k * 110.f);
        Block(vadd(c, V(0, 0, 60 + k * 70.f)), V(len, 55, 60 + k * 70.f), T_PLANKS, rgb(0.6f, 0.55f, 0.5f), 256, yaw);
        for (int i = 0; i < (int)(len / 70); i++) {
            col3 col = rs_frand(&rs) < 0.5f ? rgb(1, 0.5f, 0.2f) : rs_frand(&rs) < 0.5f ? rgb(0.4f, 0.8f, 1) : rgb(1, 0.9f, 0.4f);
            // (a flat square each, facing the track: there are hundreds of them)
            vec3 p = vadd(vmad(vmad(c, F, -len + 70 * i + rs_range(&rs, 0, 40)), R, -8), V(0, 0, 135 + k * 140.f + rs_range(&rs, 0, 15)));
            vec3 w = vmul(F, 9), u = V(0, 0, 11);
            rm_quad(w_glow(p), vsub(vsub(p, w), u), vsub(vadd(p, w), u), vadd(vadd(p, w), u), vadd(vsub(p, w), u), vmul(R, -1), col);
        }
    }
    Block(vadd(vmad(base, R, 220), V(0, 0, 560)), V(len, 180, 8), T_AWNING, W, 256, yaw);
}

static void TyreStack(vec3 base)
{
    for (int k = 0; k < 3; k++) Cyl(vadd(base, V(0, 0, k * 30.f)), 55, 30, 8, T_WHITE, k % 2 ? rgb(0.9f, 0.9f, 0.9f) : rgb(0.12f, 0.12f, 0.13f), true, -1);
}

static void Palm(vec3 base, float h)
{
    Cyl(base, 30, h, 6, T_BARK, W, true, 20);
    rmesh *m = w_deco(T_LEAVES, base);
    for (int i = 0; i < 5; i++) {
        float a = 72.f * i;
        vec3 d = yaw_vec(a);
        rm_rbox_rot(m, vadd(vmad(base, d, 110), V(0, 0, h - 20)), V(120, 35, 6), -20, a, 0, rgb(0.5f, 0.9f, 0.4f), 0.8f, 3, 6);
    }
}

// a wall of the station (as chapter 10's)
static void StationWall(float x, float y, float hx, float hy, float h)
{
    SLAB(x, y, hx, hy, 0, h, T_CIRCUIT);
    GBox(V(x, y, h - 30), V(hx + 1, hy + 1, 4), rgb(0.6f, 0.3f, 1));
}

// a citizen to rescue, and the beacon they stand by
static void Citizen(vec3 feet, float yaw, int n, creature_t kind, int var)
{
    char id[8];
    snprintf(id, sizeof id, "C%d", n);
    spawn_npc(kind, var, feet, yaw, id, true, false);
    spawn_goal(id, vadd(vmad(feet, yaw_vec(yaw), 120), V(0, 0, 0)), 230, true);
    Lamp(vadd(feet, V(0, 0, 250)), rgb(0.4f, 1, 0.8f), 600, 10);
}

// ================================================================ 11: the Purrsia Grand Prix

static level_setup_t Chapter11(void)
{
    Theme(rgb(0.68f, 0.64f, 0.6f), rgb(0.55f, 0.5f, 0.4f), V(0.4f, 0.3f, 0.85f), rgb(0.75f, 0.8f, 0.95f), 6000, 30000,
          rgb(0.25f, 0.45f, 0.85f), rgb(0.85f, 0.85f, 0.95f), rgb(0.4f, 0.5f, 0.3f), 0, -400, 2.4f);
    w_sky_body(V(-40000, 30000, 26000), V(6000, 6000, 6000), cmul(rgb(1, 0.75f, 0.55f), 0.8f));
    w_sky_body(V(30000, -45000, 20000), V(2500, 2500, 2500), cmul(rgb(0.8f, 0.9f, 1), 0.6f));
    w_block(V(2300, 2800, -40), V(16000, 16000, 40), T_JUNGLEGRASS, W, 512, 0, true, 63 & ~16);
    const float TK = 1.50f;   // (how much bigger the track is than it was first laid out)
    track_begin();
    static const float P[][2] = { { 0, 0 }, { 4800, 0 }, { 6800, 700 }, { 7600, 2600 }, { 6900, 4500 }, { 5000, 5300 }, { 3400, 4300 },
                                  { 2000, 5400 }, { -200, 5600 }, { -2300, 4600 }, { -3000, 2600 }, { -2300, 700 } };
    for (int i = 0; i < 12; i++) track_add(V(P[i][0] * TK, P[i][1] * TK, 0), 950);
    track_build(T_ASPHALT, false);
    Ramp(V(2600 * TK, 0, 0), 170, 280, 110, T_HAZARD, 0, W);              // the kickers
    Ramp(V(-1250 * TK, 5100 * TK, 0), 170, 280, 110, T_HAZARD, 205, W);
    race_boost_pad(V(1400 * TK, 0, 0), 0);
    race_boost_pad(V(7250 * TK, 1650 * TK, 0), 68);
    race_boost_pad(V(-2650 * TK, 1650 * TK, 0), -70);
    for (int i = -1; i <= 1; i++) {
        race_item(V(3900 * TK, i * 260.f, 0));
        race_item(V(5950 * TK, 4900 * TK + i * 200.f, 0));
    }
    // the crowd, the flags, the trees
    Grandstand(V(2400 * TK, -1100, 0), 1900, 0, 11);
    Grandstand(V(2400 * TK, 1150, 0), 1500, 180, 12);
    for (int i = 0; i < 10; i++) {
        float x = -200 + i * 550.f;
        Cyl(V(x, -620, 0), 8, 420, 4, T_WHITE, rgb(0.8f, 0.8f, 0.82f), false, -1);
        GBox(V(x + 45, -620, 380), V(45, 2, 30), i % 2 ? rgb(1, 0.3f, 0.3f) : rgb(0.3f, 0.6f, 1));
    }
    TyreStack(V(7400 * TK, -200 * TK, 0));
    TyreStack(V(8300 * TK, 2600 * TK, 0));
    TyreStack(V(5300 * TK, 6000 * TK, 0));
    TyreStack(V(-3800 * TK, 2600 * TK, 0));
    TyreStack(V(-2900 * TK, 5600 * TK, 0));
    rstream R = rs_make(110);
    for (int i = 0; i < 26; i++) {
        vec3 p = V(rs_range(&R, -7000, 14000), rs_range(&R, -3500, 11500), 0);
        if (track_offroad(p) < 1 || (p.y > -1600 && p.y < 1700 && p.x > -500 && p.x < 7200)) continue;
        Palm(p, rs_range(&R, 380, 560));
    }
    // catnip along the racing line (and up over the kickers)
    NipLine(V(500 * TK, 0, 50), V(2300 * TK, 0, 50), 5);
    NipLine(V(2900 * TK, 0, 260), V(3500 * TK, 0, 160), 3);
    NipLine(V(7200 * TK, 1200 * TK, 50), V(7300 * TK, 3600 * TK, 50), 5);
    NipLine(V(4500 * TK, 4900 * TK, 50), V(3400 * TK, 4300 * TK, 50), 3);
    NipLine(V(-500 * TK, 5550 * TK, 50), V(-2000 * TK, 4750 * TK, 50), 4);
    NipLine(V(-2900 * TK, 3200 * TK, 50), V(-2400 * TK, 1000 * TK, 50), 4);
    static const creature_t riders[] = { CR_ALLEYCAT, CR_ALLEYCAT, CR_LOCAL, CR_ALLEYCAT };
    static const int vars[] = { 0, 1, 2, 3 };
    static const col3 paints[] = { { 1, 0.5f, 0.1f }, { 0.55f, 0.3f, 0.85f }, { 0.3f, 0.8f, 0.35f }, { 0.9f, 0.85f, 0.3f } };
    race_setup(5, 4, riders, vars, paints, 0.95f);
    start_ride = RIDE_KART;
    start_race = true;
    return (level_setup_t){ V(-400, 0, 80), 0, MUS_RACE };
}

// ================================================================ 12: Distress Call

const vec3 spot_ch12_shuttle = { 0, 2900, 0 };

static void Dome(vec3 base, float r)
{
    Cyl(base, r, 260, 12, T_STATION, W, true, -1);
    Cyl(vadd(base, V(0, 0, 260)), r, r * 0.6f, 12, T_GLASS, rgb(0.7f, 0.85f, 1), true, r * 0.25f);
    Lamp(vadd(base, V(r + 60, 0, 200)), rgb(1, 0.7f, 0.4f), 700, 12);
}

static void Island(vec3 c, float r)
{
    Cyl(vadd(c, V(0, 0, -350)), r, 350, 12, T_ROCK, rgb(0.6f, 0.55f, 0.6f), true, -1);
    Cyl(vadd(c, V(0, 0, -900)), r * 0.7f, 550, 9, T_ROCK, rgb(0.45f, 0.4f, 0.45f), false, r * 0.2f);
}

static void Walkway(vec3 a, vec3 b)
{
    vec3 d = vsub(b, a);
    vec3 mid = vmul(vadd(a, b), 0.5f);
    Block(vadd(mid, V(0, 0, -15)), V(vlen2d(d) * 0.5f, 150, 15), T_GRATE, W, 256, vec_yaw(d));
    for (int k = 1; k < 4; k++) Lamp(vadd(vlerp(a, b, k / 4.f), V(0, 0, 160)), rgb(1, 0.55f, 0.25f), 500, 0);
}

// ... with the middle of it gone
static void BrokenWalkway(vec3 a, vec3 b, char k1, char k2)
{
    vec3 d = vsub(b, a), n = vnorm2d(d);
    float len = vlen2d(d), stub = (len - 1320) * 0.5f;
    Walkway(a, vmad(a, n, stub));
    Walkway(vmad(b, n, -stub), b);
    vec3 p = vmad(a, n, stub + 450), q = vmad(a, n, stub + 900);
    plat_t two[2] = { { k1, p.x, p.y, 0, 85, .period = 4 }, { k2, q.x, q.y, 0, 85, .period = 4 } };
    COURSE(two, T_GRATE, T_GRATE, T_STATION);
}

static level_setup_t Chapter12(void)
{
    Theme(rgb(0.46f, 0.43f, 0.52f), rgb(0.5f, 0.45f, 0.42f), V(-0.3f, 0.4f, 0.85f), rgb(0.15f, 0.1f, 0.18f), 4000, 14000,
          rgb(0.02f, 0.01f, 0.05f), rgb(0.3f, 0.12f, 0.18f), rgb(0.05f, 0.02f, 0.05f), 450, -600, 1.6f);
    w_sky_body(V(-30000, 50000, 30000), V(9000, 9000, 9000), cmul(rgb(0.9f, 0.5f, 0.35f), 0.7f));
    w_sky_body(V(40000, 30000, 40000), V(4000, 4000, 4000), rgb(0.05f, 0.02f, 0.08f));   // something dark, bending the light
    // the hub, the shuttle pad to the north
    Island(V(0, 0, 0), 1500);
    Island(spot_ch12_shuttle, 900);
    Walkway(V(0, 1400, 0), V(0, 2100, 0));
    Slab(0, 2900, 500, 500, -20, 0, T_PAD, W, 256);
    Block(V(0, 3050, 260), V(320, 160, 160), T_HULL, rgb(0.9f, 0.92f, 0.95f), 256, 90);   // the shuttle
    Block(V(0, 3300, 220), V(140, 100, 100), T_HULL, rgb(0.85f, 0.4f, 0.2f), 256, 90);
    spawn_goal("Shuttle", V(0, 2700, 0), 260, false);
    Dome(V(-700, 400, 0), 350);
    Dome(V(800, -500, 0), 280);
    spawn_checkpoint(V(0, -500, 0), 90, T_STATION);
    // the outlying domes, out along walkways
    static const float isl[7][2] = { { 3900, 0 }, { -3900, 0 }, { 0, -3900 }, { 3100, 3300 }, { -3100, 3300 }, { 2900, -2900 }, { -2900, -2900 } };
    for (int i = 0; i < 7; i++) {
        vec3 c = V(isl[i][0], isl[i][1], 0);
        Island(c, 850);
        vec3 d = vnorm2d(c);
        if (i % 2 == 0 && i < 6) BrokenWalkway(vmul(d, 1400), vsub(c, vmul(d, 800)), i == 2 ? 'b' : 's', 'c');
        else Walkway(vmul(d, 1400), vsub(c, vmul(d, 800)));
        Dome(vadd(c, vmul(yaw_vec(vec_yaw(d) + 90), 350)), 300);
        NipLine(vmul(d, 1700), vsub(c, vmul(d, 1000)), 3);
    }
    // an island between two others: a jump to get there
    Island(V(-1900, 4200, 150), 450);
    Nip(V(-1900, 4200, 250));
    spawn_pickup(PK_FISH, V(-1900, 4250, 220), true);
    // the colonists, waiting by their beacons
    for (int i = 0; i < 7; i++) {
        vec3 c = V(isl[i][0], isl[i][1], 0);
        Citizen(vadd(c, vmul(yaw_vec(vec_yaw(c) - 90), 350)), vec_yaw(c) + 180, i + 1, i % 2 ? CR_LOCAL : CR_VILLAGER, i);
    }
    Citizen(V(-1300, -600, 0), 0, 8, CR_LOCAL, 4);
    // the mites have got to them first: no beaming anyone up till they're seen off
    static const char *const mites[7] = { "bbs", "bsb|b", "oo|b", "bb|Bb", "ss|o", "bbo", "s|Bs" };
    for (int i = 0; i < 7; i++) {
        char id[4] = { 'M', '1' + i, 0 }, cid[4] = { 'C', '1' + i, 0 };
        ambush_add(id, V(isl[i][0], isl[i][1], 0), 640, mites[i], true);
        for (int k = 0; k < MAX_GOALS; k++) if (goals[k].alive && !strcmp(goals[k].id, cid)) goals[k].active = false;
    }
    ambush_add("Queen", V(0, 2460, 0), 420, "bsb|Bsb", false);
    // the reactor (south): sparking cables, venting steam
    spawn_hazard(HZ_SPARKS, V(-300, -3600, 30), V(600, 0, 0), 2.4f, 0);
    spawn_hazard(HZ_STEAM, V(400, -4200, 0), V(0, 0, 400), 3, 0.5f);
    CYL(V(0, -4300, 0), 260, 500, 10, T_COMPUTER);
    GBox(V(0, -4300, 520), V(150, 150, 10), rgb(1, 0.5f, 0.2f));
    spawn_hazard(HZ_SPARKS, V(3500, 2800, 30), V(0, 600, 0), 2, 0.2f);
    // space mites
    for (int i = 0; i < 5; i++) {
        vec3 c = V(isl[i][0], isl[i][1], 0);
        enemy_t *e = Foe(EN_BOGBLOB, vadd(c, V(250, 250, 0)), 1, 600);
        if (e) e->rig.tint = rgb(0.7f, 0.5f, 1);
    }
    spawn_buddy(CR_LEO, V(300, -1200, 120), -170);
    NipRing(V(0, 0, 40), 900, 10, 0.3f);
    return (level_setup_t){ V(0, -1100, 60), 90, MUS_EMERGENCY };
}

// ================================================================ 13: Monster Truck Mayhem

static level_setup_t Chapter13(void)
{
    Theme(rgb(0.62f, 0.54f, 0.47f), rgb(0.6f, 0.5f, 0.4f), V(0.3f, -0.4f, 0.85f), rgb(0.55f, 0.4f, 0.3f), 5000, 16000,
          rgb(0.2f, 0.12f, 0.18f), rgb(0.9f, 0.55f, 0.35f), rgb(0.4f, 0.25f, 0.15f), 120, -400, 2.4f);
    w_sky_body(V(-50000, 20000, 35000), V(12000, 12000, 12000), cmul(rgb(0.7f, 0.55f, 0.45f), 0.7f));
    Slab(0, 0, 5200, 5200, -100, 0, T_DIRT, W, 512);
    // the walls of junk, and the stands beyond
    for (int s = -1; s <= 1; s += 2) {
        SLAB(0, s * 5100.f, 5200, 120, 0, 500, T_RUST);
        SLAB(s * 5100.f, 0, 120, 5200, 0, 500, T_RUST);
        Grandstand(V(0, s * 5600.f, 0), 4500, s > 0 ? 180 : 0, 130 + s);
    }
    // the pyramid in the middle, ramps up its sides
    SLAB(0, 0, 650, 650, 0, 260, T_RUST);
    for (int i = 0; i < 4; i++) {
        float yaw = i * 90.f;
        vec3 d = yaw_vec(yaw);
        Ramp(vmad(V(0, 0, 0), d, -1050), 400, 300, 260, T_RUST, yaw, W);
    }
    Nip(V(0, 0, 330));
    NipRing(V(0, 0, 320), 400, 6, 0);
    // kickers, mounds
    static const float kick[][3] = { { 2600, -2600, 45 }, { -2600, 2600, 225 }, { 2700, 2400, 135 }, { -2700, -2400, -45 }, { 0, -3600, 0 }, { 0, 3600, 180 } };
    for (int i = 0; i < 6; i++) {
        Ramp(V(kick[i][0], kick[i][1], 0), 220, 260, 190, T_HAZARD, kick[i][2], W);
        vec3 d = yaw_vec(kick[i][2]);
        NipLine(vadd(vmad(V(kick[i][0], kick[i][1], 0), d, 500), V(0, 0, 420)), vadd(vmad(V(kick[i][0], kick[i][1], 0), d, 1100), V(0, 0, 300)), 3);
    }
    Cyl(V(-3300, 0, 0), 700, 160, 10, T_DIRT, W, true, 350);
    Cyl(V(3300, 0, 0), 700, 160, 10, T_DIRT, W, true, 350);
    // the junk to crush
    rstream R = rs_make(13);
    int n = 0;
    for (int i = 0; i < 200 && n < 24; i++) {
        vec3 p = V(rs_range(&R, -4500, 4500), rs_range(&R, -4500, 4500), 0);
        if (vlen2d(p) < 1500 || (fabsf(p.x) > 2600 && fabsf(p.x) < 4000 && fabsf(p.y) < 800)) continue;
        bool near = false;
        for (int k = 0; k < 6; k++) near |= vdist2d(p, V(kick[k][0], kick[k][1], 0)) < 700;
        if (near || vdist2d(p, V(-4000, 0, 0)) < 900) continue;
        spawn_junk(p, rs_range(&R, 0, 360), n++);
    }
    for (int i = 0; i < 6; i++) {
        enemy_t *e = Foe(i < 4 ? EN_ROBOT : EN_GUNNER, V(i % 2 ? 2000 : -2000, i < 2 ? 2000 : i < 4 ? -2000 : 0, 0), BRUTE_ROBOT, 0);
        if (e) { e->aggro = 2500; e->rig.tint = rgb(1, 0.7f, 0.5f); }
    }
    for (int i = 0; i < 6; i++) spawn_pickup(PK_AMMO, V(cosf(i * 1.05f) * 3800, sinf(i * 1.05f) * 3800, 60), true);
    // floodlights
    for (int x = -1; x <= 1; x += 2)
        for (int y = -1; y <= 1; y += 2) {
            CYL(V(x * 4900.f, y * 4900.f, 0), 60, 1400, 6, T_RUST);
            GBox(V(x * 4900.f, y * 4900.f, 1420), V(120, 120, 40), rgb(1, 0.95f, 0.8f));
            Lamp(V(x * 4300.f, y * 4300.f, 1200), rgb(1, 0.9f, 0.75f), 3500, 0);
        }
    spawn_checkpoint(V(-4300, 0, 0), 0, T_RUST);
    start_ride = RIDE_TRUCK;
    return (level_setup_t){ V(-4000, 0, 120), 0, MUS_TRUCK };
}

// ================================================================ 14: Bazooka Bay

const vec3 spot_ch14_ship = { 0, 4300, 250 };

static level_setup_t Chapter14(void)
{
    Theme(rgb(0.52f, 0.48f, 0.56f), rgb(0.6f, 0.42f, 0.3f), V(-0.6f, 0.2f, 0.5f), rgb(0.35f, 0.3f, 0.42f), 4000, 14000,
          rgb(0.1f, 0.08f, 0.2f), rgb(0.95f, 0.5f, 0.35f), rgb(0.2f, 0.15f, 0.25f), 150, -60, 2.4f);
    w_sky_body(V(-60000, 10000, 9000), V(9000, 9000, 9000), cmul(rgb(1, 0.6f, 0.3f), 0.9f));   // the setting sun
    w_block(V(0, 0, -81), V(22000, 22000, 1), T_WATER, W, 512, 0, false, 63 & ~16);
    // the quay, warehouses along its back
    Slab(0, -1585, 4600, 685, -300, 0, T_TILE, rgb(0.75f, 0.7f, 0.65f), 256);   // (back to the warehouses: no slot to fall down)
    for (int i = 0; i < 5; i++) {
        float x = -3400 + i * 1500.f;
        if (i == 0) continue;
        Slab(x, -2700, 550, 450, -300, 600 + (i % 2) * 200.f, T_BRICK, W, 256);
        Slab(x, -2700, 600, 500, 600 + (i % 2) * 200.f, 650 + (i % 2) * 200.f, T_PLANKS, rgb(0.5f, 0.35f, 0.3f), 256);
        Lamp(V(x, -2100, 380), rgb(1, 0.7f, 0.35f), 700, 12);
    }
    // the arms locker: a hut at the west end, open to the east
    SLAB(-3700, -1500, 500, 30, 0, 450, T_BRICK);
    SLAB(-3700, -950, 500, 30, 0, 450, T_BRICK);
    SLAB(-4180, -1225, 30, 300, 0, 450, T_BRICK);
    SLAB(-3700, -1225, 520, 320, 450, 490, T_PLANKS);
    SLAB(-3900, -1225, 120, 200, 0, 60, T_CRATE);
    spawn_pickup(PK_BAZOOKA, V(-3900, -1225, 130), true);
    Lamp(V(-3700, -1225, 400), rgb(1, 0.85f, 0.5f), 600, 10);
    // three piers out over the water
    for (int i = -1; i <= 1; i++) {
        float x = i * 2500.f;
        Slab(x, 300, 260, 1600, -250, 0, T_PLANKS, W, 256);
        Slab(x, 1950, 600, 300, -250, 0, T_PLANKS, W, 256);
        for (int k = 0; k < 6; k++) Cyl(V(x + (k % 2 ? 280 : -280), -800 + k * 550.f, -400), 30, 420, 6, T_BARK, W, true, -1);
        Lamp(V(x, 1900, 300), rgb(1, 0.75f, 0.4f), 900, 12);
        SLAB(x + 300, 2050, 90, 90, 0, 160, T_CRATE);
        NipLine(V(x, -700, 40), V(x, 1500, 40), 5);
    }
    // the cannons along the quay and the pier ends
    static const float guns[6][2] = { { -1300, -1100 }, { 1300, -1100 }, { -2500, 2050 }, { -350, 1800 }, { 2500, 2050 }, { 3800, -1700 } };
    for (int i = 0; i < 6; i++) Foe(EN_TURRET, V(guns[i][0], guns[i][1], 0), 0, 0);
    // (three more up on the warehouse roofs)
    Foe(EN_TURRET, V(-400, -2275, 650), 0, 0);
    Foe(EN_TURRET, V(1100, -2275, 850), 0, 0);
    Foe(EN_TURRET, V(2600, -2275, 650), 0, 0);
    for (int i = 0; i < 3; i++) {
        enemy_t *e = Foe(EN_GUNNER, V((i - 1) * 2500.f, 1700, 0), BRUTE_PIRATE, 1500);
        if (e) e->aggro = 1500;
    }
    ambush_add("Bosun", V(0, 4300, 250), 440, "ddg|Dgd", false);
    for (int i = 0; i < 6; i++) {
        enemy_t *e = Foe(EN_PIRATEDOG, V(-2200 + i * 900.f, -1600 + (i % 2) * 300.f, 0), i, 1200);
        if (e) e->aggro = 1300;
    }
    for (int i = 0; i < 5; i++) spawn_pickup(PK_AMMO, V(-2600 + i * 1300.f, -1950, 60), true);
    spawn_pickup(PK_AMMO, V(2500, 2000, 60), true);
    spawn_pickup(PK_AMMO, V(0, 2000, 60), true);
    spawn_pickup(PK_AMMO, V(4000, -1950, 60), true);
    spawn_pickup(PK_AMMO, V(-2500, 2000, 60), true);
    spawn_pickup(PK_FISH, V(0, -1200, 60), true);
    // the flagship, moored off the middle pier, a gangway up to her deck
    col3 hull = rgb(0.45f, 0.25f, 0.18f);
    Slab(0, 4300, 1700, 480, -300, 250, T_PLANKS, hull, 256);
    Slab(-1450, 4300, 300, 420, 250, 600, T_PLANKS, hull, 256);    // the stern castle
    Slab(1600, 4300, 200, 300, 250, 420, T_PLANKS, hull, 256);
    Ramp(V(0, 2550, 0), 500, 130, 250, T_PLANKS, 90, W);
    Slab(0, 3450, 130, 400, 230, 250, T_PLANKS, W, 256);
    for (int k = -1; k <= 1; k++) {
        CYL(V(k * 700.f, 4300, 250), 25, 1500, 6, T_BARK);
        Deco(V(k * 700.f, 4300, 1050), V(8, 350, 380), T_WHITE, rgb(0.92f, 0.9f, 0.85f), 256, 0);
    }
    Deco(V(0, 4300, 1820), V(4, 120, 70), T_WHITE, rgb(0.08f, 0.08f, 0.08f), 256, 0);   // the jolly roger
    // her engines, glowing at the stern: the turrets that guard them are what has to go
    for (int s = -1; s <= 1; s++) {
        Cyl(V(-1850, 4300 + s * 280.f, -50), 150, 280, 10, T_HULL, rgb(0.4f, 0.4f, 0.45f), true, -1);
        GBox(V(-1860, 4300 + s * 280.f, 90), V(4, 110, 110), rgb(1, 0.45f, 0.2f));
        Foe(EN_TURRET, V(-1230, 4300 + s * 300.f, 600), 1, 0);   // (at its edge, where a rocket from the deck can reach them)
    }
    npc_t *cap = spawn_npc(CR_CAPTAIN, 0, V(600, 4300, 250), -90, "Captain", false, false);
    (void)cap;
    Lamp(V(0, 4300, 600), rgb(1, 0.6f, 0.3f), 1600, 14);
    // the starfighter's pad, east end of the quay
    Slab(4200, -1500, 400, 400, -20, 0, T_PAD, W, 256);
    Block(V(4200, -1500, 120), V(260, 80, 60), T_HULL, rgb(0.85f, 0.2f, 0.15f), 256, 0);
    Block(V(4150, -1500, 110), V(80, 240, 12), T_HULL, rgb(0.85f, 0.2f, 0.15f), 256, 0);
    spawn_goal("Fighter", V(4200, -1500, 0), 300, false);
    spawn_checkpoint(V(-2600, -1300, 0), 0, T_PLANKS);
    spawn_checkpoint(V(0, 1700, 0), 90, T_PLANKS);
    spawn_checkpoint(V(2300, -1350, 0), 0, T_PLANKS);
    spawn_checkpoint(V(0, 3500, 250), 90, T_PLANKS);
    spawn_buddy(CR_LEO, V(-2900, -1900, 120), -170);
    return (level_setup_t){ V(-3100, -1600, 60), 180, MUS_PIRATES };
}

// ================================================================ 15: Rocket Run

// (right round the nebula: a great weaving ring of it, climbing and diving)
static vec3 run_path(int i)
{
    float a = i * 0.094f, r = 24000 + sinf(i * 0.55f) * 2300;
    return V(cosf(a) * r, sinf(a) * r, 1600 + sinf(i * 0.37f) * 1900);
}

static level_setup_t Chapter15(void)
{
    Theme(rgb(0.58f, 0.52f, 0.62f), rgb(0.5f, 0.42f, 0.45f), V(0.2f, 0.6f, 0.7f), rgb(0.25f, 0.1f, 0.2f), 6000, 16000,
          rgb(0.08f, 0.03f, 0.12f), rgb(0.45f, 0.2f, 0.35f), rgb(0.1f, 0.2f, 0.25f), 600, -1e6f, 0);
    w_sky_body(V(30000, 60000, 10000), V(15000, 15000, 15000), cmul(rgb(0.95f, 0.5f, 0.6f), 0.5f));
    w_sky_body(V(90000, -20000, 30000), V(6000, 6000, 6000), cmul(rgb(0.4f, 0.9f, 0.9f), 0.5f));
    const int N = 60;
    for (int i = 0; i < N; i++) {
        vec3 p = run_path(i), q = run_path(i + 1);
        vec3 d = vsub(q, p);
        ring_add(p, vec_yaw(d), vec_pitch(d), 420 - i * 2.2f);   // (tighter and tighter)
        if (i > 12 && i % 3 == 0) ring_sway(vmul(i % 2 ? V(0, 0, 1) : yaw_vec(vec_yaw(d) + 90), 420), 3.2f);
        if (i % 2) Nip(p);
    }
    // the belt: rocks round the first stretch, that turn up again ahead as they're left behind
    vec3 avoid[10];
    for (int i = 0; i < 10; i++) avoid[i] = run_path(i - 1);
    for (int k = 0; k < 4; k++) asteroid_field(run_path(1 + k * 2), V(3400, 3400, 2600), 19, 110, 430, 15 + k, avoid, 10, 620);
    space_belt();
    // a derelict station to thread: a hoop of girders round ring 12
    vec3 g = run_path(12);
    for (int k = 0; k < 8; k++) {
        float a = 2 * PI * k / 8;
        Block(vadd(g, V(0, cosf(a) * 900, sinf(a) * 900)), V(60, 300, 60), T_STATION, W, 256, 0);
    }
    for (int i = 0; i < 10; i++) spawn_pickup(PK_AMMO, vadd(run_path(3 + i * 6), V(0, 0, 220)), true);
    space_bounds(V(0, 0, 1600), 36000);
    start_ride = RIDE_ROCKET;
    vec3 s = run_path(-1);
    return (level_setup_t){ s, vec_yaw(vsub(run_path(0), s)), MUS_ROCKET };
}

// ================================================================ 16: Event Horizon

const vec3 spot_ch16_rocket = { 0, -2300, 0 };

static void Debris(float x, float y, float hx, float hy, float z, tex_id t, float yaw)
{
    Block(V(x, y, z - 40), V(hx, hy, 40), t, rgb(0.8f, 0.75f, 0.85f), 256, yaw);
    GBoxR(V(x, y, z + 2), V(hx + 2, 6, 2), 0, yaw, 0, rgb(0.6f, 0.3f, 0.9f));
}

static level_setup_t Chapter16(void)
{
    Theme(rgb(0.42f, 0.36f, 0.52f), rgb(0.55f, 0.42f, 0.65f), V(0, -0.7f, 0.7f), rgb(0.06f, 0.02f, 0.1f), 4000, 13000,
          rgb(0.02f, 0, 0.05f), rgb(0.2f, 0.08f, 0.3f), rgb(0.05f, 0, 0.08f), 550, -1600, 1.4f);
    singularity_set(V(0, 7600, 900), 5400, 330, 1000);
    // the landing platform, the rocket parked on it
    Slab(0, -2300, 900, 700, -120, 0, T_STATION, W, 256);
    Block(V(-200, -2500, 150), V(260, 60, 60), T_HULL, rgb(0.92f, 0.92f, 0.95f), 256, 0);
    Block(V(-250, -2500, 140), V(90, 200, 10), T_HULL, rgb(0.92f, 0.92f, 0.95f), 256, 0);
    spawn_goal("Rocket", V(200, -2200, 0), 260, false);
    spawn_checkpoint(V(300, -2000, 0), 90, T_STATION);
    Lamp(V(0, -2300, 400), rgb(0.7f, 0.6f, 1), 1200, 12);
    // a hub of wreckage, three ways out from it
    Slab(0, 0, 700, 600, -120, 0, T_HULL, rgb(0.75f, 0.7f, 0.8f), 256);
    Debris(0, -1250, 200, 180, 0, T_RUST, 0);
    spawn_checkpoint(V(0, 0, 0), 90, T_HULL);
    spawn_hazard(HZ_GRAVITY, V(0, 0, 200), V(500, 0, 0), 1, 0);
    // west: stepping stones, rising
    static const float wst[][4] = { { -1300, 200, 0 }, { -2100, 600, 120 }, { -2900, 400, 260 }, { -3700, 900, 380 }, { -4500, 1500, 500 } };
    for (int i = 0; i < 5; i++) Debris(wst[i][0], wst[i][1], i == 4 ? 400 : 260, i == 4 ? 400 : 220, wst[i][2], i % 2 ? T_RUST : T_HULL, i * 20.f);
    spawn_pickup(PK_CORE, V(-4500, 1500, 600), true);
    NipLine(V(-1300, 200, 80), V(-3700, 900, 460), 6);
    spawn_hazard(HZ_RIFT, V(-2500, 900, 300), V(0, -900, 0), 4, 0);
    // east: a platform that drifts back and forth, and sweeping rifts
    Debris(1400, 100, 280, 280, 0, T_STATION, 0);
    spawn_mover(V(2300, 400, 0), V(220, 220, 20), T_HULL, W, MV_LINEAR, V(1300, 500, 150), 5, 0, true);
    Debris(4100, 1100, 300, 300, 150, T_RUST, 30);
    Debris(4600, 1700, 400, 350, 280, T_HULL, 10);
    spawn_pickup(PK_CORE, V(4600, 1700, 380), true);
    spawn_hazard(HZ_RIFT, V(4100, 700, 250), V(0, 900, 100), 3.2f, 0.5f);
    NipLine(V(1400, 100, 80), V(4100, 1100, 260), 5);
    spawn_checkpoint(V(4100, 1100, 150), 0, T_RUST);
    // north: toward the singularity itself, under its pull
    Debris(200, 1500, 260, 260, 100, T_RUST, 0);
    Debris(-300, 2400, 240, 240, 220, T_HULL, 25);
    spawn_mover(V(300, 3200, 320), V(200, 200, 20), T_STATION, W, MV_BOB, V(0, 0, 160), 3, 0, true);
    Debris(0, 4000, 450, 320, 500, T_STATION, 0);
    spawn_pickup(PK_CORE, V(0, 4050, 600), true);
    spawn_hazard(HZ_GRAVITY, V(0, 3200, 500), V(600, 0, 0), 1, 0);
    NipLine(V(200, 1500, 180), V(0, 3900, 580), 6);
    spawn_checkpoint(V(-300, 2400, 220), 90, T_HULL);
    // south-east: the long way round, over nothing
    static const plat_t se[] = {
        { 's', 1650, -2400, 60, 80 }, { 'c', 2450, -2600, 180, 95 }, { 'o', 3350, -2400, 260, 115, 380, 0, 0, 5.4f },
        { 's', 4350, -2500, 380, 80 }, { 'b', 5150, -2300, 520, 115, .period = 4 }, { 'B', 5950, -2600, 640, 115, .period = 4 }, { 's', 6900, -2400, 740, 300 },
    };
    COURSE(se, T_HULL, T_RUST, T_STATION);
    spawn_pickup(PK_CORE, V(7000, -2400, 850), true);
    spawn_hazard(HZ_RIFT, V(4350, -2900, 460), V(0, 800, 0), 2.6f, 0);
    spawn_hazard(HZ_RIFT, V(2450, -2200, 260), V(0, -800, 0), 2.8f, 0.4f);
    spawn_teleporter("SE", V(6800, -2200, 740), 180, rgb(0.6f, 0.4f, 1));
    spawn_teleporter("SE", V(700, -1800, 0), -135, rgb(0.6f, 0.4f, 1));
    // south-west: a whole broken ship, and what lives in it now
    static const plat_t sw[] = {
        { 's', -1700, -2500, 80, 80 }, { 'm', -2500, -2700, 160, 115, 0, 0, 260, 4.4f }, { 's', -3350, -2500, 320, 80 }, { 'c', -4150, -2700, 380, 95 },
    };
    COURSE(sw, T_HULL, T_RUST, T_STATION);
    CYL(V(-5600, -2600, 220), 850, 200, 14, T_HULL);
    spawn_checkpoint(V(-4900, -2600, 420), 180, T_HULL);
    ambush_add("Wreck", V(-5680, -2600, 420), 620, "www|wwoo|Wwo", true);
    spawn_teleporter("SW", V(-6200, -2200, 420), -45, rgb(0.6f, 0.4f, 1));
    spawn_teleporter("SW", V(-700, -1800, 0), -45, rgb(0.6f, 0.4f, 1));
    // the wreckage of swallowed ships, turning slowly further out
    rstream R = rs_make(16);
    for (int i = 0; i < 30; i++) {
        float a = rs_range(&R, 0, 2 * PI), d = rs_range(&R, 6500, 11000);
        vec3 p = vadd(V(0, 7600, 900), V(cosf(a) * d, sinf(a) * d * 0.6f, rs_range(&R, -1500, 2500)));
        Deco(p, V(rs_range(&R, 100, 400), rs_range(&R, 60, 200), rs_range(&R, 40, 120)), i % 2 ? T_HULL : T_RUST, rgb(0.6f, 0.55f, 0.7f), 256, rs_range(&R, 0, 360));
    }
    for (int i = 0; i < 5; i++) {
        static const float at[5][3] = { { -2100, 600, 120 }, { -3700, 900, 380 }, { 1400, 100, 0 }, { 4600, 1700, 280 }, { -300, 2400, 220 } };
        enemy_t *e = Foe(EN_WRAITH, V(at[i][0], at[i][1], at[i][2]), i, 600);
        if (e) e->rig.tint = rgb(0.6f, 0.35f, 1.2f);
    }
    spawn_buddy(CR_LEO, V(400, -2000, 120), -170);
    spawn_buddy(CR_FLUFF, V(-300, -2000, 60), 170);
    return (level_setup_t){ V(0, -1900, 60), 90, MUS_SINGULARITY };
}

// ================================================================ 17: the Comet Cup

static level_setup_t Chapter17(void)
{
    Theme(rgb(0.72f, 0.76f, 0.86f), rgb(0.5f, 0.55f, 0.62f), V(-0.2f, 0.5f, 0.8f), rgb(0.6f, 0.7f, 0.85f), 5000, 24000,
          rgb(0.05f, 0.08f, 0.2f), rgb(0.5f, 0.6f, 0.8f), rgb(0.7f, 0.8f, 0.9f), 350, -400, 2.2f);
    w_sky_body(V(-30000, -40000, 30000), V(8000, 8000, 8000), cmul(rgb(1, 0.95f, 0.8f), 0.9f));   // the sun, far off
    w_block(V(1500, 1500, -40), V(15000, 15000, 40), T_ICE, W, 512, 0, true, 63 & ~16);
    const float TK = 1.40f;   // (how much bigger the track is than it was first laid out)
    track_begin();
    static const float P[][3] = { { 0, 0, 0 }, { 4500, 0, 0 }, { 6500, 1500, 0 }, { 6500, 3500, 0 }, { 5000, 4800, 0 }, { 3000, 4100, 0 },
                                  { 1900, 2800, 150 }, { 1250, 1500, 300 }, { 950, 500, 300 }, { 650, -900, 300 }, { 50, -2200, 150 },
                                  { -1500, -2800, 0 }, { -3200, -2000, 0 }, { -3500, 0, 0 }, { -2000, 900, 0 } };
    for (int i = 0; i < 15; i++) track_add(V(P[i][0] * TK, P[i][1] * TK, P[i][2]), 950);
    track_build(T_ASPHALT, false);
    Ramp(V(-3350 * TK, -1000 * TK, 0), 170, 280, 120, T_HAZARD, 100, W);
    Ramp(V(5500 * TK, 4450 * TK, 0), 170, 280, 110, T_HAZARD, 155, W);
    race_boost_pad(V(2400 * TK, 0, 0), 0);
    race_boost_pad(V(6500 * TK, 2500 * TK, 0), 90);
    race_boost_pad(V(-2400 * TK, -2400 * TK, 0), 155);
    for (int i = -1; i <= 1; i++) {
        race_item(V(3600 * TK, i * 260.f, 0));
        race_item(V(-3400 * TK, -1000 * TK + i * 260.f, 0));
    }
    // ice spires and frozen comet rock
    rstream R = rs_make(170);
    for (int i = 0; i < 30; i++) {
        vec3 p = V(rs_range(&R, -8000, 12500), rs_range(&R, -7000, 10500), 0);
        if (track_offroad(p) < 1) continue;
        float h = rs_range(&R, 300, 1100);
        Cyl(p, rs_range(&R, 120, 300), h, 6, T_ICE, rgb(0.8f, 0.9f, 1), true, 10);
    }
    for (int i = 0; i < 6; i++) GBoxR(V(-20000 + i * 9000.f, 30000, 9000 + i * 1500.f), V(9000, 300, 120), 0, 15, 8, rgb(0.4f, 0.6f, 0.9f));   // the tail
    Grandstand(V(2200 * TK, -1100, 0), 1700, 0, 17);
    Grandstand(V(5000 * TK, -1100, 0), 700, 0, 18);
    TyreStack(V(7200 * TK, 1200 * TK, 0));
    TyreStack(V(-4200 * TK, -1200 * TK, 0));
    NipLine(V(500 * TK, 0, 50), V(2000 * TK, 0, 50), 4);
    NipLine(V(1600 * TK, 2200 * TK, 280), V(800 * TK, -300 * TK, 360), 5);
    NipLine(V(6500 * TK, 1700 * TK, 50), V(6500 * TK, 3300 * TK, 50), 4);
    NipLine(V(-1800 * TK, -2700 * TK, 50), V(-3300 * TK, -1500 * TK, 50), 4);
    static const creature_t riders[] = { CR_MEATBALL, CR_ALLEYCAT, CR_ALLEYCAT, CR_ROBOT };
    static const int vars[] = { 0, 0, 3, 0 };
    static const col3 paints[] = { { 0.8f, 0.6f, 0.4f }, { 1, 0.5f, 0.1f }, { 0.75f, 0.75f, 0.8f }, { 0.6f, 0.3f, 1 } };
    race_setup(4, 4, riders, vars, paints, 0.96f);
    start_ride = RIDE_KART;
    start_race = true;
    return (level_setup_t){ V(-400, 0, 80), 0, MUS_RACE };
}

// ================================================================ 18: Emergency on Nebula Nine

const vec3 spot_ch18_evac = { 0, 0, 0 };

static level_setup_t Chapter18(void)
{
    Theme(rgb(0.56f, 0.46f, 0.46f), rgb(0.62f, 0.42f, 0.32f), V(0.4f, 0.3f, 0.6f), rgb(0.42f, 0.22f, 0.18f), 4000, 13000,
          rgb(0.12f, 0.03f, 0.06f), rgb(0.8f, 0.35f, 0.2f), rgb(0.3f, 0.1f, 0.08f), 200, -500, 2.4f);
    w_sky_body(V(30000, 50000, 25000), V(14000, 14000, 14000), rgb(0.04f, 0.01f, 0.06f));   // the singularity, close now
    w_sky_body(V(30000, 50000, 25000), V(17000, 17000, 17000), cmul(rgb(0.9f, 0.4f, 0.8f), 0.3f));
    Slab(0, 0, 6200, 6200, -100, 0, T_ASPHALT, W, 512);
    // city blocks on a grid of streets; some of them have come down
    rstream R = rs_make(18);
    static const tex_id walls[3] = { T_STUCCO, T_BRICK, T_GLASS };
    for (int i = -2; i <= 2; i++)
        for (int j = -2; j <= 2; j++) {
            if (i == 0 && j == 0) continue;
            float cx = i * 2400.f, cy = j * 2400.f;
            if ((i + j * 3) % 4 == 0 && abs(i) + abs(j) > 1) {
                // a fallen tower: rubble with a ramp up it
                SLAB(cx, cy, 600, 600, 0, 180, T_ROCK);
                Ramp(V(cx - 1000, cy, 0), 400, 300, 180, T_ROCK, 0, W);
                Nip(V(cx, cy, 260));
                continue;
            }
            float h = rs_range(&R, 600, 1800);
            Slab(cx, cy, 750, 750, 0, h, walls[(i + j + 4) % 3], rgb(0.85f, 0.8f, 0.8f), 384);
            GBox(V(cx, cy, h + 4), V(760, 760, 3), rgb(1, 0.4f, 0.2f));
        }
    // the edges of the world: the city ends in cliffs
    for (int s = -1; s <= 1; s += 2) {
        Wall(V(0, s * 6200.f, 300), V(6200, 30, 300), 0);
        Wall(V(s * 6200.f, 0, 300), V(30, 6200, 300), 0);
    }
    // the evacuation rocket in the plaza
    CYL(V(0, 0, 0), 520, 40, 16, T_PAD);
    Cyl(V(400, 400, 40), 160, 1300, 10, T_HULL, rgb(0.92f, 0.92f, 0.95f), true, -1);
    Cyl(V(400, 400, 1340), 160, 380, 10, T_HULL, rgb(0.9f, 0.25f, 0.15f), true, 10);
    for (int k = 0; k < 3; k++) Block(vadd(V(400, 400, 160), vmul(yaw_vec(k * 120.f), 190)), V(70, 12, 160), T_HULL, rgb(0.9f, 0.25f, 0.15f), 256, k * 120.f);
    spawn_goal("Evac", V(-150, -150, 40), 380, true);
    Lamp(V(0, 0, 500), rgb(0.5f, 1, 0.8f), 1800, 20);
    // the citizens, out at the corners of the streets
    static const float cit[12][2] = { { 3600, -1200 }, { -3600, 1200 }, { -1200, -3600 }, { -1200, 4800 }, { 1200, -4800 }, { 4800, 1200 }, { -4800, -1200 }, { 3600, 3600 }, { -3600, 3600 },
                                     { 3600, -3600 }, { -3600, -3600 }, { 0, 3600 } };
    for (int i = 0; i < 12; i++) Citizen(V(cit[i][0], cit[i][1], 0), frange(0, 360), i + 1, i % 3 == 0 ? CR_VILLAGER : CR_LOCAL, i);
    for (int i = 0; i < 7; i++) {
        enemy_t *e = i < 3 ? Foe(EN_ROBOT, V(i * 2400.f - 2400, 1200, 0), i, 0) : Foe(i % 2 ? EN_GUNNER : EN_ROBOT, V(i % 4 < 2 ? 3600 : -3600, i < 5 ? 2400 : -2400, 0), BRUTE_ROBOT, 0);
        if (e) e->aggro = 1800;
    }
    for (float x = -4800; x <= 4800; x += 2400)
        for (float y = -4800; y <= 4800; y += 4800) Lamp(V(x + 1200, y, 500), rgb(1, 0.7f, 0.4f), 1400, 12);
    for (int i = 0; i < 4; i++) spawn_pickup(PK_FISH, V(i % 2 ? 1200 : -1200, i < 2 ? 1200 : -1200, 60), true);
    spawn_checkpoint(V(0, -700, 40), 90, T_PAD);
    start_ride = RIDE_TRUCK;
    return (level_setup_t){ V(0, -900, 160), 90, MUS_EMERGENCY };
}

// ================================================================ 19: the Dog Star Armada

static level_setup_t Chapter19(void)
{
    Theme(rgb(0.58f, 0.56f, 0.62f), rgb(0.7f, 0.6f, 0.5f), V(0.5f, 0.3f, 0.6f), rgb(0.08f, 0.05f, 0.12f), 6000, 16000,
          rgb(0.02f, 0.02f, 0.06f), rgb(0.3f, 0.15f, 0.2f), rgb(0.05f, 0.05f, 0.12f), 650, -1e6f, 0);
    w_sky_body(V(60000, 20000, 15000), V(12000, 12000, 12000), rgb(1, 0.95f, 0.75f));   // the Dog Star
    w_sky_body(V(-50000, -40000, -10000), V(9000, 9000, 9000), cmul(rgb(0.4f, 0.5f, 0.9f), 0.6f));
    // the wrecks of the blockade, to fly round and under
    rstream R = rs_make(19);
    for (int i = 0; i < 9; i++) {
        vec3 p = V(rs_range(&R, -6000, 7000), rs_range(&R, -6000, 6000), rs_range(&R, 0, 3500));
        float yaw = rs_range(&R, 0, 360);
        Block(p, V(900, 200, 150), T_HULL, rgb(0.5f, 0.25f, 0.2f), 256, yaw);
        Block(vadd(p, V(0, 0, 220)), V(300, 140, 80), T_RUST, W, 256, yaw);
        GBoxR(vadd(p, V(0, 0, 160)), V(910, 4, 4), 0, yaw, 0, rgb(1, 0.4f, 0.2f));
    }
    static const vec3 none[1] = { { -6000, 0, 1500 } };
    asteroid_field(V(0, 0, 1500), V(9000, 9000, 4000), 35, 150, 450, 190, none, 1, 1500);
    for (int i = 0; i < 8; i++) spawn_pickup(PK_AMMO, V(rs_range(&R, -5000, 5000), rs_range(&R, -5000, 5000), rs_range(&R, 500, 3000)), true);
    for (int i = 0; i < 12; i++) Nip(V(-5000 + i * 800.f, sinf(i) * 1500, 1500 + cosf(i) * 600));
    space_bounds(V(0, 0, 1500), 11000);
    start_ride = RIDE_ROCKET;
    return (level_setup_t){ V(-7000, 0, 1500), 0, MUS_ROCKET };
}

// ================================================================ 20: the Professor's Redemption

const vec3 spot_ch20_prof = { 0, 300, 0 };

static void Room(float x, float y, float hx, float hy, int doors)
{
    // a room: floor, ceiling, walls with a 600-wide doorway on each side in doors (1 N, 2 S, 4 E, 8 W)
    SLAB(x, y, hx, hy, -60, 0, T_STATION);
    SLAB(x, y, hx + 30, hy + 30, 600, 640, T_STATION);
    for (int s = 0; s < 4; s++) {
        bool ns = s < 2;
        float sign = s % 2 ? -1 : 1;
        int bit = 1 << s;
        float cx = ns ? x : x + sign * hx, cy = ns ? y + sign * hy : y;
        float len = ns ? hx : hy;
        if (!(doors & bit)) {
            if (ns) StationWall(cx, cy, hx + 30, 30, 600);
            else StationWall(cx, cy, 30, hy + 30, 600);
        } else {
            float piece = (len - 300) * 0.5f;
            for (int k = -1; k <= 1; k += 2) {
                float off = k * (300 + piece);
                if (ns) StationWall(cx + off, cy, piece + 15, 30, 600);
                else StationWall(cx, cy + off, 30, piece + 15, 600);
            }
            if (ns) SLAB(cx, cy, 300, 30, 420, 600, T_CIRCUIT);
            else SLAB(cx, cy, 30, 300, 420, 600, T_CIRCUIT);
        }
    }
    Lamp(V(x, y, 520), rgb(0.6f, 0.55f, 0.9f), maxf(hx, hy) * 1.4f, 10);
}

static void Corridor(float x, float y, float hx, float hy)
{
    SLAB(x, y, hx, hy, -60, 0, T_STATION);
    SLAB(x, y, hx, hy, 600, 640, T_STATION);
    if (hx > hy) { StationWall(x, y + hy + 30, hx, 30, 600); StationWall(x, y - hy - 30, hx, 30, 600); }
    else { StationWall(x + hx + 30, y, 30, hy, 600); StationWall(x - hx - 30, y, 30, hy, 600); }
    Lamp(V(x, y, 500), rgb(0.5f, 0.5f, 0.8f), maxf(hx, hy), 8);
}

static level_setup_t Chapter20(void)
{
    Theme(rgb(0.48f, 0.44f, 0.58f), rgb(0.22f, 0.2f, 0.3f), V(0, 0, 1), rgb(0.04f, 0.02f, 0.08f), 3000, 12000,
          rgb(0.01f, 0.01f, 0.03f), rgb(0.1f, 0.03f, 0.16f), rgb(0.03f, 0, 0.05f), 500, -900, 2.4f);
    col3 alarm = rgb(1, 0.15f, 0.25f);
    // the laboratory in the middle, corridors out to four rooms
    Room(0, 0, 900, 900, 15);
    CYL(V(0, 600, 0), 200, 80, 10, T_CHROME);
    spawn_npc(CR_WHISKERTRON, 0, V(0, 450, 0), -90, "Prof", true, false);
    Lamp(V(0, 400, 400), rgb(0.8f, 0.55f, 1), 900, 14);
    spawn_checkpoint(V(0, -500, 0), 90, T_STATION);
    Corridor(0, 2000, 300, 1100);
    Corridor(0, -2000, 300, 1100);
    Corridor(2000, 0, 1100, 300);
    Corridor(-2000, 0, 1100, 300);
    Room(0, 3900, 800, 800, 3);
    Room(0, -3900, 800, 800, 1);
    Room(3900, 0, 800, 800, 8);
    Room(-3900, 0, 800, 800, 12);
    // further out: north, over a hole in the floor; west, down another corridor
    StationWall(330, 5800, 30, 1100, 600);
    StationWall(-330, 5800, 30, 1100, 600);
    SLAB(0, 5800, 300, 1100, 600, 640, T_STATION);
    Lamp(V(0, 5800, 500), rgb(0.5f, 0.5f, 0.8f), 1100, 8);
    static const plat_t gap[] = { { 's', 0, 5120, 0, 70 }, { 'b', -80, 5680, 20, 105, .period = 4 }, { 'B', 80, 6220, 20, 105, .period = 4 }, { 's', 0, 6650, 0, 60 } };
    COURSE(gap, T_STATION, T_STATION, T_STATION);
    spawn_checkpoint(V(300, 4400, 0), 90, T_STATION);
    Room(0, 7700, 800, 800, 2);
    Corridor(-5800, 0, 1100, 300);
    Room(-7700, 0, 800, 800, 4);
    spawn_checkpoint(V(-4400, 200, 0), 180, T_STATION);
    ambush_add("North", V(0, 7650, 0), 620, "rrh|Rh", true);
    ambush_add("West", V(-7650, 0, 0), 620, "oo|rro|R", true);
    spawn_hazard(HZ_SPARKS, V(-5400, -250, 40), V(0, 500, 0), 2, 0);
    spawn_hazard(HZ_SPARKS, V(-5900, -250, 40), V(0, 500, 0), 2, 0.5f);
    spawn_pickup(PK_AMMO, V(400, 3600, 60), true);
    spawn_pickup(PK_AMMO, V(-3600, 400, 60), true);
    spawn_pickup(PK_AMMO, V(0, -3400, 60), true);
    spawn_pickup(PK_AMMO, V(3500, 0, 60), true);
    // the armoury: racks along the east corridor
    SLAB(1600, 230, 300, 60, 0, 120, T_COMPUTER);
    for (int k = 0; k < 4; k++) Block(V(1400 + k * 130.f, 250, 190), V(8, 40, 70), T_CHROME, W, 256, 0);
    spawn_pickup(PK_BAZOOKA, V(1500, 0, 80), true);
    spawn_pickup(PK_AMMO, V(1700, 120, 60), true);
    spawn_pickup(PK_AMMO, V(1900, -120, 60), true);
    // the parts, one in each room, and who's guarding them
    spawn_pickup(PK_PART, V(0, 4300, 90), true);
    spawn_pickup(PK_PART, V(0, -4300, 90), true);
    spawn_pickup(PK_PART, V(4300, 0, 90), true);
    spawn_pickup(PK_PART, V(-4300, 0, 90), true);
    Foe(EN_ROBOT, V(-300, 3800, 0), 0, 900);
    Foe(EN_ROBOT, V(300, 3800, 0), 1, 900);
    Foe(EN_TURRET, V(600, 4500, 0), 0, 0);
    Foe(EN_ROBOT, V(0, -3700, 0), 2, 900);
    Foe(EN_TURRET, V(-600, -4500, 0), 0, 0);
    Foe(EN_TURRET, V(600, -4500, 0), 0, 0);
    Foe(EN_ROBOT, V(3700, 300, 0), 0, 900);
    Foe(EN_ROBOT, V(3700, -300, 0), 1, 900);
    Foe(EN_ROBOT, V(-3700, 0, 0), 2, 900);
    Foe(EN_TURRET, V(-4500, 500, 0), 0, 0);
    Foe(EN_TURRET, V(-4500, -500, 0), 0, 0);
    spawn_hazard(HZ_SWEEP, V(-300, 1300, 0), V(600, 0, 0), 2.6f, 0);   // (sweeps along X: across the north corridor)
    spawn_hazard(HZ_SPARKS, V(-250, -2400, 40), V(500, 0, 0), 2.2f, 0);
    spawn_hazard(HZ_SPARKS, V(-250, -1700, 40), V(500, 0, 0), 2.2f, 1.1f);
    for (int s = -1; s <= 1; s += 2) {
        NipLine(V(0, s * 1200.f, 40), V(0, s * 2900.f, 40), 5);
        NipLine(V(s * 1200.f, 0, 40), V(s * 2900.f, 0, 40), 5);
    }
    Lamp(V(0, 0, 560), alarm, 700, 10);
    spawn_buddy(CR_LEO, V(300, -600, 120), -170);
    spawn_buddy(CR_FLUFF, V(-300, -600, 60), 170);
    return (level_setup_t){ V(0, -700, 60), 90, MUS_STATION };
}

// ================================================================ 21: Singularity Speedway

static level_setup_t Chapter21(void)
{
    Theme(rgb(0.6f, 0.6f, 0.68f), rgb(0.7f, 0.7f, 0.8f), V(0, 0, 1), rgb(0.06f, 0.04f, 0.12f), 6000, 16000,
          rgb(0.02f, 0.01f, 0.06f), rgb(0.25f, 0.12f, 0.35f), rgb(0.08f, 0.06f, 0.15f), 700, -2500, 2.4f);
    w_sky_body(V(-40000, 50000, 20000), V(9000, 9000, 9000), rgb(0.03f, 0.01f, 0.05f));            // the singularity
    w_sky_body(V(-40000, 50000, 20000), V(12000, 12000, 12000), cmul(rgb(1, 0.6f, 0.9f), 0.35f));
    // the neutron star, blazing below the track
    GSphere(V(0, 0, -3000), V(1400, 1400, 1400), 6, 12, rgb(0.85f, 0.9f, 1));
    GSphere(V(0, 0, -3000), V(2200, 2200, 2200), 5, 10, rgb(0.25f, 0.3f, 0.5f));
    Lamp(V(0, 0, -1500), rgb(0.8f, 0.85f, 1), 9000, 0);
    const float TK = 1.50f;   // (how much bigger the track is than it was first laid out)
    track_begin();
    static const float P[][3] = { { 0, -5200, 0 }, { 3200, -4600, 0 }, { 5200, -2800, 200 }, { 6000, -300, 450 }, { 5200, 2400, 450 },
                                  { 3200, 4400, 250 }, { 300, 5400, 0 }, { -2600, 4800, -150 }, { -4800, 3000, -150 }, { -5800, 300, 0 },
                                  { -5200, -2200, 250 }, { -3200, -4600, 120 } };
    for (int i = 0; i < 12; i++) track_add(V(P[i][0] * TK, P[i][1] * TK, P[i][2]), 900);
    track_build(T_STATION, true);
    Ramp(V(-2000 * TK, 5100 * TK, -150), 150, 260, 100, T_HAZARD, 192, W);
    race_boost_pad(V(1600 * TK, -4900 * TK, 0), 10);
    race_boost_pad(V(5600 * TK, 1000 * TK, 450), 105);
    race_boost_pad(V(-5500 * TK, -900 * TK, 120), -75);
    for (int i = -1; i <= 1; i++) {
        race_item(V(4200 * TK, -3700 * TK + i * 230.f, 100));
        race_item(V(-3700 * TK, 3900 * TK + i * 230.f, -150));
    }
    // light posts along the edges
    for (int i = 0; i < 12; i++) {
        vec3 a = V(P[i][0] * TK, P[i][1] * TK, P[i][2]);
        vec3 out = vnorm2d(a);
        GBox(vadd(vmad(a, out, 520), V(0, 0, 80)), V(10, 10, 80), rgb(0.6f, 0.8f, 1));
        Nip(vadd(a, V(0, 0, 60)));
    }
    static const creature_t riders[] = { CR_CAPTAIN, CR_ALLEYCAT, CR_MEATBALL, CR_ROBOT };
    static const int vars[] = { 0, 0, 0, 1 };
    static const col3 paints[] = { { 0.8f, 0.12f, 0.1f }, { 1, 0.5f, 0.1f }, { 0.8f, 0.6f, 0.4f }, { 0.5f, 0.5f, 0.6f } };
    race_setup(4, 4, riders, vars, paints, 0.96f);
    start_ride = RIDE_KART;
    start_race = true;
    return (level_setup_t){ V(-400, -5200, 80), 0, MUS_RACE };
}

// ================================================================ 22: Monster Mash

static level_setup_t Chapter22(void)
{
    Theme(rgb(0.6f, 0.58f, 0.68f), rgb(0.6f, 0.62f, 0.75f), V(0.2f, 0.3f, 0.9f), rgb(0.08f, 0.05f, 0.14f), 5000, 15000,
          rgb(0.02f, 0.01f, 0.06f), rgb(0.25f, 0.12f, 0.35f), rgb(0.08f, 0.06f, 0.15f), 700, -800, 2.4f);
    w_sky_body(V(-40000, 50000, 20000), V(9000, 9000, 9000), rgb(0.03f, 0.01f, 0.05f));
    CYL(V(0, 0, -120), 4600, 120, 24, T_STATION);
    for (int i = 0; i < 24; i++) {
        float A = 2 * PI * i / 24;
        vec3 d = V(cosf(A), sinf(A), 0);
        Block(vadd(vmul(d, 4650), V(0, 0, 250)), V(40, 610, 250), T_CIRCUIT, W, 256, RAD2DEG(A));
        GBoxR(vadd(vmul(d, 4600), V(0, 0, 480)), V(4, 600, 6), 0, RAD2DEG(A), 0, rgb(0.5f, 0.7f, 1));
    }
    // ramps and a ring of kickers
    for (int i = 0; i < 6; i++) {
        float a = i * 60.f;   // (none on the north-south line: the start, and where the mech drops in)
        vec3 p = vmul(yaw_vec(a), 2600);
        Ramp(p, 240, 300, 200, T_HAZARD, a + 90, W);
        NipLine(vadd(vmad(p, yaw_vec(a + 90), 500), V(0, 0, 400)), vadd(vmad(p, yaw_vec(a + 90), 1000), V(0, 0, 300)), 3);
    }
    SLAB(0, 0, 500, 500, 0, 120, T_STATION);
    for (int i = 0; i < 6; i++) spawn_junk(vmul(yaw_vec(i * 60.f), 3800), i * 60.f + 90, i);
    for (int i = 0; i < 4; i++) spawn_pickup(PK_AMMO, vadd(vmul(yaw_vec(i * 90.f + 45), 1500), V(0, 0, 60)), true);
    GSphere(V(0, 0, 9000), V(1500, 1500, 1500), 5, 10, rgb(0.85f, 0.9f, 1));
    Lamp(V(0, 0, 3000), rgb(0.8f, 0.85f, 1), 8000, 0);
    for (int i = 0; i < 4; i++) Lamp(vadd(vmul(yaw_vec(i * 90.f), 4000), V(0, 0, 600)), rgb(1, 0.5f, 0.3f), 2000, 14);
    spawn_checkpoint(V(0, -3500, 0), 90, T_STATION);
    start_ride = RIDE_TRUCK;
    return (level_setup_t){ V(0, -3800, 160), 90, MUS_TRUCK };
}

// ================================================================ 23: Into the Singularity

static vec3 well_path(int i)
{
    float a = i * 0.36f, r = 9000 - i * 110.f;
    return V(cosf(a) * r, sinf(a) * r, 9000 - i * 280.f);
}

static level_setup_t Chapter23(void)
{
    Theme(rgb(0.5f, 0.42f, 0.62f), rgb(0.6f, 0.45f, 0.75f), V(0, 0, -1), rgb(0.1f, 0.03f, 0.16f), 5000, 15000,
          rgb(0.02f, 0, 0.05f), rgb(0.35f, 0.1f, 0.45f), rgb(0.6f, 0.3f, 0.7f), 700, -1e6f, 0);
    singularity_set(V(0, 0, -9500), 40000, 300, 1300);
    const int N = 60;
    vec3 avoid[62];
    for (int i = 0; i < N; i++) {
        vec3 p = well_path(i), q = well_path(i + 1);
        vec3 d = vsub(q, p);
        ring_add(p, vec_yaw(d), vec_pitch(d), 430 - i * 2.4f);
        if (i > 8 && i % 3 == 1) ring_sway(V(0, 0, 420), 3);
        else if (i > 20 && i % 3 == 2) ring_sway(vmul(yaw_vec(vec_yaw(d) + 90), 380), 2.8f);
        avoid[i] = p;
        if (i % 2) Nip(p);
        // the Null's orbs, watching the way
        if (i > 4 && i % 7 == 5) Foe(EN_ORB, vadd(vmul(p, 0.82f), V(0, 0, 1800 - 0.18f * p.z)), 0, 0);
    }
    avoid[N] = well_path(-1);
    avoid[N + 1] = well_path(N);
    asteroid_field(V(0, 0, 1000), V(9500, 9500, 8500), 85, 120, 420, 23, avoid, N + 2, 640);
    for (int i = 0; i < 11; i++) spawn_pickup(PK_AMMO, vadd(well_path(2 + i * 5), V(0, 0, 250)), true);
    space_bounds(V(0, 0, 500), 17000);
    start_ride = RIDE_ROCKET;
    vec3 s = well_path(-1);
    return (level_setup_t){ s, vec_yaw(vsub(well_path(0), s)), MUS_SINGULARITY };
}

// ================================================================ 24: the Heart of Everything

const vec3 spot_ch24_core = { 0, 0, 0 };

static level_setup_t Chapter24(void)
{
    Theme(rgb(0.46f, 0.36f, 0.6f), rgb(0.5f, 0.4f, 0.7f), V(0.1f, 0.2f, 1), rgb(0.08f, 0.02f, 0.15f), 3000, 12000,
          rgb(0.03f, 0, 0.08f), rgb(0.25f, 0.08f, 0.4f), rgb(0.02f, 0, 0.05f), 750, -1500, 2.2f);
    col3 violet = rgb(0.7f, 0.35f, 1);
    CYL(V(0, 0, -160), 2600, 160, 24, T_VOID);
    for (int i = 0; i < 4; i++) {
        float a = i * 90.f + 45;
        vec3 d = yaw_vec(a);
        vec3 c = vmul(d, 3400);
        CYL(vadd(c, V(0, 0, -100)), 550, 250, 12, T_VOID);
        Block(vadd(vmul(d, 2950), V(0, 0, -20)), V(500, 180, 20), T_VOID, W, 256, a);
        Ramp(vmul(d, 2800), 200, 180, 150, T_VOID, a, W);
        Cyl(vadd(c, V(0, 0, 150)), 70, 900, 8, T_CHROME, W, true, 40);
        GBox(vadd(c, V(0, 0, 1060)), V(90, 90, 20), violet);
        Lamp(vadd(c, V(0, 0, 700)), violet, 1400, 14);
        Foe(EN_ORB, vadd(c, V(0, 0, 450)), 0, 0);
        spawn_pickup(PK_AMMO, vadd(c, V(250, 0, 210)), true);
        NipRing(vadd(c, V(0, 0, 200)), 300, 5, a);
    }
    // the heart: where the stabilizer goes
    CYL(V(0, 0, 0), 220, 60, 12, T_CHROME);
    spawn_goal("Heart", V(0, 0, 60), 260, false);
    for (int k = 0; k < 12; k++) {
        float a = 2 * PI * k / 12;
        GBoxR(V(cosf(a) * 2550, sinf(a) * 2550, 4), V(4, 240, 3), 0, RAD2DEG(a), 0, violet);
    }
    // the void all round: shapes of swallowed things drifting past
    rstream R = rs_make(24);
    for (int i = 0; i < 24; i++) {
        float a = rs_range(&R, 0, 2 * PI), d = rs_range(&R, 5000, 9000);
        vec3 p = V(cosf(a) * d, sinf(a) * d, rs_range(&R, -2000, 3000));
        DSphere(T_VOID, p, V(rs_range(&R, 150, 600), rs_range(&R, 150, 600), rs_range(&R, 150, 600)), 3, 6, rgb(0.6f, 0.4f, 0.8f));
    }
    GSphere(V(0, 0, 6000), V(900, 900, 900), 5, 10, rgb(0.5f, 0.2f, 0.8f));
    Lamp(V(0, 0, 800), violet, 3500, 0);
    // the way in: what's left of the last things it ate
    CYL(V(0, -8500, -700), 380, 100, 14, T_VOID);
    static const plat_t way[] = {
        { 's', 0, -7750, -560, 80 }, { 'c', 180, -7230, -500, 95 }, { 's', -120, -6720, -430, 70 }, { 'b', 150, -6150, -360, 115, .period = 4 },
        { 'B', -150, -5580, -290, 115, .period = 4 }, { 'K', 0, -4950, -220, 170, 90 }, { 'o', 0, -4230, -160, 115, 330, 0, 0, 5.2f },
        { 's', 0, -3500, -90, 75 }, { 'c', 0, -3020, -20, 95 },
    };
    COURSE(way, T_VOID, T_CHROME, T_VOID);
    for (int i = 0; i < 8; i++) Nip(V(way[i].x, way[i].y, way[i].z + 70));
    Foe(EN_DRONE, V(300, -6400, -300), 0, 0);
    Foe(EN_DRONE, V(-300, -5200, -100), 0, 0);
    spawn_hazard(HZ_RIFT, V(-450, -6720, -360), V(900, 0, 0), 2.6f, 0);
    spawn_hazard(HZ_RIFT, V(450, -3500, -20), V(-900, 0, 0), 2.4f, 0.3f);
    for (int i = 0; i < 4; i++) {
        char id[4] = { 'A', '0' + i, 0 };
        vec3 d = yaw_vec(i * 90.f + 45);
        spawn_goal(id, vadd(vmul(d, 3130), V(0, 0, 150)), 190, false);   // the stabilizer's anchors, for afterwards
    }
    spawn_pickup(PK_BAZOOKA, V(0, -1800, 60), true);
    spawn_pickup(PK_AMMO, V(-400, -1800, 60), true);
    spawn_pickup(PK_AMMO, V(400, -1800, 60), true);
    spawn_checkpoint(V(0, -2200, 0), 90, T_VOID);
    spawn_buddy(CR_LEO, V(200, -8550, -480), -170);
    spawn_buddy(CR_FLUFF, V(-200, -8550, -540), 170);
    return (level_setup_t){ V(0, -8600, -540), 90, MUS_SINGULARITY };
}

// ================================================================ all of them

level_setup_t levels2_build(int chapter)
{
    start_ride = RIDE_NONE;
    start_race = false;
    switch (chapter) {
    case 11: return Chapter11();
    case 12: return Chapter12();
    case 13: return Chapter13();
    case 14: return Chapter14();
    case 15: return Chapter15();
    case 16: return Chapter16();
    case 17: return Chapter17();
    case 18: return Chapter18();
    case 19: return Chapter19();
    case 20: return Chapter20();
    case 21: return Chapter21();
    case 22: return Chapter22();
    case 23: return Chapter23();
    default: return Chapter24();
    }
}

// Sparky's at the start: put him in what the chapter starts in (and on the grid)
void part2_placed(void)
{
    player.ice = game.chapter == 17 ? 0.45f : 0;
    if (start_ride != RIDE_NONE) ride_begin(start_ride);
    if (start_race) race_begin();
}

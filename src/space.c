// Rocket chapters: rings to fly through (in order, each one worth a few seconds), asteroids
// drifting about (small ones can be shot to bits), pirate fighters that dogfight, and the pirate
// flagship. Sparky's rocket is player.body (ride.c).

#include "p2draw.h"

#define MAX_RINGS 80
#define MAX_ROCKS 90
#define MAX_FLYERS 16

static struct { vec3 p, home, sway; float yaw, pitch, r, period; bool passed; } rings[MAX_RINGS];
static bool locked, belt;
static int nrings, next_ring, passed_n;
static struct { bool alive; vec3 p, drift, rot; float r, t; int look; } rocks[MAX_ROCKS];
typedef struct {
    bool alive, dying;
    flyer_kind kind;
    vec3 p, goal;
    float yaw, pitch, roll, speed, fire_cd, t, die_t, goal_t;
    int hp, max_hp;
    float flash;
} flyer_t;
static flyer_t flyers[MAX_FLYERS];
static int downed;
static vec3 b_center;
static float b_radius;
static float turn_back_t;
static vec3 last_pos[2];

// the people flying: Sparky, and Leo when player 2's in a rocket of his own
static body_t *pilot(int i)
{
    if (i == 0) return &player.body;
    return leo_riding() ? &buddies[coop.buddy].body : NULL;
}
// the nearer of them to p (who's not knocked out)
static body_t *pilot_near(vec3 p)
{
    body_t *l = coop.down ? NULL : pilot(1);
    return l && (player.down || vdist(l->pos, p) < vdist(player.body.pos, p)) ? l : &player.body;
}
static rspq_block_t *m_ring, *m_rock[2], *m_fighter, *m_fighter_glow, *m_flag, *m_flag_glow;

static void build_models(void)
{
    if (m_ring) return;
    rmesh *g = p2_mesh(true);
    for (int i = 0; i < 20; i++) {
        float a = 2 * PI * i / 20;
        // a ring standing up across +X (the way through)
        rm_box_rot(g, V(0, cosf(a) * 100, sinf(a) * 100), V(3, 17, 5), RAD2DEG(a), 0, 0, WHITE);
    }
    m_ring = p2_block(g);
    for (int k = 0; k < 2; k++) {
        rmesh *m = p2_mesh(false);
        col3 c = k ? C3(0.45f, 0.38f, 0.32f) : C3(0.36f, 0.33f, 0.36f);
        rm_sphere(m, V(0, 0, 0), V(100, 92, 84), 3, 7, c, false);
        rm_sphere(m, V(45, 35, 40), V(40, 40, 35), 2, 5, cmul(c, 0.8f), false);
        m_rock[k] = p2_block(m);
    }
    // a pirate fighter: a dark red dart with swept wings, a skull-white nose
    rmesh *m = p2_mesh(false);
    col3 red = C3(0.55f, 0.12f, 0.1f), dark = C3(0.15f, 0.14f, 0.16f), bone = C3(0.9f, 0.88f, 0.8f);
    rm_soft(m, V(0, 0, 0), V(110, 28, 22), red);
    rm_soft(m, V(120, 0, 0), V(20, 18, 16), bone);
    rm_soft_rot(m, V(-30, 70, 0), V(50, 55, 5), 0, -25, 0, red, 0.55f, false);
    rm_soft_rot(m, V(-30, -70, 0), V(50, 55, 5), 0, 25, 0, red, 0.55f, false);
    rm_soft(m, V(-85, 0, 30), V(20, 4, 30), dark);
    rm_soft(m, V(40, 0, 26), V(30, 18, 8), C3(0.3f, 0.5f, 0.6f));
    rm_soft(m, V(-115, 0, 0), V(8, 22, 16), dark);
    m_fighter = p2_block(m);
    g = p2_mesh(true);
    rm_box(g, V(-125, 0, 0), V(6, 16, 10), C3(1, 0.45f, 0.2f), 0);
    rm_diamond(g, V(-135, 0, 0), 22, C3(1, 0.35f, 0.15f), 0.6f);
    m_fighter_glow = p2_block(g);
    // the flagship: a long hull, a bridge, a mast with the jolly roger, cannons along its sides
    m = p2_mesh(false);
    rm_soft(m, V(0, 0, 0), V(700, 170, 120), C3(0.4f, 0.13f, 0.1f));
    rm_soft(m, V(760, 0, -20), V(90, 110, 80), C3(0.3f, 0.1f, 0.08f));
    rm_soft(m, V(-450, 0, 180), V(160, 140, 80), C3(0.25f, 0.22f, 0.22f));
    rm_soft(m, V(-450, 0, 290), V(90, 100, 30), C3(0.3f, 0.5f, 0.6f));
    rm_soft(m, V(100, 0, 330), V(12, 12, 210), dark);
    rm_soft(m, V(100, 0, 470), V(4, 160, 70), C3(0.1f, 0.1f, 0.1f));
    rm_soft(m, V(102, 0, 480), V(4, 30, 30), bone);
    for (int i = 0; i < 5; i++)
        for (int s = -1; s <= 1; s += 2) rm_soft(m, V(-400 + i * 200.f, s * 195.f, 20), V(20, 30, 14), dark);
    for (int s = -1; s <= 1; s += 2) rm_soft(m, V(-760, s * 100.f, 0), V(60, 60, 60), dark);
    m_flag = p2_block(m);
    g = p2_mesh(true);
    for (int s = -1; s <= 1; s += 2) rm_box(g, V(-825, s * 100.f, 0), V(6, 50, 50), C3(1, 0.4f, 0.15f), 0);
    m_flag_glow = p2_block(g);
}

// ---------------------------------------------------------------- setting up

void space_clear(void)
{
    build_models();
    nrings = next_ring = passed_n = downed = 0;
    memset(rocks, 0, sizeof rocks);
    memset(flyers, 0, sizeof flyers);
    b_radius = 0;
    last_pos[0] = last_pos[1] = player.body.pos;
    locked = belt = false;
}

void space_bounds(vec3 center, float radius)
{
    b_center = center;
    b_radius = radius;
}

void ring_add(vec3 p, float yaw, float pitch, float radius)
{
    if (nrings < MAX_RINGS) rings[nrings++] = (typeof(rings[0])){ .p = p, .home = p, .yaw = yaw, .pitch = pitch, .r = radius };
}

void ring_sway(vec3 amp, float period)
{
    if (nrings < 1) return;
    rings[nrings - 1].sway = amp;
    rings[nrings - 1].period = period;
}

void rings_lock(bool on) { locked = on; }
bool rings_locked(void) { return locked; }
void space_belt(void) { belt = true; }

void asteroid_add(vec3 p, float r, vec3 drift)
{
    for (int i = 0; i < MAX_ROCKS; i++)
        if (!rocks[i].alive) {
            rocks[i] = (typeof(rocks[0])){ true, p, drift, V(frange(-30, 30), frange(-30, 30), frange(-30, 30)), r, frange(0, 10), i & 1 };
            return;
        }
}

void asteroid_field(vec3 center, vec3 half, int n, float rmin, float rmax, int seed, const vec3 *avoid, int navoid, float clear)
{
    rstream R = rs_make(seed);
    for (int i = 0; i < n * 3 && n > 0; i++) {
        vec3 p = vadd(center, V(rs_range(&R, -half.x, half.x), rs_range(&R, -half.y, half.y), rs_range(&R, -half.z, half.z)));
        float r = rs_range(&R, rmin, rmax);
        bool ok = true;
        for (int k = 0; k < navoid && ok; k++) ok = vdist(p, avoid[k]) > clear + r;
        if (!ok) continue;
        asteroid_add(p, r, V(rs_range(&R, -40, 40), rs_range(&R, -40, 40), rs_range(&R, -20, 20)));
        n--;
    }
}

void spawn_flyer(flyer_kind k, vec3 p)
{
    for (int i = 0; i < MAX_FLYERS; i++)
        if (!flyers[i].alive) {
            flyer_t *f = &flyers[i];
            *f = (flyer_t){ .alive = true, .kind = k, .p = p, .yaw = frange(0, 360), .speed = k == FLY_FLAGSHIP ? 420 : 1500,
                            .hp = k == FLY_FLAGSHIP ? 60 : 3, .fire_cd = frange(1, 3), .goal = p };
            f->max_hp = f->hp;
            fx_spawn(FX_BURST, p, C3(1, 0.5f, 0.3f), k == FLY_FLAGSHIP ? 6 : 2);
            return;
        }
}

int rings_passed(void) { return passed_n; }
int rings_total(void) { return nrings; }
int ring_next(void) { return next_ring < nrings ? next_ring : -1; }
vec3 ring_pos(int i) { return rings[clampi(i, 0, MAX_RINGS - 1)].p; }
int flyers_down(void) { return downed; }

int flyers_left(void)
{
    int n = 0;
    for (int i = 0; i < MAX_FLYERS; i++) n += flyers[i].alive && !flyers[i].dying;
    return n;
}

flyer_t *space_flagship(void)
{
    for (int i = 0; i < MAX_FLYERS; i++)
        if (flyers[i].alive && flyers[i].kind == FLY_FLAGSHIP) return &flyers[i];
    return NULL;
}

float flagship_health(void)
{
    flyer_t *f = space_flagship();
    return f && !f->dying ? (float)f->hp / f->max_hp : -1;
}

// ---------------------------------------------------------------- shooting

static float flyer_radius(const flyer_t *f) { return f->kind == FLY_FLAGSHIP ? 520 : 150; }

static void flyer_hit(flyer_t *f, int dmg)
{
    if (f->dying) return;
    f->hp -= dmg;
    f->flash = 1;
    sfx_at(SFX_HIT, f->p, 0.8f);
    if (f->hp > 0) return;
    f->dying = true;
    f->die_t = 0;
    downed++;
    sfx_at(SFX_EXPLOSION, f->p, 1);
    fx_spawn(FX_BURST, f->p, C3(1, 0.6f, 0.2f), f->kind == FLY_FLAGSHIP ? 8 : 3);
    fx_spawn(FX_POOF, f->p, C3(0.5f, 0.45f, 0.4f), f->kind == FLY_FLAGSHIP ? 6 : 2.5f);
    if (f->kind == FLY_FIGHTER) spawn_pickup(PK_CATNIP, f->p, true);
    player_shake(f->kind == FLY_FLAGSHIP ? 16 : 5);
}

static void rock_break(int i)
{
    fx_spawn(FX_BURST, rocks[i].p, C3(0.8f, 0.65f, 0.5f), rocks[i].r / 70);
    fx_spawn(FX_POOF, rocks[i].p, C3(0.5f, 0.45f, 0.4f), rocks[i].r / 60);
    sfx_at(SFX_EXPLOSION, rocks[i].p, 0.6f);
    if (frand() < 0.5f) spawn_pickup(PK_CATNIP, rocks[i].p, true);
    rocks[i].alive = false;
}

bool space_shot(vec3 a, vec3 b, int dmg, vec3 *hit)
{
    for (int i = 0; i < MAX_FLYERS; i++) {
        flyer_t *f = &flyers[i];
        if (!f->alive || f->dying) continue;
        if (seg_dist(f->p, a, b) < flyer_radius(f)) { *hit = b; flyer_hit(f, dmg); return true; }
    }
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!rocks[i].alive || seg_dist(rocks[i].p, a, b) > rocks[i].r * 0.9f) continue;
        *hit = b;
        if (rocks[i].r < 170 || (dmg >= 3 && rocks[i].r < 320)) rock_break(i);
        else fx_spawn(FX_SPARKS, b, C3(1, 0.8f, 0.5f), 1);
        return true;
    }
    return false;
}

void space_explode(vec3 at, float r, int dmg)
{
    for (int i = 0; i < MAX_FLYERS; i++) {
        flyer_t *f = &flyers[i];
        if (f->alive && !f->dying && vdist(f->p, at) < r + flyer_radius(f)) flyer_hit(f, dmg);
    }
    for (int i = 0; i < MAX_ROCKS; i++)
        if (rocks[i].alive && rocks[i].r < 320 && vdist(rocks[i].p, at) < r + rocks[i].r * 0.5f) rock_break(i);
}

bool space_target(vec3 from, vec3 dir, float cone, float range, vec3 *out)
{
    float best = 1e9f, cosc = cosf(DEG2RAD(cone));
    bool found = false;
    for (int i = 0; i < MAX_FLYERS; i++) {
        flyer_t *f = &flyers[i];
        if (!f->alive || f->dying) continue;
        vec3 d = vsub(f->p, from);
        float dist = vlen(d);
        if (dist > range || dist < 1 || vdot(d, dir) / dist < cosc) continue;
        if (dist < best) { best = dist; *out = f->p; found = true; }
    }
    return found;
}

#ifdef DEV_SIM
// the first asteroid in the way
bool space_rock_ahead(vec3 at, vec3 dir, float range, vec3 *out)
{
    float best = range;
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!rocks[i].alive) continue;
        float along = vdot(vsub(rocks[i].p, at), dir);
        if (along > 0 && along < best && seg_dist(rocks[i].p, at, vmad(at, dir, range)) < rocks[i].r + 160) { best = along; *out = rocks[i].p; }
    }
    return best < range;
}
#endif

// ---------------------------------------------------------------- flying

static void flyer_update(flyer_t *f, float dt)
{
    f->t += dt;
    f->flash = maxf(0, f->flash - dt * 4);
    if (f->dying) {
        f->die_t += dt;
        f->p = vadd(f->p, vmul(rot_vec(f->pitch - 30, f->yaw), f->speed * 0.5f * dt));
        f->roll += 400 * dt;
        if (f->kind == FLY_FLAGSHIP && fmodf(f->die_t, 0.3f) < dt) {
            vec3 at = vadd(f->p, V(frange(-600, 600), frange(-150, 150), frange(-100, 150)));
            fx_spawn(FX_BURST, at, C3(1, 0.6f, 0.2f), 4);
            sfx_at(SFX_EXPLOSION, at, 0.8f);
        }
        if (f->die_t > (f->kind == FLY_FLAGSHIP ? 3 : 1.2f)) f->alive = false;
        return;
    }
    body_t *who = pilot_near(f->p);   // whoever's nearer
    vec3 P = who->pos;
    vec3 to = vsub(P, f->p);
    float dist = vlen(to);
    if (f->kind == FLY_FLAGSHIP) {
        // a slow circle round where it was put, broadside cannons and missiles when Sparky's near
        f->yaw += 6 * dt;
        f->p = vmad(f->p, yaw_vec(f->yaw), f->speed * dt);
        f->fire_cd -= dt;
        if (f->fire_cd <= 0 && dist < 6000 && playing()) {
            f->fire_cd = frange(1.6f, 2.6f);
            for (int s = -1; s <= 1; s += 2) {
                vec3 from = vadd(f->p, vmul(yaw_vec(f->yaw + 90 * s), 230));
                vec3 lead = vadd(P, vmul(who->vel, dist / 1500 * 0.6f));
                shot_fire(SHOT_EROCKET, from, vnorm(vsub(lead, from)), 0);
            }
            sfx_at(SFX_GUN, f->p, 1);
        }
        return;
    }
    // fighters: close in, make a pass, break away, come round again
    f->goal_t -= dt;
    if (f->goal_t <= 0 || vdist(f->p, f->goal) < 300) {
        f->goal_t = frange(2.5f, 4.5f);
        f->goal = dist > 1800 ? vadd(P, vmul(rand_unit(), 400)) : vadd(P, vmul(rand_unit(), 2200));
    }
    vec3 want = vsub(f->goal, f->p);
    float wy = vec_yaw(want), wp = clampf(vec_pitch(want), -50, 50);
    float dy = delta_angle(f->yaw, wy);
    f->yaw = fixed_turn(f->yaw, wy, 75 * dt);
    f->pitch = fixed_turn(f->pitch, wp, 50 * dt);
    f->roll = finterp(f->roll, clampf(dy, -50, 50), dt, 3);
    f->p = vmad(f->p, rot_vec(f->pitch, f->yaw), f->speed * dt);
    // keep out of the rocks
    for (int i = 0; i < MAX_ROCKS; i++)
        if (rocks[i].alive && vdist(rocks[i].p, f->p) < rocks[i].r + 160) f->p = vmad(rocks[i].p, vnorm(vsub(f->p, rocks[i].p)), rocks[i].r + 160);
    f->fire_cd -= dt;
    vec3 fwd = rot_vec(f->pitch, f->yaw);
    if (f->fire_cd <= 0 && dist < 3000 && vdot(fwd, vmul(to, 1 / maxf(dist, 1))) > 0.95f && playing()) {
        f->fire_cd = frange(1.2f, 2.2f);
        vec3 from = vmad(f->p, fwd, 150);
        shot_fire(SHOT_ELASER, from, vnorm(vsub(P, from)), f->speed);
        sfx_at(SFX_ZAP, from, 0.6f);
    }
    // ramming Sparky
    if (dist < flyer_radius(f) + who->radius) {
        pawn_hurt(who != &player.body, 1, f->p);
        flyer_hit(f, 3);
    }
}

void space_update(float dt)
{
    if (!playing()) {
        for (int h = 0; h < 2; h++) if (pilot(h)) last_pos[h] = pilot(h)->pos;
        return;
    }
    vec3 P = player.body.pos, P2 = pilot(1) ? pilot(1)->pos : P;
    // through a ring: from one side of its plane to the other, inside it
    for (int i = 0; i < nrings; i++)
        if (rings[i].period > 0) rings[i].p = vmad(rings[i].home, rings[i].sway, sinf(game.chapter_time * 2 * PI / rings[i].period + i));
    if (belt)
        for (int i = 0; i < MAX_ROCKS; i++) {
            // one left far behind turns up again up ahead (out in the fog)
            if (!rocks[i].alive || vdist(rocks[i].p, P) < 15500 || vdist(rocks[i].p, P2) < 15500 || next_ring >= nrings) continue;
            int k = mini(next_ring + irange(6, 8), nrings - 1);
            vec3 at = vmad(rings[k].home, rand_unit(), frange(1000, 3600));
            bool ok = vdist(at, P) > 12500 && vdist(at, P2) > 12500;
            for (int j = maxi(0, k - 2); j <= mini(nrings - 1, k + 2) && ok; j++) ok = vdist(at, rings[j].home) > rocks[i].r + 620;
            if (ok) rocks[i].p = at;
        }
    // (either of them will do)
    for (int h = 0; h < 2; h++) {
    body_t *pb = pilot(h);
    if (!pb) continue;
    vec3 Q = pb->pos, was = last_pos[h];
    last_pos[h] = Q;
    for (int i = 0; i < nrings && !locked; i++) {
        if (rings[i].passed) continue;
        vec3 n = rot_vec(rings[i].pitch, rings[i].yaw);
        float s0 = vdot(vsub(was, rings[i].p), n), s1 = vdot(vsub(Q, rings[i].p), n);
        if ((s0 < 0) == (s1 < 0) || vdist(was, Q) > 2000) continue;
        vec3 at = vlerp(was, Q, s0 / (s0 - s1));
        if (vdist(at, rings[i].p) > rings[i].r) continue;
        rings[i].passed = true;
        passed_n++;
        if (i >= next_ring) next_ring = i + 1;
        sfx(SFX_RING, 1);
        fx_spawn(FX_BURST, rings[i].p, C3(1, 0.85f, 0.3f), 3);
        for (int k = 0; k < 2; k++) rides[k].boost_meter = minf(1, rides[k].boost_meter + (k == h ? 0.25f : 0.12f));
        player_set_checkpoint(rings[i].p, rings[i].yaw);
    }
    }
    // asteroids drift, and hit hard
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!rocks[i].alive) continue;
        rocks[i].p = vmad(rocks[i].p, rocks[i].drift, dt);
        rocks[i].t += dt;
        for (int h = 0; h < 2; h++) {
            body_t *b = pilot(h);
            if (!b || (h ? coop.down : player.down) || vdist(rocks[i].p, b->pos) > rocks[i].r * 0.85f + b->radius) continue;
            pawn_hurt(h, 1, rocks[i].p);
            // pushed back out of it
            b->pos = vmad(rocks[i].p, vnorm(vsub(b->pos, rocks[i].p)), rocks[i].r * 0.85f + b->radius + 30);
            if (rides[h].kind) ride_hurt(h, rocks[i].p);
            sfx_at(SFX_CLANG, b->pos, 1);
        }
    }
    for (int i = 0; i < MAX_FLYERS; i++)
        if (flyers[i].alive) flyer_update(&flyers[i], dt);
    // the edge of the area: turned back toward the middle
    for (int h = 0; h < 2 && b_radius > 0 && riding(); h++) {
        body_t *b = pilot(h);
        if (!b || vdist(b->pos, b_center) <= b_radius) continue;
        vec3 in = vsub(b_center, b->pos);
        b->yaw = fixed_turn(b->yaw, vec_yaw(in), 90 * dt);
        rides[h].pitch = fixed_turn(rides[h].pitch, clampf(vec_pitch(in), -40, 40), 40 * dt);
        turn_back_t -= dt;
        if (turn_back_t <= 0) {
            turn_back_t = 4;
            message("TURNING BACK", C3(1, 0.6f, 0.3f));
        }
    }
}

// ---------------------------------------------------------------- drawing

void space_draw(void)
{
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (!rocks[i].alive || !part2_visible(rocks[i].p, rocks[i].r)) continue;
        xf_t x = xf_uscale(xf_rot(rocks[i].p, rocks[i].rot.x * rocks[i].t, rocks[i].rot.y * rocks[i].t, rocks[i].rot.z * rocks[i].t), rocks[i].r / 100);
        p2_model(rocks[i].look ? m_rock[1] : m_rock[0], x, w_model_tint(rocks[i].p));
    }
    for (int i = 0; i < MAX_FLYERS; i++) {
        flyer_t *f = &flyers[i];
        if (!f->alive || !part2_visible(f->p, flyer_radius(f) * 2)) continue;
        xf_t x = xf_rot(f->p, f->pitch, f->yaw, f->roll);
        col3 fl = cmul(C3(1, 0.9f, 0.8f), f->flash);
        p2_model_flash(f->kind == FLY_FLAGSHIP ? m_flag : m_fighter, x, f->dying ? C3(0.4f, 0.35f, 0.35f) : WHITE, fl);
    }
}

void space_draw_glow(void)
{
    float T = game.real_time;
    for (int i = 0; i < nrings; i++) {
        if (rings[i].passed || !part2_visible(rings[i].p, rings[i].r)) continue;
        bool next = i == next_ring;
        xf_t x = xf_uscale(xf_rot(rings[i].p, rings[i].pitch, rings[i].yaw, T * (next ? 40 : 10)), rings[i].r / 100);
        p2_glow(m_ring, x, locked ? C3(1, 0.25f, 0.2f) : next ? C3(1, 0.85f, 0.3f) : C3(0.3f, 0.7f, 1), next ? 0.8f + 0.2f * sinf(T * 6) : 0.45f);
    }
    for (int i = 0; i < MAX_FLYERS; i++) {
        flyer_t *f = &flyers[i];
        if (!f->alive || f->dying || !part2_visible(f->p, flyer_radius(f) * 2)) continue;
        xf_t x = xf_rot(f->p, f->pitch, f->yaw, f->roll);
        p2_glow(f->kind == FLY_FLAGSHIP ? m_flag_glow : m_fighter_glow, x, WHITE, 0.8f + 0.2f * sinf(T * 30 + i));
    }
}

// Plays the game on a PC, many times faster than it runs: the game's own sources (src/, all but
// main.c) with the N64's libraries stubbed out (include/), and a bot at the pad. For checking that
// every chapter can be finished, and how long and how hard it is.
//
//   make -C tools/sim && tools/sim/sim CHAPTER [-s SEED] [-g (god)] [-v (trace)] [-t MAX_SECONDS]
//
// The bot follows a route (routes.h): places to go to (it works out its own jumps), people to
// talk to, fights to fight. It's an ordinary player: quick enough, but it gets hit.

#include <getopt.h>
#include "game.h"

int sim_verbose;
long sim_vert_bytes;
#define DT (1.0f / 25)

// ---------------------------------------------------------------- routes

typedef struct { char op; float x, y, z; const char *id; } step_t;
#define G(x, y, z) { 'G', x, y, z, NULL }            // go there
#define M(x, y, z) { 'M', x, y, z, NULL }            // onto the moving platform that starts near there
#define P(x, y, z) { 'P', x, y, z, NULL }            // into the wormhole there
#define X(x, y, z) { 'X', x, y, z, NULL }            // cheat: put there
#define T(id) { 'T', 0, 0, 0, id }                   // talk to
#define F(r) { 'F', r, 0, 0, NULL }                  // fight everything within r
#define W(id) { 'W', 0, 0, 0, id }                   // weld
#define SLAM(x, y, z) { 'S', x, y, z, NULL }         // ground-pound the pod there
#define CHASE(k) { 'C', k, 0, 0, NULL }              // catch every pickup of a kind
#define SNEAK() { 'N', 0, 0, 0, NULL }               // sneak up on Fluffernutter
#define PADS() { 'L', 0, 0, 0, NULL }                // the quantum tiles
#define DRIVE() { 'V', 0, 0, 0, NULL }               // drive till the chapter's won
#define UP(x, y, z) { 'U', x, y, z, NULL }           // be blown up the vent there, past z
#define WAIT(s) { 'Z', s, 0, 0, NULL }
#include "routes.h"

static const step_t *route;
static int nsteps, cur;
static float step_t0, clock_, wait_t;
static bool trace;
static vec3 last_pos;
static bool expect_jump;
static int spins, hurts, falls, respawns, stuck_skips;
static float fire_wait, react, lost;

static body_t *B(void) { return &player.body; }

static void move_to(controls_t *c, vec3 wish)
{
    vec3 f = yaw_vec(cams[0].yaw), r = yaw_vec(cams[0].yaw + 90);
    c->move_x = vdot(wish, r);
    c->move_y = vdot(wish, f);
    float l = sqrtf(sq(c->move_x) + sq(c->move_y));
    if (l > 1) { c->move_x /= l; c->move_y /= l; }
}

static bool floor_at(vec3 p, float below)
{
    float z, feet = body_feet(B());
    return w_floor(V(p.x, p.y, 0), 15, feet - below, feet + 40, &z) >= 0;
}

static bool blocked(vec3 dir)
{
    vec3 f = vmad(V(B()->pos.x, B()->pos.y, body_feet(B())), dir, 45), n;
    return w_push(&f, B()->radius, B()->half * 2, 35, &n) >= 0;
}

// Toward t, over whatever's in the way
static void steer(controls_t *c, vec3 t, bool careful)
{
    body_t *b = B();
    vec3 to = vsub(t, b->pos);
    float d = vlen2d(to), feet = body_feet(b);
    vec3 dir = vnorm2d(to);
    float dz = t.z - feet;
    if (!b->falling) {
        float sp = body_speed2d(b);
        float mag = d < 120 ? 0.45f : d < 260 ? 0.75f : 1;
        bool floor = true;
        for (float k = 30; k <= 60 + sp * 0.09f && k < d + 20; k += 25) floor &= floor_at(vmad(b->pos, dir, k), 45);
        bool gap = !floor && !(dz < -70 && d < 260);
        if (gap && dz < -60) {
            // a way down: does it land on something, or go off the world?
            float z;
            if (w_floor(vmad(b->pos, dir, 100), 10, feet - 2500, feet, &z) >= 0 && z > t.z - 60) gap = false;
        }
        bool wall = blocked(dir) && d > 40;
        bool up = dz > 45 && d < 420;
        if (gap || wall || up) {
            float reach = (dz > 260 ? 420 : dz > 150 ? 620 : dz > 0 ? 780 : 880) * maxf(1, powf(2.4f / b->gravity, 0.7f));
            if ((gap || up) && d > reach && !wall && gap) {
                if (careful) { move_to(c, V(0, 0, 0)); return; }   // (a platform coming: wait for it)
            }
            if (dz < 380) c->jump = c->jump_held = true;
        }
        move_to(c, vmul(dir, mag));
        return;
    }
    float g = 980 * b->gravity, vz = b->vel.z, h = feet - t.z;
    float disc = vz * vz + 2 * g * h, T = disc > 0 ? (vz + sqrtf(disc)) / g : 0;
    c->jump_held = vz > 0;
    bool high = disc <= 0, far_ = d > 690 * T + 50 && d > 110;
    if ((high || far_) && !player.double_used && vz < 80 && !player.pounce) c->jump = true;
    else if (far_ && !high && player.double_used && !player.pounce_used && d > 430 && d > 690 * T + 200 && vz < -250) c->attack = true;
    // the speed that gets there as it lands, whatever it's doing now
    vec3 want = vmul(to, 1 / maxf(T, 0.18f));
    want.z = 0;
    float l = vlen(want);
    if (l > 720) want = vmul(want, 720 / l);
    vec3 err = vsub(want, V(b->vel.x, b->vel.y, 0));
    l = vlen(err);
    move_to(c, l > 5 ? vmul(err, 1 / maxf(l, 150)) : V(0, 0, 0));
}

static void press(bool *b, float every)
{
    if (fire_wait <= 0) { *b = true; fire_wait = every; }
}

static bool fight_skip = true;
// Anyone within r to fight? (true: fighting)
static bool fight(controls_t *c, float r)
{
    body_t *b = B();
    enemy_t *e = NULL;
    float best = r;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *k = &enemies[i];
        if (!k->alive || k->dead) continue;
        float d = vdist(k->body.pos, b->pos);
        if (k->shielded) d += 5000;
        if (k->type == EN_TURRET && (player.ammo == 0 ? k->body.pos.z - b->pos.z > 150 : false)) continue;
        if (d < best) { best = d; e = k; }
    }
    if (!e) return false;
    vec3 to = vsub(e->body.pos, b->pos), dir = vnorm2d(to);
    float d = vlen2d(to), gap = d - e->body.radius;
    // shockwaves: over them
    for (int i = 0; i < MAX_HAZARDS; i++) {
        hazard_t *h = &hazards[i];
        if (!h->alive || h->type != HZ_SHOCKWAVE) continue;
        float R = 100 + 800 * h->time, hd = vdist2d(h->pos, b->pos);
        if (hd > R && hd - R < 230 && !b->falling) c->jump = c->jump_held = true;
        if (b->falling) c->jump_held = true;
    }
    if (player.ammo > 0 && (gap > 350 || e->type == EN_TURRET || e->type == EN_ORB)) {
        move_to(c, vmul(dir, gap > 1500 ? 1 : 0.2f));
        if (gap > 2200 || w_ray(vadd(b->pos, V(0, 0, 20)), e->body.pos, 0, false) < 0.95f) { if (floor_at(vmad(b->pos, dir, 130), 60)) steer(c, V(e->body.pos.x, e->body.pos.y, body_feet(b)), true); else if (fight_skip) return false; return true; }
        if (e->type == EN_TURRET && fmodf(clock_, 0.9f) > 0.3f) {
            vec3 side = vmul(V(-dir.y, dir.x, 0), fmodf(clock_, 3.6f) < 1.8f ? 1 : -1);
            if (!floor_at(vmad(b->pos, side, 130), 60)) side = vmul(side, -1);
            if (floor_at(vmad(b->pos, side, 130), 60)) { move_to(c, side); return true; }
        }
        if (fabsf(delta_angle(b->yaw, vec_yaw(dir))) < 18) press(&c->attack, 0.75f);
        if (!floor_at(vmad(b->pos, dir, 100), 60)) move_to(c, vmul(dir, 0.02f));
        return true;
    }
    // about to be hit: back off, if quick enough (some of the time)
    if (e->state == ES_WINDUP && gap < 260 && react > 0.35f) { vec3 away = vmul(dir, -1); if (floor_at(vmad(b->pos, away, 120), 60)) { move_to(c, away); return true; } }
    if (gap < 110 && fabsf(to.z) < 190) {
        move_to(c, vmul(dir, 0.3f));
        if (fabsf(delta_angle(b->yaw, vec_yaw(dir))) < 60) press(&c->attack, 0.4f);
        return true;
    }
    if (to.z > 120 && gap < 420) {
        // up there: jump, and pounce at it
        if (!b->falling) c->jump = c->jump_held = true;
        else { c->jump_held = true; if (b->vel.z < 100 && !player.double_used && to.z > 60) c->jump = true; else if (fabsf(to.z) < 130) press(&c->attack, 0.4f); }
        move_to(c, dir);
        return true;
    }
    float ez;
    bool efloor = w_floor(e->body.pos, 10, e->body.pos.z - 400, e->body.pos.z, &ez) >= 0;
    if (!b->falling && !floor_at(vmad(b->pos, dir, 110), 200)) {
        // a ledge: over it if there's something the other side, else wait for it to come
        if (efloor && d < 800) { steer(c, V(e->body.pos.x, e->body.pos.y, ez), true); return true; }
        move_to(c, vmul(dir, -0.3f));
        return true;
    }
    steer(c, V(e->body.pos.x, e->body.pos.y, efloor ? ez : body_feet(b)), false);
    return true;
}

// ---------------------------------------------------------------- at the wheel

extern vec3 race_autopilot_target(int who);
bool sim_coop;
static void drive(controls_t *c, float t)
{
    body_t *b = B();
    vec3 target = b->pos;
    bool have = false, ram = false;
    if (race_active()) { target = race_autopilot_target(0); have = true; }
    else {
        float best = 1e9f;
        if (flyers_left() > 0) { vec3 p; if (space_target(b->pos, rot_vec(ride.pitch, b->yaw), 180, 60000, &p)) { target = p; have = true; best = 0; } }
        else if (ring_next() >= 0) { target = ring_pos(ring_next()); have = true; best = 0; }
        if (game.boss >= 0 && enemies[game.boss].alive && !enemies[game.boss].shielded) { target = enemies[game.boss].body.pos; have = true; best = 0; }
        for (int i = 0; i < MAX_GOALS && best > 0; i++) {
            goal_t *g = &goals[i];
            if (!g->alive || !g->active) continue;
            bool evac = !strcmp(g->id, "Evac");
            if (game.chapter == 18 && (evac != (ride.aboard >= 3 || game.p2_count + ride.aboard >= game.p2_goal))) continue;
            if (vdist2d(g->pos, b->pos) < best) { best = vdist2d(g->pos, b->pos); target = g->pos; have = true; }
        }
        for (int i = 0; i < MAX_ENEMIES; i++) {
            enemy_t *e = &enemies[i];
            if (e->alive && !e->dead && !e->shielded && vdist2d(e->body.pos, b->pos) < (have ? minf(best, 1500) : best)) { best = vdist2d(e->body.pos, b->pos); target = e->body.pos; have = ram = true; }
        }
        extern bool junk_nearest(vec3 p, vec3 *out);
        vec3 j;
        if ((best > 3000 || (game.chapter == 13 && game.boss < 0)) && junk_nearest(b->pos, &j)) { target = j; have = ram = true; }
        (void)ram;
    }
    if (!have) target = vadd(b->pos, vmul(yaw_vec(b->yaw + sinf(t) * 60), 1000));
    vec3 to = vsub(target, b->pos);
    // round the buildings
    if (ride.kind == RIDE_TRUCK && (1 - w_ray(vadd(b->pos, V(0, 0, 60)), V(target.x, target.y, b->pos.z + 60), 120, false)) * vlen2d(to) > 420) {
        float bd = 1e9f;
        vec3 tgt = target;
        for (int a = -75; a <= 75; a += 15)
            for (float len = 900; len <= 2700; len += 900) {
            vec3 q = vadd(b->pos, vmul(yaw_vec(vec_yaw(to) + a * 1.2f), len));
            if (w_ray(vadd(b->pos, V(0, 0, 60)), vadd(q, V(0, 0, 60)), 140, false) < 1) continue;
            float s = vdist2d(q, target) + fabsf(delta_angle(b->yaw, vec_yaw(vsub(q, b->pos)))) * 8;
            if (s < bd) { bd = s; tgt = q; }
        }
        to = vsub(tgt, b->pos);
    }
    float dy = delta_angle(b->yaw, vec_yaw(to));
    static float back_t, stuck;
    c->move_x = clampf(dy / 30, -1, 1);
    if (ride.kind == RIDE_ROCKET) {
        c->move_y = clampf(-(vec_pitch(to) - ride.pitch) / 25, -1, 1);
        // round the rocks
        vec3 p;
        extern bool space_rock_ahead(vec3 at, vec3 dir, float range, vec3 *out);
        if (space_rock_ahead(b->pos, rot_vec(ride.pitch, b->yaw), 1100, &p)) {
            float side = delta_angle(b->yaw, vec_yaw(vsub(p, b->pos)));
            c->move_x = side > 0 ? -1 : 1;
        }
        c->jump_held = fabsf(dy) < 14 && vlen(to) > 1200;
        c->attack_held = fabsf(dy) < 25 && flyers_left() > 0;
        c->crouch = player.ammo > 0 && fabsf(dy) < 12 && flyers_left() > 0 && fmodf(t, 1.2f) < DT;
        return;
    }
    stuck = fabsf(ride.k.speed) < 120 && game.chapter_time > 6 ? stuck + DT : 0;
    if (stuck > 0.8f) { back_t = 0.9f; stuck = 0; }
    if (back_t > 0) { back_t -= DT; c->attack_held = true; c->move_x = -c->move_x; return; }
    bool turn = fabsf(dy) > 70 && fabsf(ride.k.speed) > 700;
    c->jump_held = !turn;
    c->attack_held = turn;
    c->crouch = player.ammo > 0 && fmodf(t, 0.8f) < DT && fabsf(dy) < 30;
}

// ---------------------------------------------------------------- the route

static void next(void)
{
    if (trace) printf("  %6.1f  step %d (%c %.0f %.0f %.0f %s) done at %.0f %.0f %.0f  hp %d\n", game.chapter_time, cur, route[cur].op, route[cur].x, route[cur].y, route[cur].z,
                      route[cur].id ? route[cur].id : "", B()->pos.x, B()->pos.y, body_feet(B()), player.health);
    cur++;
    step_t0 = clock_;
    wait_t = 0;
}

static bool positional(char op) { return op == 'G' || op == 'M' || op == 'S'; }

static void play(controls_t *c)
{
    body_t *b = B();
    // out from under a laser, or a meteor
    for (int i = 0; i < MAX_HAZARDS && !riding(); i++) {
        hazard_t *h = &hazards[i];
        if (!h->alive || h->on || (h->type != HZ_LASER && h->type != HZ_METEOR) || vdist2d(h->pos, b->pos) > 270 || b->falling) continue;
        vec3 away = vnorm2d(vsub(b->pos, h->pos));
        if (vzero(away)) away = V(1, 0, 0);
        for (int k = 0; k < 8; k++) {
            vec3 d = yaw_vec(vec_yaw(away) + (k % 2 ? -1 : 1) * 25 * ((k + 1) / 2));
            if (floor_at(vmad(b->pos, d, 120), 80)) { move_to(c, d); return; }
        }
    }
    fire_wait -= DT;
    react += DT;
    if (react > 1) react = frand();
    // thrown back somewhere (a fall, a lost life): pick the route up again from there
    if (vdist(b->pos, last_pos) > 450 && !expect_jump && !riding()) {
        int best = cur;
        float bd = 1e9f;
        for (int i = cur; i >= 0 && i > cur - 40; i--) {
            if (i < nsteps && route[i].op == 'P') { if (vdist2d(V(route[i].x, route[i].y, 0), b->pos) < 2600) best = i; break; }
            if (i >= nsteps || !positional(route[i].op)) continue;
            float d = vdist(V(route[i].x, route[i].y, route[i].z), b->pos);
            if (d < bd - 100) { bd = d; best = i; }
        }
        if (trace) printf("  %6.1f  thrown back to %.0f %.0f %.0f: step %d -> %d\n", game.chapter_time, b->pos.x, b->pos.y, b->pos.z, cur, best);
        respawns++;
        // (what's between there and here that's been done already stays done: only the walking again)
        cur = best;
        step_t0 = clock_;
    }
    last_pos = b->pos;
    expect_jump = false;
    if (riding()) { drive(c, game.chapter_time); return; }
    if (player.cling) { c->jump = c->jump_held = fire_wait <= 0; if (fire_wait <= 0) fire_wait = 0.2f; return; }
    if (cur >= nsteps) { if (!fight(c, 3000)) { } return; }
    static bool settle;
    if (settle) { settle = b->falling; return; }
    const step_t *s = &route[cur];
    vec3 t = V(s->x, s->y, s->z);
    // something snapping at his heels: deal with it first
    static bool fighting;
    if (positional(s->op) && (!b->falling || fighting) && clock_ - step_t0 < 60) {
        fighting = fight(c, 420);
        if (fighting) return;
    }
    // fallen off the climb: back to the last place that can be got to from here
    if (positional(s->op) && !b->falling && s->z - body_feet(b) > 430) {
        lost += DT;
        if (lost > 1.2f) {
            int k = cur;
            while (k > 0 && route[k].op != 'P' && route[k].op != 'X' && (!positional(route[k].op) || route[k].z > body_feet(b) + 60)) k--;
            if (k < cur) {
                if (trace) printf("  %6.1f  fell to %.0f %.0f %.0f: step %d -> %d\n", game.chapter_time, b->pos.x, b->pos.y, body_feet(b), cur, k);
                falls++;
                cur = k;
                step_t0 = clock_;
            }
            lost = 0;
            return;
        }
    } else lost = 0;
    *c = (controls_t){ 0 };
    switch (s->op) {
    case 'X':
        player_place(vadd(t, V(0, 0, 60)), b->yaw);
        last_pos = b->pos;
        settle = true;
        next();
        return;
    case 'G': {
        steer(c, t, true);
        if (!b->falling && vdist2d(b->pos, t) < 85 && body_feet(b) - s->z > -110 && body_feet(b) - s->z < 180) next();
        break;
    }
    case 'U':
        // a steam vent, or a beam: up it
        if (b->falling && b->vel.z > 500 && vdist2d(b->pos, t) < 160) { wait_t += DT; if (body_feet(b) > s->z) next(); }
        else steer(c, V(t.x, t.y, body_feet(b)), true);
        break;
    case 'M': {
        int best = -1;
        float bd = 1e9f;
        for (int i = 0; i < MAX_MOVERS; i++)
            if (movers[i].alive && vdist(movers[i].start, t) < bd) { bd = vdist(movers[i].start, t); best = i; }
        if (best < 0) { next(); return; }
        mover_t *m = &movers[best];
        vec3 top = vadd(m->pos, V(0, 0, m->half.z));
        if (!b->falling && b->floor == m->shape) { next(); return; }
        // only when it's near enough to jump to
        float d = vdist2d(top, b->pos), dz = top.z - body_feet(b);
        shape_t *sh = w_dynamic(m->shape);
        bool there = sh && !(sh->flags & SF_OFF);
        if (m->move == MV_BLINK && fmodf(m->time, m->period) > m->period * 0.22f) there = false;   // (only when there's time)
        float far_ = maxf(1, powf(2.4f / b->gravity, 0.7f));
        if (!b->falling && (d > (dz > 150 ? 560 : 760) * far_ || dz > 330 * far_ || !there)) {
            vec3 dir = vnorm2d(vsub(top, b->pos));
            if (floor_at(vmad(b->pos, dir, 90), 45) && there) move_to(c, vmul(dir, 0.6f));
            break;
        }
        steer(c, top, false);
        break;
    }
    case 'P':
        if (vdist2d(b->pos, t) > 1000 && s->id == NULL && clock_ - step_t0 > 0.2f && wait_t > 0) { next(); return; }
        wait_t = vdist2d(b->pos, t) < 260 ? 1 : wait_t;
        expect_jump = true;
        steer(c, t, true);
        break;
    case 'T': {
        int n = find_npc(s->id);
        if (n < 0) { next(); return; }
        if (vdist2d(npcs[n].pos, b->pos) < 190 && !b->falling) { if (player.interact == n) { press(&c->attack, 0.3f); next(); return; } }
        steer(c, vsub(npcs[n].pos, V(0, 0, npcs[n].half)), true);
        break;
    }
    case 'F':
        if (!fight(c, s->x)) { if (wait_t < 3.2f) wait_t += DT; else next(); }
        else wait_t = 0;
        break;
    case 'W': {
        repair_t *r = NULL;
        for (int i = 0; i < MAX_REPAIRS; i++) if (repairs[i].alive && !strcmp(repairs[i].id, s->id)) r = &repairs[i];
        if (!r || r->fixed) { next(); return; }
        if (repair_near() == r && !b->falling) { c->attack_held = true; if (!r->enabled) next(); }
        else steer(c, vadd(r->pos, V(0, 0, 0)), true);
        break;
    }
    case 'S': {
        pod_t *p = NULL;
        for (int i = 0; i < MAX_PODS; i++) if (pods[i].alive && !pods[i].loose && vdist(pods[i].pos, t) < 300) p = &pods[i];
        if (!p) { next(); return; }
        vec3 top = vadd(p->pos, V(0, 0, 232));
        if (vdist2d(top, b->pos) < 90 && b->falling && body_feet(b) > top.z + 20) c->crouch = true;
        else if (vdist2d(top, b->pos) < 95 && !b->falling && body_feet(b) > top.z - 60) c->jump = c->jump_held = true;
        else steer(c, top, false);
        break;
    }
    case 'C': {
        pickup_t *best = NULL;
        float bd = 1e9f;
        for (int i = 0; i < MAX_PICKUPS; i++)
            if (pickups[i].alive && pickups[i].active && pickups[i].type == (int)s->x && vdist(pickups[i].pos, b->pos) < bd) { bd = vdist(pickups[i].pos, b->pos); best = &pickups[i]; }
        if (!best || ((int)s->x == PK_AMMO && player.ammo >= 12)) { next(); return; }
        float z = body_feet(b);
        w_floor(best->pos, 20, best->pos.z - 500, best->pos.z + 60, &z);
        vec3 pt = best->pos;
        pt.z = z;
        steer(c, pt, true);
        if (best->pos.z - body_feet(b) > 130 && vdist2d(best->pos, b->pos) < 150 && !b->falling) c->jump = c->jump_held = true;
        break;
    }
    case 'N': {
        int f = find_npc("Fluff");
        if (f < 0) { next(); return; }
        vec3 p = npcs[f].pos;
        float d = vdist2d(p, b->pos);
        steer(c, vsub(p, V(0, 0, npcs[f].half)), true);
        if (d < 900) { c->crouch_held = true; c->jump = false; }
        if (d < 230) { c->move_x = c->move_y = 0; c->crouch_held = true; }
        break;
    }
    case 'L': {
        // brute force: which tiles to step on
        if (game.pads_solved) { next(); return; }
        bool lit[9];
        int at[9];
        for (int i = 0; i < MAX_PADS; i++) if (pads[i].alive && pads[i].index >= 0 && pads[i].index < 9) { lit[pads[i].index] = pads[i].lit; at[pads[i].index] = i; }
        int best = -1, bn = 99;
        for (int m = 0; m < 512; m++) {
            bool l[9];
            memcpy(l, lit, sizeof l);
            for (int i = 0; i < 9; i++) if (m >> i & 1) {
                int r = i / 3, q = i % 3;
                l[i] ^= 1; if (r > 0) l[i - 3] ^= 1; if (r < 2) l[i + 3] ^= 1; if (q > 0) l[i - 1] ^= 1; if (q < 2) l[i + 1] ^= 1;
            }
            bool all = true;
            for (int i = 0; i < 9; i++) all &= l[i];
            if (all && __builtin_popcount(m) < bn) { bn = __builtin_popcount(m); best = m; }
        }
        // jump from tile to tile: land on the wanted ones' middles only
        static int want = -1;
        if (want < 0 || !(best >> want & 1)) for (want = 0; want < 9 && !(best >> want & 1); want++) ;
        if (want >= 9) { want = -1; break; }
        vec3 p = pads[at[want]].pos;
        if (pads[at[want]].on && !b->falling) { c->jump = c->jump_held = true; break; }
        steer(c, p, false);
        if (!b->falling && vdist2d(b->pos, p) > 60) c->jump = c->jump_held = true;
        break;
    }
    case 'Z':
        wait_t += DT;
        if (wait_t > s->x) next();
        break;
    default: next(); break;
    }
    if (clock_ - step_t0 > (s->op == 'F' || s->op == 'N' ? 240 : 100)) {
        printf("  ch%d STUCK at step %d (%c %.0f %.0f %.0f %s): at %.0f %.0f %.0f\n", game.chapter, cur, s->op, s->x, s->y, s->z, s->id ? s->id : "", b->pos.x, b->pos.y, body_feet(b));
        stuck_skips++;
        for (int i = 0; i < MAX_ENEMIES; i++) {
            enemy_t *e = &enemies[i];
            if (e->alive && vdist(e->body.pos, b->pos) < 2500) printf("     enemy type %d hp %d state %d at %.0f %.0f %.0f ambush %d\n", e->type, e->hp, e->state, e->body.pos.x, e->body.pos.y, body_feet(&e->body), e->ambush);
        }
        if (positional(s->op)) { player_place(vadd(t, V(0, 0, 60)), b->yaw); last_pos = b->pos; }
        next();
    }
}

int main(int argc, char **argv)
{
    int seed = 1, o;
    float max_t = 1500;
    bool god = false;
    while ((o = getopt(argc, argv, "s:cgvVt:")) != -1) switch (o) {
        case 's': seed = atoi(optarg); break;
        case 'g': god = true; break;
        case 'c': sim_coop = coop.on = true; break;
        case 'v': trace = true; break;
        case 'V': sim_verbose = 1; break;
        case 't': max_t = atof(optarg); break;
    }
    int ch = optind < argc ? atoi(argv[optind]) : 1;
    setvbuf(stdout, NULL, _IOLBF, 0);
    srand(seed);
    settings.reached = NUM_CHAPTERS;
    tex_init();
    draw_init();
    render_init();
    hud_init();
    game_init();
    game.select_chapter = ch;
    route = routes[ch].steps;
    nsteps = routes[ch].n;
    bool started = false;
    int hp = MAX_HEALTH, lives = 9;
    sim_vert_bytes = 0;
    for (long f = 0; f < 25 * 3600; f++) {
        controls_t c = { 0 }, c2 = { 0 };
        clock_ += DT;
        if (game.state == GS_PLAYING) {
            if (!started) {
                started = true;
                last_pos = B()->pos;
                if (getenv("AMMO")) player.ammo = maxi(player.ammo, atoi(getenv("AMMO")));
            player.god = god;
                if (trace) printf("ch%d: level vertices %ld KB, catnip %d\n", ch, sim_vert_bytes / 1024, game.catnip_total);
            }
            static char msg[64];
            if (trace && strcmp(msg, game.message)) { strcpy(msg, game.message); printf("  %6.1f  \"%s\"\n", game.chapter_time, msg); }
            if (getenv("AMMO")) player.ammo = maxi(player.ammo, atoi(getenv("AMMO")));
            player.god = god || (cur < nsteps && route[cur].id && !strncmp(route[cur].id, "Riddle", 6));
            if (!player.down) play(&c);
            if (player.health < hp) {
                hurts += hp - player.health;
                if (trace) {
                    int n = 0; enemy_t *q = NULL; float bd = 1e9f;
                    for (int i = 0; i < MAX_ENEMIES; i++) if (enemies[i].alive && !enemies[i].dead) { n++; float d = vdist(enemies[i].body.pos, B()->pos); if (d < bd) { bd = d; q = &enemies[i]; } }
                    printf("  %6.1f  hurt (hp %d) at %.0f %.0f %.0f step %d; nearest of %d foes: type %d at %.0f state %d\n", game.chapter_time, player.health, B()->pos.x, B()->pos.y, body_feet(B()), cur, n, q ? q->type : -1, bd, q ? q->state : -1);
                }
            }
            hp = player.health;
            if (game.lives < lives && trace) printf("  %6.1f  LOST A LIFE (%d left) at %.0f %.0f %.0f step %d\n", game.chapter_time, game.lives, B()->pos.x, B()->pos.y, B()->pos.z, cur);
            lives = game.lives;
            static bool was_spin;
            if (ride.k.spin > 0 && !was_spin) spins++;
            was_spin = ride.k.spin > 0;
        } else if (game.state == GS_TITLE) {
            game.menu_index = 1;
            c.confirm = f % 10 == 9;
        } else if (game.state == GS_QUESTION) {
            if ((f % 20 == 5 || f % 20 == 10) && frand() < 0.5f) c.menu_dir = 2;
            c.confirm = f % 20 == 19;
        } else c.confirm = f % 6 == 5;
        if (getenv("DBG") && game.chapter_time > atof(getenv("DBG")) && game.chapter_time < atof(getenv("DBG")) + 4) printf("   . %.2f %.0f %.0f %.0f v %.0f %.0f %.0f %s mv %.1f %.1f j%d step %d\n", game.chapter_time, B()->pos.x, B()->pos.y, body_feet(B()), B()->vel.x, B()->vel.y, B()->vel.z, B()->falling ? "air" : "gnd", c.move_x, c.move_y, c.jump, cur);
        if (getenv("TOGGLE") && sim_coop && game.state == GS_PLAYING && f % 170 == 169) {
            // player 2 coming and going, and changing places
            static int n;
            n++;
            if (n % 3 == 0) coop.swap = !coop.swap;
            else coop_set(!coop.on);
        }
        if (game.state == GS_SELECT) c2.confirm = f % 7 == 6;
        if (sim_coop && leo_riding() && game.state == GS_PLAYING) {
            // player 2's bot: round the track, or after the next ring
            body_t *l = &buddies[coop.buddy].body;
            vec3 to = vsub(race_active() ? race_autopilot_target(1) : ring_next() >= 0 && flyers_left() == 0 ? ring_pos(ring_next()) : player.body.pos, l->pos);
            float dy = delta_angle(l->yaw, vec_yaw(to));
            c2.move_x = clampf(dy / 30, -1, 1);
            if (rides[1].kind == RIDE_ROCKET) c2.move_y = clampf(-(vec_pitch(to) - rides[1].pitch) / 25, -1, 1);
            c2.jump_held = fabsf(dy) < 60;
            c2.attack_held = rides[1].kind == RIDE_ROCKET && flyers_left() > 0;
            c2.crouch = f % 25 == 0;
        }
        // TOLEO=1: player 2 roams, Sparky keeps going to Leo's side, and losing lives
        static int warps, at_leo, at_check, bad;
        static float since = 99;
        static char where[160];
        static bool was_down, chose;
        if (getenv("TOLEO") && sim_coop && game.state == GS_PLAYING) {
            static float ang;
            if (f % 70 == 0) ang = frange(0, 2 * PI);
            if (!leo_riding()) { c2 = (controls_t){ .move_x = cosf(ang), .move_y = sinf(ang), .jump = frand() < 0.01f, .jump_held = true, .attack = frand() < 0.03f, .crouch = frand() < 0.01f }; }
            coop.health = MAX_HEALTH;
            if (f % 320 == 0) c.l = true;
            if (since < 2) { c = (controls_t){ 0 }; }
            if (f % 900 == 899) { player.god = false; player.invuln = 0; game.lives = 9; player_hurt(99, vadd(player.body.pos, V(50, 0, 0))); }
            if (player.down && game.down_timer > 1 && game.down_timer <= 1 + DT && frand() < 0.7f) c.l = true;
            was_down = player.down;
            chose = coop.to_leo || (was_down && c.l);
        }
        float cd0 = coop.to_leo_cd;
        game_update(&c, &c2, DT);
        if (getenv("TOLEO")) {
            since += DT;
            if (getenv("TR") && since < 2 && f % 5 == 0) printf("     %.2f sparky %.0f %.0f %.0f v %.0f %.0f %.0f floor %d hit %d down %d step %d\n", since, player.body.pos.x, player.body.pos.y, body_feet(&player.body), player.body.vel.x, player.body.vel.y, player.body.vel.z, player.body.floor, player.body.hit, player.down, cur);
            if (coop.to_leo_cd > cd0) {
                warps++; since = 0;
                { float z = -9999; vec3 p = player.body.pos, l = buddies[coop.buddy].body.pos; int id = w_floor(p, 10, p.z - 2000, p.z, &z); float z2 = -9999; w_floor(l, 10, l.z - 2000, l.z, &z2); snprintf(where, sizeof where, "sparky %.0f %.0f %.0f floor %.0f (%d), leo %.0f %.0f %.0f floor %.0f", p.x, p.y, body_feet(&player.body), z, id, l.x, l.y, body_feet(&buddies[coop.buddy].body), z2); }
                if (w_ray(buddies[coop.buddy].body.pos, player.body.pos, 0, false) < 1) { bad++; printf("   blocked from Leo: %s\n", where); }
            }
            if (was_down && !player.down) { if (chose && since == 0) at_leo++; else at_check++; }
            was_down = false;
            if (since < 2 && since > 0.05f && !riding() && player.body.pos.z < theme.kill_z + 50) { bad++; printf("   fell %.1f s after going to Leo: %s\n", since, where); since = 99; }
            static float end; end += DT;
            if (end > max_t - 0.1f) { printf("ch%d: went to Leo %d times; back from a lost life beside Leo %d, at the checkpoint %d; bad %d\n", ch, warps, at_leo, at_check, bad); return 0; }
        }
        if (game.state == GS_CLEAR || game.state == GS_GAMEOVER || (started && game.chapter_time > max_t)) break;
    }
    const char *how = game.state == GS_CLEAR ? "won" : game.state == GS_GAMEOVER ? "GAME OVER" : "ran out of time";
    printf("ch%-2d %-15s %3d:%02d  hurt %2d  lives lost %d  thrown back %d, fell %d  catnip %d/%d  boss %d%s\n", ch, how, (int)game.chapter_time / 60, (int)game.chapter_time % 60,
           hurts, 9 - game.lives, respawns, falls, game.catnip, game.catnip_total, game.boss >= 0 ? enemies[game.boss].hp : 0, stuck_skips ? "  (STUCK)" : "");
    if (race_active()) printf("     spun out %d times in %.0f s: every %.0f s\n", spins, game.chapter_time, game.chapter_time / maxi(1, spins));
    if (game.state != GS_CLEAR) printf("     at step %d of %d, %.0f %.0f %.0f; %s\n", cur, nsteps, B()->pos.x, B()->pos.y, body_feet(B()), objective());
    return game.state != GS_CLEAR || stuck_skips;
}

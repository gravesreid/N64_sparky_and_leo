// Everything that wants to hurt Sparky, as the Unreal version's AEnemy: swipe or pounce them, or
// land on their heads. Simple state machines: idle near home, chase when Sparky comes close,
// wind up, attack, recover. Chapter 10 adds the station's robot guards and Professor Whiskertron.

#include <t3d/t3d.h>
#include "game.h"
#include "draw.h"
#include "mesh.h"

enemy_t enemies[MAX_ENEMIES];

static void set_state(enemy_t *e, enemy_state s)
{
    e->state = s;
    e->state_time = 0;
    e->hit_this = false;
}

float enemy_top(const enemy_t *e) { return body_top(&e->body); }
bool enemy_is_boss(const enemy_t *e)
{
    return e->type == EN_MEATBALL || e->type == EN_CAPTAIN || e->type == EN_GUARDIAN || e->type == EN_PROFESSOR ||
           e->type == EN_CRUSHER || e->type == EN_MECH || e->type == EN_NULL;
}
// too heavy to be knocked about
static bool is_heavy(const enemy_t *e) { return enemy_is_boss(e) || e->type == EN_BRUTE; }
bool enemy_prickly(const enemy_t *e) { return e->type == EN_SPIKER; }
bool enemy_is_small(const enemy_t *e) { return !is_heavy(e) && e->type != EN_TURRET && e->type != EN_ORB; }
// how angry a boss is: 0, 1 past two thirds of its health, 2 past one third
static int third(const enemy_t *e) { return e->hp * 3 > e->max_hp * 2 ? 0 : e->hp * 3 > e->max_hp ? 1 : 2; }
// the big ones leap further and land harder; the chargers lower their heads and run at you
static bool is_giant(const enemy_t *e) { return e->type == EN_BRUTE || e->type == EN_GUARDIAN || e->type == EN_PROFESSOR || e->type == EN_MECH || e->type == EN_NULL || e->type == EN_CRUSHER; }
static bool is_chargy(const enemy_t *e) { return e->type == EN_BRUTE || e->type == EN_CAPTAIN || e->type == EN_PROFESSOR || e->type == EN_CRUSHER || e->type == EN_MECH || e->type == EN_NULL; }
static bool is_static(const enemy_t *e) { return e->type == EN_TURRET || e->type == EN_ORB; }
void enemy_set_leash(enemy_t *e, float r) { e->leash = r; }

bool enemy_close(vec3 p)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        const enemy_t *e = &enemies[i];
        if (e->alive && !e->dead && !is_static(e) && vdist(e->body.pos, p) < 380 + e->body.radius) return true;
    }
    return false;
}

static void set_capsule(enemy_t *e, float r, float half)
{
    // keep the feet where they are
    float feet = body_feet(&e->body);
    e->body.radius = r;
    e->body.half = half;
    e->body.pos.z = feet + half + 5;
    e->rig.base_z = -half;
}

// The Guardian of the Labyrinth wears three shapes: a great cat, a swordsman, a living hill of jelly
static void set_guardian_form(enemy_t *e, int form)
{
    static const enemy_kind acts[3] = { EN_MEATBALL, EN_PIRATEDOG, EN_BOGBLOB };
    static const creature_t looks[3] = { CR_MEATBALL, CR_CAPTAIN, CR_BOGBLOB };
    static const float radii[3] = { 72, 55, 105 }, halves[3] = { 74, 125, 100 }, scales[3] = { 1, 1.45f, 2.8f };
    e->form = form;
    e->act = acts[form];
    rig_build(&e->rig, looks[form], 0);
    e->rig.scale = scales[form];
    e->rig.tint = C3(1.15f, 0.85f, 1.35f);
    set_capsule(e, radii[form], halves[form]);
    e->body.max_speed = form == 1 ? 560 : 480;
    e->lunges = 0;
    e->charge = false;
    e->cooldown = 1;
    set_state(e, ES_CHASE);
}

// Professor Whiskertron changes his tactics as he weakens: lunges and slams, then the charge and
// his guards, then giant leaps under the station's laser fire
static void set_professor_form(enemy_t *e, int form)
{
    static const enemy_kind acts[3] = { EN_MEATBALL, EN_PIRATEDOG, EN_BOGBLOB };
    e->form = form;
    e->act = acts[form];
    e->body.max_speed = form == 1 ? 560 : 500;
    e->lunges = form == 1 ? 3 : 0;   // he opens his second shape with a charge
    e->charge = false;
    e->cooldown = 1;
    e->rig.tint = form == 2 ? C3(1.2f, 0.85f, 1.25f) : WHITE;
    set_state(e, ES_CHASE);
}

// Captain Crotch Sniffer's Mega Sniffer: charges, then charges and fires rockets, then giant
// leaps with rockets
static void set_mech_form(enemy_t *e, int form)
{
    static const enemy_kind acts[3] = { EN_PIRATEDOG, EN_PIRATEDOG, EN_BOGBLOB };
    e->form = form;
    e->act = acts[form];
    e->body.max_speed = form == 1 ? 620 : 520;
    e->lunges = 3;
    e->charge = false;
    e->cooldown = 1;
    e->fire_cd = 2;
    e->rig.tint = form == 0 ? C3(0.8f, 0.85f, 0.95f) : form == 1 ? C3(0.95f, 0.75f, 0.7f) : C3(1.1f, 0.6f, 0.55f);
    set_state(e, ES_CHASE);
}

// The Null: a great shadow-cat; slams, then charges under laser fire, then leaps
static void set_null_form(enemy_t *e, int form)
{
    static const enemy_kind acts[3] = { EN_MEATBALL, EN_PIRATEDOG, EN_BOGBLOB };
    e->form = form;
    e->act = acts[form];
    e->body.max_speed = form == 1 ? 600 : 500;
    e->lunges = form == 1 ? 3 : 0;
    e->charge = false;
    e->cooldown = 1.2f;
    e->fire_cd = 2;
    e->rig.tint = form == 0 ? C3(0.35f, 0.2f, 0.5f) : form == 1 ? C3(0.45f, 0.15f, 0.55f) : C3(0.6f, 0.2f, 0.7f);
    set_state(e, ES_CHASE);
}

enemy_t *spawn_enemy(enemy_kind type, vec3 feet, float yaw, int variant)
{
    enemy_t *e = NULL;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (!enemies[i].alive) { e = &enemies[i]; break; }
    if (!e) return NULL;
    *e = (enemy_t){ .alive = true, .type = type, .act = type, .home = feet, .leash = 1500, .aggro = 900, .wander_yaw = frange(0, 360) };
    body_init(&e->body, vadd(feet, V(0, 0, 40)), 40, 40);
    body_t *b = &e->body;
    b->max_accel = 2048;
    b->braking = 1500;
    b->air_control = 0.3f;
    b->gravity = theme.gravity;
    b->yaw = yaw;
    float r = 40, half = 40;
    switch (type) {
    case EN_BOGBLOB:
        r = 40; half = 36; e->max_hp = 2; b->max_speed = 300;
        rig_build(&e->rig, CR_BOGBLOB, variant);
        e->aggro = 800;
        break;
    case EN_ALLEYCAT:
        r = 32; half = 34; e->max_hp = 3; b->max_speed = 580;
        rig_build(&e->rig, CR_ALLEYCAT, variant);
        e->aggro = 2000; e->leash = 0;
        break;
    case EN_MEATBALL:
        r = 72; half = 74; e->max_hp = 22; b->max_speed = 520;
        rig_build(&e->rig, CR_MEATBALL, 0);
        e->aggro = 3000; e->leash = 0;
        break;
    case EN_CAPTAIN:
        r = 42; half = 88; e->max_hp = 30; b->max_speed = 500;
        rig_build(&e->rig, CR_CAPTAIN, 0);
        e->aggro = 4000; e->leash = 0;
        break;
    case EN_WRAITH:
        r = 32; half = 34; e->max_hp = 3; b->max_speed = 620;
        rig_build(&e->rig, CR_ALLEYCAT, variant);
        e->rig.tint = C3(0.55f, 1, 1.3f);
        e->aggro = 3000; e->leash = 0;
        break;
    case EN_PIRATEDOG:
        r = 36; half = 76; e->max_hp = 4; b->max_speed = 460;
        rig_build(&e->rig, CR_PIRATEDOG, variant);
        e->aggro = 1100;
        break;
    case EN_ROBOT:
        r = 36; half = 80; e->max_hp = 4; b->max_speed = 430;
        rig_build(&e->rig, CR_ROBOT, variant);
        e->aggro = 1100;
        break;
    case EN_GUARDIAN:
        e->max_hp = 30;
        e->hp = 30;
        e->aggro = 4000; e->leash = 0;
        b->pos = vadd(feet, V(0, 0, 74));
        set_guardian_form(e, 0);
        return e;
    case EN_PROFESSOR:
        r = 60; half = 60; e->max_hp = 28; b->max_speed = 520;
        rig_build(&e->rig, CR_WHISKERTRON, 0);
        e->aggro = 4000; e->leash = 0;
        b->pos = vadd(feet, V(0, 0, half));
        e->rig.base_z = -half;
        b->radius = r;
        b->half = half;
        e->hp = e->max_hp;
        set_professor_form(e, 0);
        return e;
    case EN_TURRET:
        r = 55; half = 85; e->max_hp = 5; b->max_speed = 0;
        rig_build(&e->rig, CR_TURRET, 0);
        e->aggro = 2400; e->leash = 0; e->fire_cd = frange(1, 2.5f);
        break;
    case EN_ORB:
        r = 55; half = 50; e->max_hp = 3; b->max_speed = 0;
        rig_build(&e->rig, CR_ORB, 0);
        e->aggro = 4500; e->leash = 0; e->fire_cd = frange(1, 3);
        break;
    case EN_CRUSHER:
        r = 115; half = 250; e->max_hp = 24; b->max_speed = 560;
        rig_build(&e->rig, CR_ROBOT, 0);
        e->rig.scale = 3.1f;
        e->rig.tint = C3(0.95f, 0.6f, 0.4f);
        e->aggro = 9000; e->leash = 0;
        break;
    case EN_SPIKER:
        r = 44; half = 40; e->max_hp = 2; b->max_speed = 320;
        rig_build(&e->rig, CR_BOGBLOB, variant);
        e->rig.scale = 1.15f;
        e->rig.tint = C3(1.5f, 0.45f, 0.3f);
        e->aggro = 900;
        break;
    case EN_GUNNER:
        r = 36; half = 76; e->max_hp = 3; b->max_speed = 400;
        rig_build(&e->rig, variant == BRUTE_ROBOT ? CR_ROBOT : CR_PIRATEDOG, 1);
        e->rig.tint = variant == BRUTE_ROBOT ? C3(0.7f, 0.8f, 1.4f) : C3(0.65f, 0.8f, 1.3f);
        e->aggro = 1800; e->fire_cd = frange(0.8f, 2);
        break;
    case EN_BRUTE: {
        static const creature_t looks[5] = { CR_PIRATEDOG, CR_ROBOT, CR_ALLEYCAT, CR_BOGBLOB, CR_ALLEYCAT };
        static const float rs[5] = { 62, 62, 68, 100, 68 }, hs[5] = { 125, 130, 72, 90, 72 }, sc[5] = { 1.65f, 1.65f, 2.1f, 2.5f, 2.1f };
        static const enemy_kind acts[5] = { EN_PIRATEDOG, EN_PIRATEDOG, EN_MEATBALL, EN_BOGBLOB, EN_MEATBALL };
        int k = clampi(variant, 0, 4);
        r = rs[k]; half = hs[k]; e->max_hp = 8; b->max_speed = 430;
        rig_build(&e->rig, looks[k], k == BRUTE_WRAITH ? 0 : 2);
        e->rig.scale = sc[k];
        e->rig.tint = k == BRUTE_WRAITH ? C3(0.5f, 0.9f, 1.4f) : k == BRUTE_BLOB ? C3(1.3f, 0.6f, 0.7f) : C3(1.2f, 0.75f, 0.65f);
        e->act = acts[k];
        e->aggro = 1600;
        e->lunges = 2;
        break;
    }
    case EN_DRONE:
        r = 40; half = 38; e->max_hp = 2; b->max_speed = 1e5f;
        rig_build(&e->rig, CR_ORB, 0);
        e->rig.scale = 0.75f;
        e->rig.tint = C3(1.4f, 0.6f, 0.4f);
        e->aggro = 2200; e->leash = 0; e->fire_cd = frange(1.2f, 2.5f);
        e->state_time = frand() * 6;
        break;
    case EN_MECH:
    case EN_NULL:
        r = type == EN_MECH ? 130 : 105; half = type == EN_MECH ? 300 : 175;
        e->max_hp = type == EN_MECH ? 44 : 54;
        rig_build(&e->rig, type == EN_MECH ? CR_CAPTAIN : CR_WHISKERTRON, 0);
        e->rig.scale = type == EN_MECH ? 3.4f : 2.8f;
        e->aggro = 9000; e->leash = 0;
        b->pos = vadd(feet, V(0, 0, half));
        e->rig.base_z = -half;
        b->radius = r;
        b->half = half;
        e->hp = e->max_hp;
        if (type == EN_MECH) set_mech_form(e, 0);
        else set_null_form(e, 0);
        return e;
    }
    e->hp = e->max_hp;
    if (type != EN_BRUTE) e->act = type == EN_CAPTAIN ? EN_PIRATEDOG : type == EN_SPIKER ? EN_BOGBLOB : type == EN_WRAITH ? EN_ALLEYCAT : type == EN_ROBOT || type == EN_CRUSHER ? EN_PIRATEDOG : type;
    if (is_static(e)) b->frozen = true;   // (turrets stand, orbs hang where they're put)
    b->radius = r;
    b->half = half;
    b->pos = vadd(feet, V(0, 0, half));
    e->rig.base_z = -half;
    return e;
}

void enemy_heal(enemy_t *e, int n)
{
    // the Guardian grows stronger (a wrong answer): back up, but not past its current shape's share
    int cap = e->type == EN_GUARDIAN || e->type == EN_PROFESSOR ? e->max_hp * (3 - e->form) / 3 : e->max_hp;
    e->hp = mini(e->hp + n, cap);
}

static void face_player(enemy_t *e, vec3 at, float dt, float rate)
{
    float want = vec_yaw(vsub(at, e->body.pos));
    e->body.yaw = fixed_turn(e->body.yaw, want, rate * dt);
}

// Co-op: go after whichever of them is nearer (and keep after them until the other is clearly nearer)
static body_t *pick_target(enemy_t *e)
{
    body_t *s = pawn_body(0), *l = pawn_body(1);
    if (!l) { e->target = 0; return s; }
    if (!s) { e->target = 1; return l; }
    float ds = vdist2d(s->pos, e->body.pos), dl = vdist2d(l->pos, e->body.pos);
    if (e->target == 0 && dl < ds - 200) e->target = 1;
    else if (e->target == 1 && ds < dl - 200) e->target = 0;
    return e->target ? l : s;
}

static void touch_damage(enemy_t *e)
{
    for (int i = 0; i < PAWNS; i++) {
        body_t *p = pawn_body(i);
        if (!p) continue;
        vec3 d = vsub(p->pos, e->body.pos);
        if (body_feet(p) > enemy_top(e) - 25) continue;   // on top of us: that's a stomp, not a bite
        if (vlen2d(d) < p->radius + e->body.radius + 12 && fabsf(d.z) < p->half + e->body.half) pawn_hurt(i, 1, e->body.pos);
    }
}

static sfx_t alert_sound(const enemy_t *e) { return e->type == EN_ROBOT || e->type == EN_CRUSHER ? SFX_BEEP : SFX_BARK; }

// Turrets and orbs: turn to face whoever's nearer, and fire when they've a clear shot
static void gun_think(enemy_t *e, body_t *T, float dt)
{
    body_t *b = &e->body;
    if (e->type == EN_ORB) b->pos.z = e->home.z + b->half + sinf(e->state_time * 2.2f) * 20;
    e->laser_t = maxf(0, e->laser_t - dt);
    if (!T) return;
    vec3 to = vsub(T->pos, b->pos);
    float dist = vlen(to);
    if (dist > e->aggro) return;
    b->yaw = fixed_turn(b->yaw, vec_yaw(to), (e->type == EN_ORB ? 120 : 80) * dt);
    e->fire_cd -= dt;
    if (e->fire_cd > 0 || fabsf(delta_angle(b->yaw, vec_yaw(to))) > 20) return;
    vec3 from = vadd(vmad(b->pos, yaw_vec(b->yaw), b->radius + 40), V(0, 0, e->type == EN_TURRET ? 20 : 0));
    if (w_ray(from, T->pos, 0, false) < 0.97f) { e->fire_cd = 0.5f; return; }
    vec3 lead = vadd(T->pos, vmul(V(T->vel.x, T->vel.y, 0), dist / 1600 * 0.5f));
    if (e->type == EN_TURRET) {
        shot_fire(SHOT_EROCKET, from, vnorm(vsub(lead, from)), 0);
        sfx_at(SFX_GUN, from, 1);
        e->fire_cd = frange(3, 4.4f);
    } else {
        shot_fire(SHOT_ELASER, from, vnorm(vsub(lead, from)), 0);
        sfx_at(SFX_ZAP, from, 0.8f);
        e->fire_cd = frange(1.8f, 2.8f);
    }
    e->laser_t = 0.3f;
}

// Drones: hover over whoever's nearer, shooting; now and then swoop
static void drone_think(enemy_t *e, body_t *T, float dt)
{
    body_t *b = &e->body;
    vec3 want = e->home;
    want.z += 220;
    e->laser_t = maxf(0, e->laser_t - dt);
    float rate = 1.6f, top = 480;
    if (T && vdist(T->pos, b->pos) < e->aggro) {
        float a = e->state_time * 50 + (float)(e - enemies) * 77;
        bool swoop = fmodf(e->state_time, 7) > 5.6f;
        want = swoop ? vadd(T->pos, V(0, 0, 10)) : vadd(vmad(T->pos, yaw_vec(a), 420), V(0, 0, 185 + sinf(e->state_time * 2.4f) * 35));
        if (swoop) { rate = 2.4f; top = 620; touch_damage(e); }
        b->yaw = fixed_turn(b->yaw, vec_yaw(vsub(T->pos, b->pos)), 200 * dt);
        e->fire_cd -= dt;
        if (!swoop && e->fire_cd <= 0) {
            vec3 from = vmad(b->pos, yaw_vec(b->yaw), b->radius + 20);
            if (w_ray(from, T->pos, 0, false) > 0.97f) {
                shot_fire(SHOT_ELASER, from, vnorm(vsub(T->pos, from)), -700);
                sfx_at(SFX_ZAP, from, 0.7f);
                e->laser_t = 0.3f;
            }
            e->fire_cd = frange(2.2f, 3.4f);
        }
    }
    vec3 v = vmul(vsub(want, b->pos), rate);
    float l = vlen(v);
    if (l > top) v = vmul(v, top / l);
    if (e->state == ES_HURT && e->state_time < 0.5f) return;   // (knocked back: let it fly)
    b->vel = vinterp(b->vel, v, dt, 5);
    b->falling = true;
    b->floor = -1;
}

// Gunners keep their distance, and sidle, and shoot
static void gunner_think(enemy_t *e, body_t *T, vec3 to_p, float dist, float dt)
{
    body_t *b = &e->body;
    vec3 dir = vnorm2d(to_p), side = V(-dir.y, dir.x, 0);
    if (sinf(e->home.x + game.chapter_time * 0.8f) < 0) side = vmul(side, -1);
    if (e->cooldown <= 0 && dist < 1500) {
        e->fire_cd -= dt;
        if (e->fire_cd <= 0) { set_state(e, ES_WINDUP); sfx_at(SFX_LASERWARN, b->pos, 0.5f); return; }
    }
    vec3 go = dist > 950 ? dir : dist < 480 ? vmul(dir, -1) : V(0, 0, 0);
    body_input(b, vnorm2d(vadd(go, vmul(side, 0.7f))), dist < 480 ? 1 : 0.7f);
}

static void think(enemy_t *e, float dt)
{
    body_t *b = &e->body;
    bool air = b->falling;
    vec3 me = b->pos;
    body_t *T = pick_target(e);
    if (is_static(e)) { gun_think(e, T, dt); return; }
    if (e->type == EN_DRONE) { drone_think(e, T, dt); return; }
    e->guard = maxf(0, e->guard - dt);
    // the Captain's pistol, once he's hurt
    if (T && e->type == EN_CAPTAIN && third(e) > 0 && !e->charge && playing()) {
        e->fire_cd -= dt;
        vec3 from = vadd(vmad(e->body.pos, yaw_vec(e->body.yaw), e->body.radius + 30), V(0, 0, 30));
        if (e->fire_cd <= 0 && vdist2d(T->pos, e->body.pos) > 350) {
            e->fire_cd = frange(1.4f, 2.4f);
            shot_fire(SHOT_ELASER, from, vnorm(vsub(T->pos, from)), -500);
            sfx_at(SFX_GUN, from, 0.8f);
        }
    }
    vec3 tp = T ? T->pos : player.body.pos;
    // the mech's rockets, the Null's lasers
    if (T && ((e->type == EN_MECH && e->form >= 1) || (e->type == EN_NULL && e->form >= 1)) && playing()) {
        e->fire_cd -= dt;
        if (e->fire_cd <= 0) {
            e->fire_cd = e->type == EN_MECH ? frange(3, 4.5f) : frange(2, 3);
            vec3 from = vadd(e->body.pos, V(0, 0, e->body.half * 0.6f));
            int n = e->type == EN_MECH ? 3 : 2;
            for (int k = 0; k < n; k++) {
                vec3 aim = vadd(T->pos, V(frange(-200, 200), frange(-200, 200), 0));
                shot_fire(e->type == EN_MECH ? SHOT_EROCKET : SHOT_ELASER, from, vnorm(vsub(aim, from)), 0);
            }
            sfx_at(e->type == EN_MECH ? SFX_GUN : SFX_ZAP, from, 1);
        }
    }
    vec3 to_p = vsub(tp, me);
    float dist = vlen2d(to_p);
    bool can_see = T && fabsf(to_p.z) < 450 && dist < e->aggro && (e->leash <= 0 || vdist2d(tp, e->home) < e->leash);

    if (e->act == EN_BOGBLOB || e->charge || ((e->state == ES_ATTACK || e->state == ES_LEAP) && e->act != EN_PIRATEDOG)) touch_damage(e);

    switch (e->state) {
    case ES_IDLE: {
        e->wander_time -= dt;
        if (e->wander_time <= 0) {
            e->wander_time = frange(1.5f, 3);
            e->wander_yaw = frange(0, 360);
        }
        vec3 dir = yaw_vec(e->wander_yaw);
        if (vdist2d(me, e->home) > 300) dir = vnorm2d(vsub(e->home, me));
        body_input(b, dir, 0.3f);
        b->yaw = fixed_turn(b->yaw, vec_yaw(dir), 200 * dt);
        if (can_see) {
            set_state(e, ES_CHASE);
            if (e->act == EN_PIRATEDOG) sfx_at(alert_sound(e), me, 1);
        }
        break;
    }
    case ES_CHASE:
        if (!can_see) { set_state(e, ES_IDLE); break; }
        face_player(e, tp, dt, 540);
        switch (e->act) {
        case EN_BOGBLOB:
            if (!air && e->cooldown <= 0) {
                bool giant = is_giant(e);
                body_launch(b, vadd(vmul(vnorm2d(to_p), giant ? minf(dist, 650) : 380), V(0, 0, giant ? 1100 : 700)), true, true);
                e->cooldown = giant ? 1.6f : frange(0.9f, 1.4f);
                sfx_at(SFX_BOING, me, 0.4f);
            }
            break;
        case EN_GUNNER: gunner_think(e, T, to_p, dist, dt); break;
        case EN_ALLEYCAT:
            body_input(b, vnorm2d(to_p), dist > 350 ? 1 : 0.4f);
            if (dist < 340 && e->cooldown <= 0 && !air) {
                set_state(e, ES_WINDUP);
                sfx_at(SFX_HISS, me, 0.7f);
            }
            break;
        case EN_PIRATEDOG: {
            if (dist > 150) body_input(b, vnorm2d(to_p), 1);
            bool chargy = is_chargy(e);
            if (chargy && e->lunges >= 3 && e->cooldown <= 0 && !air && dist < 1100) {
                // "Arrr-ROOO!" lowers his head and charges
                set_state(e, ES_WINDUP);
                e->charge = true;
                sfx_at(e->type == EN_PROFESSOR ? SFX_HISS : SFX_BARK, me, 1);
            } else if (dist < (chargy ? 230 : 200) && e->cooldown <= 0 && !air) {
                set_state(e, ES_WINDUP);
                sfx_at(e->type == EN_ROBOT ? SFX_DRONE : SFX_GROWL, me, 0.6f);
            }
            break;
        }
        case EN_MEATBALL:
            body_input(b, vnorm2d(to_p), dist > 500 ? 1 : 0.5f);
            if (e->cooldown <= 0 && !air) {
                if (e->lunges >= 2) {
                    set_state(e, ES_LEAP);
                    body_launch(b, vadd(vmul(vnorm2d(to_p), minf(dist, 700)), V(0, 0, 1500)), true, true);
                    sfx_at(SFX_GROWL, me, 1);
                } else if (dist < 520) {
                    set_state(e, ES_WINDUP);
                    sfx_at(SFX_HISS, me, 1);
                }
            }
            break;
        default: break;
        }
        break;
    case ES_WINDUP: {
        face_player(e, tp, dt, e->act == EN_MEATBALL ? 300 : 600);
        float wind = e->charge ? 0.65f : e->act == EN_MEATBALL ? 0.6f : e->act == EN_PIRATEDOG ? 0.38f : 0.45f;
        if (e->act == EN_GUNNER) {
            if (e->state_time > 0.55f) {
                vec3 from = vadd(vmad(b->pos, yaw_vec(b->yaw), b->radius + 35), V(0, 0, 25));
                vec3 lead = vadd(tp, vmul(T ? V(T->vel.x, T->vel.y, 0) : V(0, 0, 0), dist / 2000 * 0.4f));
                shot_fire(SHOT_ELASER, from, vnorm(vsub(lead, from)), -600);
                sfx_at(SFX_ZAP, from, 0.8f);
                e->fire_cd = frange(1.1f, 2);
                set_state(e, ES_CHASE);
                e->cooldown = 0.4f;
            }
            break;
        }
        if (e->state_time > wind) {
            set_state(e, ES_ATTACK);
            if (e->act == EN_ALLEYCAT || e->act == EN_MEATBALL || e->charge) {
                float speed = e->charge ? 1500 : e->act == EN_MEATBALL ? 1350 : 1050;
                body_launch(b, vadd(vmul(yaw_vec(b->yaw), speed), V(0, 0, 320)), true, true);
                sfx_at(SFX_SWIPE, me, 0.8f);
            }
        }
        break;
    }
    case ES_ATTACK:
        if (e->act == EN_PIRATEDOG && !e->charge) {
            // the cutlass comes down at 0.2 s
            if (!e->hit_this && e->state_time > 0.2f) {
                e->hit_this = true;
                sfx_at(SFX_SWIPE, me, 0.8f);
                float reach = e->type == EN_CAPTAIN || e->type == EN_PROFESSOR ? 260 : e->type == EN_GUARDIAN ? 300 : 210;
                if (e->rig.scale > 2) reach = 110 * e->rig.scale;
                for (int i = 0; i < PAWNS; i++) {
                    body_t *p = pawn_body(i);
                    if (!p) continue;
                    vec3 d = vsub(p->pos, me);
                    if (vlen2d(d) < reach && vdot(vnorm2d(d), yaw_vec(b->yaw)) > 0.2f && fabsf(d.z) < 160 + p->half - 44) pawn_hurt(i, 1, me);
                }
            }
            if (e->state_time > 0.45f) {
                set_state(e, ES_RECOVER);
                e->lunges++;
            }
        } else if (e->state_time > 0.3f && !air) {
            set_state(e, ES_RECOVER);
            if (e->charge) { e->charge = false; e->lunges = 0; }
            else e->lunges++;
        }
        break;
    case ES_RECOVER:
        if (e->state_time > (e->act == EN_MEATBALL ? 0.5f : 0.6f)) {
            float calm = enemy_is_boss(e) ? 1 - 0.3f * third(e) : 1;   // (the angrier, the quicker)
            e->cooldown = calm * (e->act == EN_MEATBALL ? 0.55f : frange(0.5f, 1.1f));
            set_state(e, ES_CHASE);
        }
        break;
    case ES_HURT:
        if (e->state_time > 0.45f && !air) {
            e->cooldown = maxf(e->cooldown, 0.2f);
            set_state(e, ES_CHASE);
        }
        break;
    case ES_LEAP:
        if (e->state_time > 3) set_state(e, ES_CHASE);   // never landed?
        break;
    case ES_DIZZY:
        if (fmodf(e->state_time, 0.5f) < dt) fx_spawn(FX_STARS, V(me.x, me.y, enemy_top(e) + 20), C3(1, 0.9f, 0.3f), 2);
        if (e->state_time > (enemy_is_boss(e) ? 2.2f - 0.4f * third(e) : 1.6f)) {
            e->cooldown = 0.4f;
            set_state(e, ES_CHASE);
        }
        break;
    }
}

static void landed(enemy_t *e)
{
    bool giant = is_giant(e);
    if (giant && e->act == EN_BOGBLOB && !e->dead && e->state == ES_CHASE) e->state = ES_LEAP;   // every giant hop lands with a shockwave
    if (e->state == ES_LEAP && !e->dead) {
        // SLAM. A ring of force rolls out across the floor: jump it
        vec3 feet = V(e->body.pos.x, e->body.pos.y, body_feet(&e->body));
        spawn_hazard(HZ_SHOCKWAVE, feet, V(0, 0, 0), 1, 0);
        fx_spawn(FX_POOF, feet, C3(0.9f, 0.8f, 0.6f), 3);
        sfx_at(SFX_GROUNDPOUND, feet, 1);
        shake_all(14);
        input_rumble(0.25f);
        e->lunges = 0;
        set_state(e, ES_DIZZY);
    }
}

static void enemy_die(enemy_t *e)
{
    if (e->dead) return;
    e->dead = true;
    e->hp = 0;
    e->body.frozen = true;
    fx_spawn(FX_POOF, e->body.pos, C3(0.9f, 0.9f, 1), enemy_is_boss(e) ? 3 : 1.2f);
    sfx_at(e->type == EN_ROBOT || e->type == EN_CRUSHER ? SFX_ROBOTHURT : is_static(e) || e->type == EN_DRONE ? SFX_EXPLOSION : SFX_POOF, e->body.pos, 1);
    if (is_static(e)) fx_spawn(FX_BURST, e->body.pos, C3(1, 0.6f, 0.2f), 2.5f);
    on_enemy_killed(e);
}

void enemy_take_hit(enemy_t *e, int damage, vec3 from, bool stomp)
{
    if (e->dead) return;
    if (e->shielded) {
        // (it shrugs it off: something else is protecting it)
        sfx_at(SFX_CLANG, e->body.pos, 0.8f);
        fx_spawn(FX_SPARKS, vadd(e->body.pos, V(0, 0, e->body.half * 0.5f)), C3(0.8f, 0.5f, 1), 2);
        e->flash = 0.4f;
        return;
    }
    if (is_heavy(e)) {
        // (it takes a moment to shake one off before the next does any good: no bouncing on its head)
        if (e->guard > 0) return;
        e->guard = e->state == ES_DIZZY ? 0.3f : enemy_is_boss(e) ? 0.6f : 0.4f;
    } else if (stomp && enemy_is_small(e)) damage = maxi(damage, 2);
    if (e->act == EN_MEATBALL && e->state == ES_DIZZY) damage *= 2;   // hit him while he's seeing stars
    e->hp -= damage;
    e->flash = 1;
    input_rumble(0.12f);
    if (e->type == EN_GUARDIAN && e->hp > 0) {
        int nf = third(e);
        if (nf != e->form) {
            set_guardian_form(e, nf);
            fx_spawn(FX_POOF, e->body.pos, C3(1, 0.85f, 0.4f), 4);
            sfx_at(SFX_PORTAL, e->body.pos, 1);
            on_guardian_shift(nf);
            return;
        }
    }
    if (e->type == EN_PROFESSOR && e->hp > 0) {
        int nf = third(e);
        if (nf != e->form) {
            set_professor_form(e, nf);
            fx_spawn(FX_BURST, e->body.pos, C3(0.85f, 0.55f, 1), 4);
            sfx_at(SFX_FORCEFIELD, e->body.pos, 1);
            on_professor_shift(nf);
            return;
        }
    }
    if ((e->type == EN_MECH || e->type == EN_NULL) && e->hp > 0) {
        int nf = third(e);
        if (nf != e->form) {
            if (e->type == EN_MECH) set_mech_form(e, nf);
            else set_null_form(e, nf);
            fx_spawn(FX_BURST, e->body.pos, e->type == EN_MECH ? C3(1, 0.6f, 0.2f) : C3(0.7f, 0.3f, 1), 5);
            sfx_at(e->type == EN_MECH ? SFX_EXPLOSION : SFX_PORTAL, e->body.pos, 1);
            if (e->type == EN_MECH) on_mech_shift(nf);
            else on_null_shift(nf);
            return;
        }
    }
    if (e->type == EN_MEATBALL && e->hp > 0 && third(e) > e->form) {
        // each time he's knocked down a peg, his gang come over the bars
        e->form = third(e);
        e->body.max_speed += 60;
        radio(WHO_MEATBALL, e->form == 1 ? "Lucky shot. Boys! Get in here!" : "Nobody. Beats. MEATBALL. Everybody in!");
        for (int s = 0; s < 1 + e->form; s++) {
            vec3 at = vmul(yaw_vec(e->body.yaw + 120 + s * 120), 600);
            at.z = 30;
            enemy_t *c = spawn_enemy(EN_ALLEYCAT, at, 0, s);
            if (c) fx_spawn(FX_POOF, at, C3(0.8f, 0.8f, 0.8f), 1.5f);
        }
        sfx(SFX_CHEER, 0.8f);
    }
    if (e->type == EN_CRUSHER && e->hp > 0 && third(e) > e->form) {
        e->form = third(e);
        e->body.max_speed += 70;
        radio(game.chapter == 13 ? WHO_CRUSHER : WHO_ROBOT, e->form == 1 ? "DAMAGE. DETECTED. SCRAPBOTS. ASSIST." : "CRITICAL. MAXIMUM. CRUSHING.");
        for (int s = 0; s < 3; s++) {
            vec3 at = vmad(e->body.pos, yaw_vec(e->body.yaw + 90 + s * 90), 700);
            at.z = body_feet(&e->body);
            enemy_t *c = spawn_enemy(EN_ROBOT, at, 0, s);
            if (c) { c->aggro = 9000; c->leash = 0; fx_spawn(FX_POOF, at, C3(0.8f, 0.6f, 0.4f), 2); }
        }
    }
    if (e->type == EN_CAPTAIN && e->hp > 0 && third(e) > e->form) {
        e->form = third(e);
        e->summoned = true;
        radio(WHO_CAPTAIN, e->form == 1 ? "Lads! LADS! Get this overgrown hamster off me!" : "Right! Out with me pistol! And more lads! ALL the lads!");
        for (int s = -1; s <= 1; s += 2) {
            vec3 at = vmad(e->body.pos, yaw_vec(e->body.yaw + 90 * s), 400);
            at.z = body_feet(&e->body);
            enemy_t *c = spawn_enemy(e->form == 2 ? EN_GUNNER : EN_PIRATEDOG, at, e->body.yaw, s > 0 && e->form < 2);
            if (c) { c->aggro = 4000; c->leash = 0; }
            fx_spawn(FX_POOF, at, C3(0.8f, 0.8f, 0.8f), 2);
        }
    }
    sfx_at(e->type == EN_ROBOT || e->type == EN_CRUSHER ? SFX_ROBOTHURT : is_static(e) ? SFX_CLANG : SFX_HIT, e->body.pos, 1);
    fx_spawn(FX_BURST, vadd(e->body.pos, V(0, 0, 20)), C3(1, 0.95f, 0.6f), 1.2f);
    if (e->hp <= 0) { enemy_die(e); return; }
    vec3 away = vnorm2d(vsub(e->body.pos, from));
    if (is_heavy(e)) {
        body_launch(&e->body, vmul(away, 250), true, false);
        if (e->state != ES_DIZZY && e->state != ES_LEAP) e->cooldown = maxf(e->cooldown, 0.3f);
        sfx_at(SFX_HISS, e->body.pos, 0.8f);
        return;
    }
    body_launch(&e->body, vadd(vmul(away, stomp ? 200 : 600), V(0, 0, stomp ? 0 : 350)), true, true);
    set_state(e, ES_HURT);
    if (e->act == EN_ALLEYCAT) sfx_at(SFX_HISS, e->body.pos, 0.6f);
    else if (e->type == EN_PIRATEDOG || e->type == EN_CAPTAIN) sfx_at(SFX_BARK, e->body.pos, 0.8f);
}

void enemies_update(float dt)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive) continue;
        e->flash = maxf(0, e->flash - dt * 4);
        if (e->dead) {
            e->dead_time += dt;
            if (e->dead_time > 0.4f) { e->alive = false; continue; }
            continue;
        }
        e->body.gravity = e->type == EN_DRONE ? 0 : theme.gravity;
        if (playing()) {
            e->state_time += dt;
            e->cooldown = maxf(0, e->cooldown - dt);
            think(e, dt);
            body_update(&e->body, dt);
            if (e->body.landed) landed(e);
        }
        if (body_feet(&e->body) < theme.kill_z) { enemy_die(e); continue; }   // fell off: counts as beaten
        pose_t p = { .speed = body_speed2d(&e->body), .air = e->body.falling, .vz = e->body.vel.z, .dizzy = e->state == ES_DIZZY };
        if (e->state == ES_WINDUP) {
            p.crouch = e->act == EN_PIRATEDOG || e->act == EN_GUNNER ? 0 : minf(1, e->state_time * 3) * 0.6f;
            if (e->act == EN_PIRATEDOG || e->act == EN_GUNNER) p.attack = minf(e->state_time / 0.38f, 1) * 0.4f;
        }
        if (e->state == ES_ATTACK)
            p.attack = e->act == EN_PIRATEDOG ? minf(0.4f + e->state_time / 0.4f * 0.6f, 1) : minf(e->state_time / 0.5f, 1);
        if (is_static(e) || e->type == EN_DRONE) p = (pose_t){ .attack = e->laser_t / 0.3f };
        rig_animate(&e->rig, dt, &p);
    }
    // pawns don't walk through each other
    if (!playing()) return;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *a = &enemies[i];
        if (!a->alive || a->dead) continue;
        for (int p = 0; p < PAWNS; p++) {
            body_t *pb = pawn_body(p);
            if (pb) body_separate(pb, &a->body, true, !is_static(a));
        }
        for (int k = i + 1; k < MAX_ENEMIES; k++) {
            enemy_t *b = &enemies[k];
            if (b->alive && !b->dead) body_separate(&a->body, &b->body, !is_static(a), !is_static(b));
        }
    }
}

void enemies_draw(const T3DViewport *vp, vec3 eye, float far)
{
    draw_mode(DRAW_MODEL);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive) continue;
        vec3 d = vsub(e->body.pos, eye);
        float r = e->rig.height * e->rig.scale + 50;
        if (vdot(d, d) > sq(far + r)) continue;
        T3DVec3 c = {{ e->body.pos.x * LEVEL_SCALE, e->body.pos.z * LEVEL_SCALE, e->body.pos.y * LEVEL_SCALE }};
        if (!t3d_frustum_vs_sphere(&vp->viewFrustum, &c, r * LEVEL_SCALE)) continue;
        rig_t *rg = &e->rig;
        float s = rg->scale;
        col3 t = rg->tint;
        if (e->dead) {
            rg->scale = s * maxf(0.01f, 1 - e->dead_time * 2.5f);
            rig_animate(rg, 0, &(pose_t){ 0 });
        }
        rg->tint = cmul3(t, w_model_tint(e->body.pos));
        rg->flash = e->flash;
        rg->flash_color = WHITE;
        rig_draw(rg, e->body.pos, e->body.yaw);
        rg->tint = t;
        rg->scale = s;
    }
}

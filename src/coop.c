// Co-op: a second player joins in, and one of them plays Leo (either one: they choose). He's no cat
// (no somersault, no velcro, no welder), but he's the most extraordinary average person in the
// galaxy: he runs and jumps (and flails for a little more height), swings his soup can,
// belly-flops in the air, and stomps heads.
//
// On foot they have a screen each (player 1's on top), so Leo's free to wander: L brings him back
// to Sparky's side, poof, and so does falling off the world. Knocked out, he's back three seconds
// later: only Sparky has the nine lives. L takes Sparky to Leo's side too, and, while he's down,
// chooses whether he comes back at the checkpoint or by Leo. In the vehicles they share a ride, and the screen.
//
// Everywhere in the game "the player" is Sparky and coop.pad is Leo's; which pad is whose is
// settled in game_update.
//
// In the chapters where Leo isn't tagging along (he's on the turret, at his post, in the crowd),
// a Leo to play joins Sparky; where the story's Leo is somebody to talk to, he rides along
// with the player's (so B at Leo still talks to him, and chapter 2's ending still happens).

#include "game.h"

coop_t coop = { .buddy = -1, .npc = -1 };

#define LEO_HALF 89.0f
#define PUNCH_TIME 0.32f
#define FLIP_TIME 0.55f
#define DOWN_TIME 3.0f

#ifdef DEV_COOP
#define PAD2() true   // (dev: the computer plays pad 2)
#elif defined(DEV_SIM)
extern bool sim_coop;
#define PAD2() sim_coop
#else
#define PAD2() input_plugged_port(1)
#endif

bool coop_driving(void)
{
    return coop.on && PAD2() && coop.buddy >= 0 && buddies[coop.buddy].alive;
}

#ifdef DEV_COOP
// dev: player 2's pad, played by the computer: roam around Sparky, jumping, swinging and flopping
void coop_autoplay(controls_t *c, float dt)
{
    static float t, ang;
    *c = (controls_t){ 0 };
    t += dt;
    if (game.state == GS_SELECT) c->confirm = fmodf(t, 1) < dt;
    if (leo_riding()) return;   // (ride.c's autopilot)
    if (!coop_driving()) return;
#if DEV_COOP == 2
    return;
#endif
    body_t *b = &buddies[coop.buddy].body;
    if (fmodf(t, 2.5f) < dt) ang = frange(0, 360);
    vec3 goal = vmad(player.body.pos, yaw_vec(ang), 350);
    vec3 dir = vnorm2d(vsub(goal, b->pos));
    if (vdist2d(goal, b->pos) < 120) dir = V(0, 0, 0);
    vec3 fwd = yaw_vec(cams[1].yaw), right = yaw_vec(cams[1].yaw + 90);
    c->move_y = vdot(dir, fwd);
    c->move_x = vdot(dir, right);
    c->jump = frand() < dt * 0.7f || (b->falling && b->vel.z < 0 && frand() < dt * 2);
    c->jump_held = true;
    c->attack = frand() < dt * 0.8f;
    c->crouch = b->falling && frand() < dt * 0.5f;
}
#endif

bool coop_active(void) { return coop.on && PAD2(); }
bool coop_swapped(void) { return coop.swap && coop_active(); }

// A screen each: whenever they're both on foot
bool coop_split(void)
{
    bool state = game.state == GS_PLAYING || game.state == GS_PAUSED || game.state == GS_CUTSCENE || game.state == GS_QUESTION;
    return state && coop_driving() && (!riding() || leo_riding()) && !player.attract && !player.cinematic;
}

bool coop_drives(int i) { return i == coop.buddy && coop_driving(); }

// part two's vehicles: player 2's Leo rides along, working the gun
bool coop_gunner(void) { return coop_active() && !leo_riding(); }

static buddy_t *leo(void) { return coop_driving() ? &buddies[coop.buddy] : NULL; }

// ---------------------------------------------------------------- the pawns (for enemies and hazards)

body_t *pawn_body(int i)
{
    if (i == 0) return player.down || player.attract ? NULL : &player.body;
    buddy_t *b = leo();
    return b && !coop.down ? &b->body : NULL;
}

void pawn_hurt(int i, int amount, vec3 from)
{
    if (i == 0) player_hurt(amount, from);
    else coop_hurt(amount, from);
}

void pawn_bounce(int i, float vz, bool reset)
{
    if (i == 0) player_bounce(vz, reset);
    else coop_bounce(vz, reset);
}

void pawn_zone_gravity(int i, float scale)
{
    if (i == 0) player_set_zone_gravity(scale);
    else coop.zone_time = 0.1f;   // (the distortions are all 0.3)
    (void)scale;
}

body_t *pawn_any(void)
{
    body_t *l = pawn_body(1);
    if (l && frand() < 0.5f) return l;
    return &player.body;
}

// ---------------------------------------------------------------- joining

static void tune(body_t *b, bool driven)
{
    if (driven) {
        b->max_speed = 680;
        b->max_accel = 2400;
        b->braking = 2800;
        b->friction = 8;
        b->jump_z = 740;
        b->jump_hold_max = 0.14f;
        b->air_control = 0.75f;
        b->rot_rate = 900;
        b->step = 30;
        b->walk_off_ledges = true;
    } else {
        // the computer's Leo, as spawn_buddy made him
        b->max_speed = 650;
        b->rot_rate = 600;
        b->walk_off_ledges = false;
        b->frozen = false;
    }
}

static void reset_state(void)
{
    coop.health = MAX_HEALTH;
    coop.down = false;
    coop.invuln = 0;
    coop.attack_time = coop.flip_time = coop.slam_time = coop.zone_time = coop.leash_time = coop.catch_cd = 0;
    coop.slam_state = 0;
    coop.double_used = coop.air_punch = false;
    coop.interact = -1;
    coop.ammo = 0;
    coop.fire_cd = 0;
    coop.to_leo = false;
    coop.to_leo_time = coop.to_leo_cd = coop.to_leo_hint = coop.to_leo_wait = 0;
}

// Find (or bring) a Leo for player 2 in this chapter
static void take_leo(void)
{
    if (coop.buddy >= 0 && buddies[coop.buddy].alive) return;
    coop.buddy = -1;
    if (riding()) {
        // part two's races and flights: a kart or a rocket of his own
        if (!rides_apart()) return;
        buddy_t *b = spawn_buddy(CR_LEO, player.body.pos, 0);
        if (!b) return;
        coop.buddy = b - buddies;
        ride_begin_leo();
        return;
    }
    for (int i = 0; i < MAX_BUDDIES; i++)
        if (buddies[i].alive && buddies[i].kind == CR_LEO) { coop.buddy = i; break; }
    if (coop.buddy < 0) {
        // the story's Leo: somebody to talk to rides along with player 2's; one who's only
        // standing about (manning the turret) steps away from it
        for (int i = 0; i < MAX_NPCS; i++) {
            npc_t *n = &npcs[i];
            if (!n->alive || n->rig.kind != CR_LEO || n->along) continue;
            shape_t *s = w_dynamic(n->shape);
            if (s) s->flags |= SF_OFF;
            // (riding along he's always at Sparky's side, so B would talk instead of swipe: he only
            // has something to say when a script says so, as chapter 2's does at the end)
            if (n->talk) { n->along = true; n->talk = false; coop.npc = i; }
            else n->alive = false;
            break;
        }
        vec3 P = player.body.pos;
        buddy_t *b = spawn_buddy(CR_LEO, vadd(vmad(P, yaw_vec(player.body.yaw + 90), -160), V(0, 0, LEO_HALF - player.body.half + 10)), -170);
        if (!b) return;
        coop.buddy = b - buddies;
        buddy_poof_to_sparky(b);   // (somewhere with a floor)
    }
    tune(&buddies[coop.buddy].body, true);
}

// Out of his kart (or rocket), and into Sparky's
void coop_leo_out(void)
{
    ride_end_leo();
    if (coop.buddy >= 0) buddies[coop.buddy].alive = false;
    coop.buddy = -1;
}

void coop_chapter_start(void)
{
    // (actors_clear has emptied the buddies and the people)
    coop.buddy = -1;
    coop.npc = -1;
    reset_state();
    if (coop.on && PAD2()) take_leo();
}

void coop_set(bool on)
{
    // (on again: pad 2 plugged in since the chapter started, and joining now)
    if (on == coop.on && (!on || coop_driving())) return;
    coop.on = on;
    bool in_chapter = game.state != GS_TITLE && game.state != GS_STORY && game.state != GS_END;
    if (on) {
        reset_state();
        if (in_chapter && PAD2()) {
            take_leo();
            if (coop.buddy >= 0) {
                buddy_t *b = &buddies[coop.buddy];
                fx_spawn(FX_BURST, b->body.pos, C3(0.6f, 0.8f, 1), 1.5f);
                b->rig.hidden = false;
            }
        }
        sfx(SFX_OBJECTIVE, 1);
    } else if (coop.buddy >= 0 && buddies[coop.buddy].alive) {
        if (riding()) { coop_leo_out(); return; }
        // back to the computer: he follows Sparky about as before
        buddy_t *b = &buddies[coop.buddy];
        tune(&b->body, false);
        b->rig.hidden = false;
        b->rig.flash = 0;
        if (coop.down) buddy_poof_to_sparky(b);
        coop.down = false;
    }
}

// ---------------------------------------------------------------- getting hurt

void coop_hurt(int amount, vec3 from)
{
    buddy_t *L = leo();
    if (!L || coop.invuln > 0 || coop.down || !playing() || player.god) return;
    body_t *b = &L->body;
    if (leo_riding() && race_active()) {
        // racing: a hit spins the kart out, nothing worse
        if (rides[1].k.spin > 0 || rides[1].k.spin_safe > 0) return;
        ride_hurt(1, from);
        coop.invuln = 1.2f;
        input_rumble_port(1, 0.25f);
        sfx_at(SFX_LEOHURT, b->pos, 0.8f);
        return;
    }
    coop.health = maxi(0, coop.health - amount);
    coop.invuln = 1.6f;
    coop.slam_state = 0;
    vec3 dir = vnorm2d(vsub(b->pos, from));
    if (vzero(dir)) dir = vmul(yaw_vec(b->yaw), -1);
    if (leo_riding()) ride_hurt(1, from);
    else body_launch(b, vadd(vmul(dir, 600), V(0, 0, 500)), true, true);
    L->rig.flash = 0.8f;
    input_rumble_port(1, 0.3f);
    sfx_at(coop.health > 0 ? SFX_LEOHURT : SFX_LEODOWN, b->pos, 1);
    if (coop.health <= 0) {
        // out cold: back in a moment, next to Sparky
        coop.down = true;
        coop.down_time = 0;
        fx_spawn(FX_STARS, vadd(b->pos, V(0, 0, b->half)), C3(1, 0.9f, 0.3f), 2);
        message("LEO'S SEEING STARS!", C3(0.6f, 0.8f, 1));
    }
}

void coop_bounce(float vz, bool reset)
{
    buddy_t *L = leo();
    if (!L) return;
    if (coop.slam_state == 1) coop.slam_state = 0;
    if (L->body.vel.z < vz) body_launch(&L->body, V(0, 0, vz), false, true);
    if (reset) { coop.double_used = false; coop.air_punch = false; }
}

static void back_at_sparky(buddy_t *L)
{
#ifdef DEV_COOP
    debugf("  leo poofs back to sparky (from %.0f %.0f %.0f)\n", L->body.pos.x, L->body.pos.y, L->body.pos.z);
#endif
    coop.slam_state = 0;
    coop.attack_time = coop.flip_time = 0;
    L->body.vel = V(0, 0, 0);
    L->body.frozen = false;
    buddy_poof_to_sparky(L);
}

// ---------------------------------------------------------------- Sparky to Leo's side

// (on foot or in the rockets; nobody skips a bit of a race)
bool coop_can_go_to_leo(void)
{
    return playing() && coop_split() && !coop.down && !player.cinematic && !race_active() && (!riding() || ride.kind == RIDE_ROCKET);
}

static bool in_the_air(const body_t *L) { return L->falling || coop.slam_state; }

bool coop_sparky_waits(float dt)
{
    if (!coop.to_leo || !coop_can_go_to_leo() || riding() || !in_the_air(&buddies[coop.buddy].body)) return false;
    coop.to_leo_wait += dt;
    return coop.to_leo_wait < 2;   // (only so long)
}

static void sparky_goes(void)
{
    if (coop.to_leo_time <= 0 || coop.to_leo_cd > 0 || player.down || !coop_can_go_to_leo()) return;
    body_t *L = &buddies[coop.buddy].body, *b = &player.body;
    bool flying = riding();
    if (!flying && in_the_air(L)) return;   // (once he's standing on something)
    coop.to_leo_time = coop.to_leo_hint = 0;
    coop.to_leo_cd = 1;
    player.welding = false;
    fx_spawn(FX_POOF, b->pos, C3(1, 0.8f, 0.9f), flying ? 2 : 1);
    player_place(flying ? vmad(L->pos, yaw_vec(L->yaw - 90), 320) : spot_beside(L, cams[1].yaw, b->half, 300), L->yaw);
    if (flying) {
        ride.pitch = rides[1].pitch;
        ride.k.speed = rides[1].k.speed;
    }
    fx_spawn(FX_POOF, b->pos, C3(1, 0.8f, 0.9f), flying ? 2 : 1);
    sfx_at(SFX_POOF, b->pos, 0.8f);
}

void coop_sparky(const controls_t *c, float dt)
{
    coop.to_leo_time = maxf(0, coop.to_leo_time - dt);
    coop.to_leo_cd = maxf(0, coop.to_leo_cd - dt);
    coop.to_leo_hint = maxf(0, coop.to_leo_hint - dt);
    if (!coop_can_go_to_leo()) { coop.to_leo = false; return; }
    if (player.down) {
        // out of it: where to come back to, the checkpoint or Leo
        if (c->l && game.lives > 0) { coop.to_leo = !coop.to_leo; sfx(SFX_SWIPE, 0.6f); }
        return;
    }
    if (c->l && vdist(player.body.pos, buddies[coop.buddy].body.pos) > (riding() ? 1500 : 300)) coop.to_leo_time = 2;
    sparky_goes();
}

void coop_sparky_back(void)
{
    coop.to_leo_time = coop.to_leo ? 4 : 0;
    coop.to_leo_cd = 0;
    coop.to_leo_hint = coop.to_leo ? 0 : 8;
    coop.to_leo_wait = 0;
    coop.to_leo = false;
    sparky_goes();
}

// ---------------------------------------------------------------- moves

static void swing(buddy_t *L)
{
    // the soup can: what's in front of him, about the height of his hands
    body_t *b = &L->body;
    vec3 fwd = yaw_vec(b->yaw);
    vec3 center = vmad(b->pos, fwd, 65);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive || e->dead || coop.hit_this_swing[i]) continue;
        vec3 ec = e->body.pos;
        if (vdist2d(ec, center) < 100 + e->body.radius && ec.z - e->body.half < b->pos.z + 60 && enemy_top(e) > body_feet(b) + 10) {
            coop.hit_this_swing[i] = true;
            enemy_take_hit(e, 1, b->pos, false);
            input_rumble_port(1, 0.1f);
            sfx_at(SFX_BOING, ec, 0.4f);
        }
    }
}

static void stomp(buddy_t *L)
{
    body_t *b = &L->body;
    if (b->vel.z > -80) return;
    vec3 F = pawn_feet(b);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive || e->dead) continue;
        float top = enemy_top(e);
        if (vdist2d(F, e->body.pos) < e->body.radius + 30 && F.z > top - 35 && F.z < top + 50) {
            bool flop = coop.slam_state == 2;
            if (enemy_prickly(e) && !flop) {
                coop_hurt(1, e->body.pos);
                coop_bounce(700, true);
                return;
            }
            enemy_take_hit(e, flop ? 3 : 1, b->pos, true);
            coop.slam_state = 0;
            coop_bounce(flop ? 1050 : 900, true);
            sfx_at(SFX_BOING, F, 0.8f);
            return;
        }
    }
}

static void belly_flop_lands(buddy_t *L)
{
    body_t *b = &L->body;
    coop.slam_state = 0;
    vec3 F = pawn_feet(b);
    sfx_at(SFX_GROUNDPOUND, F, 1);
    fx_spawn(FX_POOF, F, C3(0.9f, 0.85f, 0.75f), 1.6f);
    input_rumble_port(1, 0.15f);
    camera_shake(1, 4);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (e->alive && !e->dead && vdist2d(e->body.pos, F) < 220 && fabsf(e->body.pos.z - F.z) < 150) enemy_take_hit(e, 2, F, false);
    }
    // he can knock the boarding pods off too
    if (pods_try_slam(F)) coop_bounce(1000, true);
}

// In a vehicle of his own
static void leo_rides(buddy_t *L, float dt)
{
    body_t *b = &L->body;
    coop.invuln = maxf(0, coop.invuln - dt);
    coop.catch_cd = maxf(0, coop.catch_cd - dt);
    coop.interact = -1;
    ride_update(1, &coop.pad, dt);
    L->rig.hidden = false;
    if (!playing()) return;
    // back beside Sparky (or, in a race, on the track): when he's been knocked out, when he's fallen
    // miles behind, or with L
    coop.down_time += dt;
    bool up = coop.down && coop.down_time > DOWN_TIME;
    float d = vdist(player.body.pos, b->pos);
    bool call = rides[1].kind == RIDE_ROCKET && ((coop.pad.l && d > 1500 && coop.catch_cd <= 0) || d > 18000);
    if ((up || call) && !player.down) {
        if (up) { coop.down = false; coop.health = MAX_HEALTH; }
        coop.invuln = 2;
        coop.catch_cd = 2;
        if (race_active()) { race_fell(1); return; }
        fx_spawn(FX_POOF, b->pos, C3(0.8f, 0.8f, 1), 2);
        body_teleport(b, vmad(player.body.pos, yaw_vec(player.body.yaw + 90), 320));
        b->yaw = player.body.yaw;
        ride_placed(1);
        rides[1].pitch = ride.pitch;
        rides[1].k.speed = ride.k.speed;
        camera_place(1, b->pos, b->yaw);
        sfx_at(SFX_POOF, b->pos, 0.8f);
    }
}

void coop_buddy_update(buddy_t *L, float dt)
{
    if (leo_riding()) { leo_rides(L, dt); return; }
    body_t *b = &L->body;
    controls_t c = playing() ? coop.pad : (controls_t){ 0 };
    // the world's gravity, as Sparky has it (chapter 4's failing gravity), and its ice
    coop.zone_time = maxf(0, coop.zone_time - dt);
    b->gravity = player.base_gravity * (coop.zone_time > 0 ? 0.3f : 1);
    b->friction = lerpf(8, 0.5f, player.ice);
    b->braking = lerpf(2800, 200, player.ice);
    b->max_accel = lerpf(2400, 900, player.ice);
    L->talk_time = maxf(0, L->talk_time - dt);
    coop.catch_cd = maxf(0, coop.catch_cd - dt);
    coop.fire_cd = maxf(0, coop.fire_cd - dt);

    pose_t pose = { 0 };
    if (coop.down) {
        coop.down_time += dt;
        b->vel.x = b->vel.y = 0;
        if (!b->falling) b->frozen = true;
        else body_update(b, dt);
        if (coop.down_time > DOWN_TIME && playing() && !player.down) {
            coop.down = false;
            coop.health = MAX_HEALTH;
            coop.invuln = 2;
            L->rig.flash = 0;
            back_at_sparky(L);
        }
        pose.crouch = 0.9f;
        pose.dizzy = true;
        rig_animate(&L->rig, dt, &pose);
        L->rig.hidden = coop.down_time > 1.2f;   // (gone off to find Sparky)
        return;
    }
    coop.invuln = maxf(0, coop.invuln - dt);
    coop.attack_time = maxf(0, coop.attack_time - dt);
    coop.flip_time = maxf(0, coop.flip_time - dt);
    bool air = b->falling;
    bool control = playing() && !player.cinematic;

    // someone to talk to? (not himself)
    coop.interact = -1;
    if (control) {
        float best = 240;
        for (int i = 0; i < MAX_NPCS; i++) {
            npc_t *n = &npcs[i];
            if (!n->alive || !n->talk || n->along) continue;
            float d = vdist2d(n->pos, b->pos);
            if (d < best && fabsf(n->pos.z - b->pos.z) < 220) { best = d; coop.interact = i; }
        }
    }

    if (enemy_close(b->pos)) coop.interact = -1;
    vec3 fwd = yaw_vec(cams[1].yaw), right = yaw_vec(cams[1].yaw + 90);   // (his own camera's)
    vec3 wish = control ? vadd(vmul(fwd, c.move_y), vmul(right, c.move_x)) : V(0, 0, 0);
    float wish2 = vdot(wish, wish);

    if (coop.slam_state == 1) {
        // the belly flop: a moment's hang, arms out, then down like a sack of potatoes
        coop.slam_time += dt;
        b->vel = V(0, 0, 0);
        b->no_gravity = true;
        if (coop.slam_time > 0.18f) {
            coop.slam_state = 2;
            b->no_gravity = false;
            b->vel = V(0, 0, -2400);
        }
        body_update(b, dt);
    } else if (coop.slam_state == 2) {
        b->vel = V(0, 0, minf(b->vel.z, -2400));
        stomp(L);
        body_update(b, dt);
        if (!b->falling && coop.slam_state == 2) belly_flop_lands(L);
    } else {
        b->no_gravity = false;
        body_input(b, wish, 1);
        if (control && c.jump) {
            if (!air) {
                body_jump(b);
                sfx_at(SFX_JUMP, b->pos, 0.6f);
                coop.double_used = false;
                coop.air_punch = false;
            } else if (!coop.double_used) {
                // a flailing second jump: not a cat's somersault, but it gets him there
                coop.double_used = true;
                b->vel.z = 780;
                b->jump_hold = 0;
                if (wish2 > 0.1f) {
                    vec3 h = vmul(vnorm2d(wish), maxf(vlen2d(b->vel), 420));
                    b->vel.x = h.x;
                    b->vel.y = h.y;
                }
                coop.flip_time = FLIP_TIME;
                sfx_at(SFX_DOUBLEJUMP, b->pos, 0.7f);
            }
        }
        if (!c.jump_held) body_stop_jump(b);
        // B with a loaded bazooka: fire it
        if (control && c.attack && coop.ammo > 0 && !(coop.interact >= 0 && !air)) {
            if (coop.fire_cd <= 0) {
                if (wish2 > 0.1f) b->yaw = vec_yaw(wish);
                bazooka_fire(b, 0);
                coop.ammo--;
                coop.fire_cd = 0.55f;
                input_rumble_port(1, 0.12f);
            }
            c.attack = false;
        }
        // B: talk, or swing the soup can
        if (control && c.attack && coop.attack_time <= 0) {
            if (coop.interact >= 0 && !air) {
                npcs[coop.interact].talk_time = 3;
                on_talk(&npcs[coop.interact]);
            } else if (!air || !coop.air_punch) {
                coop.attack_time = PUNCH_TIME;
                coop.air_punch = air;
                memset(coop.hit_this_swing, 0, sizeof coop.hit_this_swing);
                if (wish2 > 0.1f) b->yaw = vec_yaw(wish);
                if (!air) body_launch(b, vmul(yaw_vec(b->yaw), 330), true, false);
                sfx_at(SFX_SWIPE, b->pos, 0.9f);
            }
        }
        if (control && c.crouch && air) {
            coop.slam_state = 1;
            coop.slam_time = 0;
            coop.flip_time = 0;
            coop.attack_time = 0;
            sfx_at(SFX_SWIPE, b->pos, 0.6f);
        }
        coop.crouching = control && c.crouch_held && !air;
        b->max_speed = coop.crouching ? 230 : 680;
        if (coop.attack_time > 0) swing(L);
        stomp(L);
        body_update(b, dt);
    }
    if (b->landed) {
        if (coop.slam_state == 0) sfx_at(SFX_LAND, pawn_feet(b), 0.5f);
        coop.flip_time = 0;
        coop.double_used = false;
        coop.air_punch = false;
    }
    // footsteps
    if (!b->falling && body_speed2d(b) > 150) {
        coop.step_time -= dt * body_speed2d(b) / 500;
        if (coop.step_time <= 0) {
            coop.step_time = 0.34f;
            sfx_at(SFX_FOOTSTEP, pawn_feet(b), 0.25f);
        }
    }

    if (playing() && !player.down) {
        // off the edge of the world: a paw, and back to Sparky
        if (body_feet(b) < theme.kill_z) {
            coop.health = maxi(1, coop.health - 1);
            sfx(SFX_LEOFALL, 1);
            input_rumble_port(1, 0.2f);
            back_at_sparky(L);
            coop.invuln = 1.5f;
        }
        // L: to Sparky's side (as soon as he's standing on something)
        if (c.l && vdist(player.body.pos, b->pos) > 300) coop.leash_time = 2;
        coop.leash_time = maxf(0, coop.leash_time - dt);
        if (coop.leash_time > 0 && coop.catch_cd <= 0 && !player.body.falling && !player.cling) {
            back_at_sparky(L);
            coop.catch_cd = 1;
            coop.leash_time = 0;
        }
    }

    pose.speed = body_speed2d(b);
    pose.air = b->falling;
    pose.vz = b->vel.z;
    pose.talk = L->talk_time;
    if (coop.attack_time > 0) pose.attack = 1 - coop.attack_time / PUNCH_TIME;
    if (coop.flip_time > 0) pose.flip = 1 - coop.flip_time / FLIP_TIME;
    pose.crouch = coop.slam_state == 1 ? 0.6f : coop.crouching ? 0.45f : 0;
    rig_animate(&L->rig, dt, &pose);
    L->rig.hidden = coop.invuln > 0 && fmodf(coop.invuln, 0.16f) < 0.06f;
    L->rig.flash = maxf(0, coop.invuln - 1.3f) * 2.5f;
    L->rig.flash_color = C3(1, 0.2f, 0.1f);
}

// Sparky at the wheel: a go-kart (with a sidecar for Leo), a monster truck (Leo in the bed) and a
// rocket fighter (Leo in the back seat). While he rides, player.body is the vehicle's: enemies,
// hazards, pickups and goals all see the vehicle where Sparky would be.
//
// Karts and trucks: A gas, B brake (and reverse), stick steers, R hops, Z fires a rocket (when
// the launcher has some). The rocket: the stick flies it (up dives, as a plane's), A boosts, B
// fires its lasers, Z a missile. Leo works the gun: in co-op, player 2's stick swings it round
// and B fires (soup cans from the kart and the truck, lasers from the rocket); otherwise he picks
// his own targets.

#include "p2draw.h"

ride_t rides[2];

const ktune_t tune_kart = { .max_speed = 1500, .accel = 1450, .brake = 2600, .reverse = 450, .drag = 0.55f, .steer = 150, .grip = 8.5f, .hop = 430, .wheel_r = 21 };
const ktune_t tune_truck = { .max_speed = 1350, .accel = 1050, .brake = 2100, .reverse = 520, .drag = 0.45f, .steer = 100, .grip = 4.5f, .hop = 950, .wheel_r = 72 };

#define SPARKY_HALF 44.0f

static rig_t leo_rig, passenger_rig;

bool rides_apart(void) { return ride.kind == RIDE_KART || ride.kind == RIDE_ROCKET; }
bool leo_riding(void) { return rides[1].kind != RIDE_NONE && coop_driving(); }

// whose is whose
static body_t *body_of(int who) { return who ? &buddies[coop.buddy].body : &player.body; }
static bool is_down(int who) { return who ? coop.down : player.down; }
static int *ammo_of(int who) { return who ? &coop.ammo : &player.ammo; }
static float leo_fire_t;   // (the throw, for his arm)

// ---------------------------------------------------------------- driving

void kart_drive(body_t *b, kstate_t *k, drive_t in, const ktune_t *t, float offroad, float dt)
{
    float maxs = t->max_speed * (1 - 0.5f * offroad) * (k->boost > 0 ? 1.4f : 1);
    k->boost = maxf(0, k->boost - dt);
    k->bonk += dt;
    k->spin_safe = maxf(0, k->spin_safe - dt);
    if (k->spin > 0) {
        // (once right round, and it's still pointing the way it was going: kart_twirl draws it)
        k->spin -= dt;
        in = (drive_t){ .steer = in.steer * 0.5f };
    }
    bool air = b->falling;
    if (!air) {
        if (in.gas > 0.05f) k->speed += t->accel * in.gas * dt * (k->speed < 0 ? 2.5f : 1) * (k->boost > 0 ? 1.6f : 1);
        if (in.brake > 0.05f) k->speed -= (k->speed > 0 ? t->brake : t->accel * 0.6f) * in.brake * dt;
        if (in.gas <= 0.05f && in.brake <= 0.05f) k->speed -= k->speed * minf(t->drag * dt, 1);
        if (k->spin > 0) k->speed -= k->speed * minf(1.4f * k->spin_len * dt, 1);   // (the longer the spin, the more it costs)
        if (k->speed > maxs) k->speed = maxf(maxs, k->speed - t->brake * 0.8f * dt);
        if (k->speed < -t->reverse) k->speed = -t->reverse;
        float sp = fabsf(k->speed);
        float turn = t->steer * in.steer * clampf(sp / 300, 0, 1) * (1.15f - 0.35f * clampf(sp / t->max_speed, 0, 1));
        b->yaw += (k->speed < 0 ? -turn : turn) * dt;
        // grip: the way it's going swings round to the way it points (less on ice)
        vec3 want = vmul(yaw_vec(b->yaw), k->speed);
        vec3 v = V(b->vel.x, b->vel.y, 0);
        float grip = t->grip * (1 - 0.72f * player.ice);
        v = vlerp(v, want, clampf(grip * dt, 0, 1));
        b->vel.x = v.x;
        b->vel.y = v.y;
        if (in.hop) {
            b->vel.z = t->hop;
            b->falling = true;
            b->floor = -1;
        }
    } else {
        b->yaw += t->steer * 0.3f * in.steer * dt;
    }
    k->wheel = finterp(k->wheel, in.steer * 25, dt, 12);
    // the wheels roll (no further in a frame than the eye can follow: past that they'd seem to stand
    // still, or turn backwards)
    k->turned = fmodf(k->turned + clampf(RAD2DEG(k->speed * dt / t->wheel_r), -48, 48), 360);
    float z0 = b->pos.z;
    bool was_air = b->falling;
    body_update(b, dt);
    if (!was_air) {
        // off the top of a ramp: it keeps the climb's speed (a jump)
        if (b->falling) b->vel.z = maxf(b->vel.z, k->ground_vz * 0.9f);
        else k->ground_vz = finterp(k->ground_vz, (b->pos.z - z0) / maxf(dt, 1e-3f), dt, 18);
    } else {
        k->ground_vz = 0;
    }
    // walls take the speed off
    vec3 fwd = yaw_vec(b->yaw);
    float along = b->vel.x * fwd.x + b->vel.y * fwd.y;
    if (b->hit >= 0 && !b->falling && fabsf(along) < fabsf(k->speed)) {
        if (fabsf(k->speed) - fabsf(along) > 400) k->bonk = 0;
        k->speed = along;
    }
    float tp = b->falling ? clampf(vec_pitch(b->vel) * 0.4f, -20, 20) : clampf(RAD2DEG(atan2f(k->ground_vz, maxf(fabsf(k->speed), 250))), -30, 30);
    k->pitch = finterp(k->pitch, tp, dt, 10);
    k->roll = finterp(k->roll, in.steer * clampf(fabsf(k->speed) / t->max_speed, 0, 1) * 7, dt, 6);
}

bool kart_spin(kstate_t *k, float seconds)
{
    if (k->spin > 0 || k->spin_safe > 0) return false;
    k->spin = k->spin_len = seconds;
    k->spin_safe = seconds + 4;
    return true;
}

// how far round a spin-out it is, for drawing
static float kart_twirl(const kstate_t *k) { return k->spin > 0 ? 360 * (1 - k->spin / maxf(k->spin_len, 0.1f)) : 0; }

// ---------------------------------------------------------------- getting in and out

// a body that's a vehicle's
static void vehicle_body(body_t *b, ride_kind kind)
{
    float feet = body_feet(b);
    float r = kind == RIDE_TRUCK ? 135 : kind == RIDE_ROCKET ? 85 : 70;
    float h = kind == RIDE_TRUCK ? 100 : kind == RIDE_ROCKET ? 55 : 45;
    b->radius = r;
    b->half = h;
    b->pos.z = feet + h + 5;
    b->max_speed = 1e5f;
    b->max_accel = 0;
    b->braking = 0;
    b->friction = 0;
    b->air_control = 0;
    b->orient_to_move = false;
    b->no_gravity = false;
    b->frozen = false;
    b->step = kind == RIDE_TRUCK ? 75 : 34;
    b->walk_off_ledges = true;
    b->gravity = kind == RIDE_ROCKET ? 0 : player.base_gravity;
}

void ride_begin(ride_kind kind)
{
    ride = (ride_t){ .kind = kind, .leo = true, .boost_meter = 1 };
    vehicle_body(&player.body, kind);
    player.rig.base_z = -SPARKY_HALF;
    rig_build(&leo_rig, CR_LEO, 0);
    leo_rig.base_z = -89;
    if (kind == RIDE_TRUCK) {
        rig_build(&passenger_rig, CR_LOCAL, 1);   // (chapter 18's rescued citizens, in the bed)
        passenger_rig.base_z = -passenger_rig.height * 0.5f;
    }
}

void ride_begin_leo(void)
{
    if (!rides_apart() || coop.buddy < 0) return;
    rides[1] = (ride_t){ .kind = ride.kind, .boost_meter = 1 };
    body_t *b = body_of(1), *p = &player.body;
    vehicle_body(b, ride.kind);
    if (race_active()) race_join();
    else {
        body_teleport(b, vmad(p->pos, yaw_vec(p->yaw + 90), 320));
        b->yaw = p->yaw;
        rides[1].pitch = ride.pitch;
    }
    camera_place(1, b->pos, b->yaw);
    cams[1].live = false;   // (ride_camera starts it off)
}

void ride_end_leo(void) { rides[1] = (ride_t){ 0 }; }

void ride_end(void)
{
    ride_end_leo();
    if (!riding()) return;
    ride.kind = RIDE_NONE;
    body_t *b = &player.body;
    float feet = body_feet(b);
    b->radius = 36;
    b->half = SPARKY_HALF;
    b->pos.z = feet + SPARKY_HALF + 5;
    b->max_speed = 720;
    b->max_accel = 2600;
    b->braking = 3000;
    b->friction = 8;
    b->air_control = 0.8f;
    b->orient_to_move = true;
    b->rot_rate = 1100;
    b->step = 30;
    b->gravity = player.base_gravity;
    sound_engine(0, 1);
}

void ride_placed(int who)
{
    ride_t *R = &rides[who];
    R->k = (kstate_t){ 0 };
    R->pitch = 0;
    R->boost_meter = 1;
    body_of(who)->vel = V(0, 0, 0);
}

void ride_hurt(int who, vec3 from)
{
    ride_t *R = &rides[who];
    body_t *b = body_of(who);
    switch (R->kind) {
    case RIDE_KART: kart_spin(&R->k, 0.7f); break;
    case RIDE_TRUCK:
        R->k.speed *= 0.5f;
        body_launch(b, vadd(vmul(vnorm2d(vsub(b->pos, from)), 300), V(0, 0, 350)), false, true);
        break;
    case RIDE_ROCKET:
        R->k.speed *= 0.55f;
        R->pitch = clampf(R->pitch + frange(-20, 20), -60, 60);
        b->yaw += frange(-25, 25);
        break;
    default: break;
    }
}

// ---------------------------------------------------------------- Leo at the gun

static vec3 seat_leo(void)
{
    switch (ride.kind) {
    case RIDE_KART: return V(-5, 92, 30);
    case RIDE_TRUCK: return V(-115, 0, 210);
    case RIDE_ROCKET: return V(-35, 0, 28);
    default: return V(0, 0, 0);
    }
}
static vec3 seat_sparky(void)
{
    switch (ride.kind) {
    case RIDE_KART: return V(-22, 0, 30);
    case RIDE_TRUCK: return V(10, -20, 205);
    case RIDE_ROCKET: return V(40, 0, 32);
    default: return V(0, 0, 0);
    }
}

static xf_t ride_xf(int who)
{
    const ride_t *R = &rides[who];
    const body_t *b = body_of(who);
    if (R->kind == RIDE_ROCKET) return xf_rot(b->pos, R->pitch, b->yaw, R->k.roll);
    return xf_rot(V(b->pos.x, b->pos.y, body_feet(b)), R->k.pitch, b->yaw + kart_twirl(&R->k), R->k.roll);
}

static void gunner(float dt)
{
    if (!ride.leo || leo_riding()) return;   // (he's in his own)
    ride.gun_cd -= dt;
    leo_fire_t = maxf(0, leo_fire_t - dt);
    body_t *b = &player.body;
    xf_t x = ride_xf(0);
    vec3 at = xf_point(&x, vadd(seat_leo(), V(0, 0, ride.kind == RIDE_ROCKET ? 60 : 90)));
    float pitch = ride.kind == RIDE_ROCKET ? ride.pitch : 0;
    bool fire = false;
    if (coop_gunner()) {
        const controls_t *p = &coop.pad;
        if (playing()) {
            ride.gun_yaw = clampf(ride.gun_yaw + p->move_x * 170 * dt, -120, 120);
            if (p->recenter) ride.gun_yaw = 0;
            fire = p->attack_held;
        }
    } else if (playing()) {
        // the computer's Leo: the nearest thing in front, now and then
        vec3 t;
        float range = ride.kind == RIDE_ROCKET ? 4000 : 2400;
        if (aim_target(at, rot_vec(pitch, b->yaw), 75, range, &t)) {
            float want = clampf(delta_angle(b->yaw, vec_yaw(vsub(t, at))), -110, 110);
            ride.gun_yaw = fixed_turn(ride.gun_yaw, want, 240 * dt);
            fire = fabsf(delta_angle(ride.gun_yaw, want)) < 12 && frand() < dt * (ride.kind == RIDE_KART ? 0.5f : 1.5f);
        } else {
            ride.gun_yaw = finterp(ride.gun_yaw, 0, dt, 2);
        }
    }
    if (!fire || ride.gun_cd > 0 || !playing() || player.down) return;
    vec3 dir = aim_assist(at, rot_vec(pitch, b->yaw + ride.gun_yaw), 12, 4000);
    if (ride.kind == RIDE_ROCKET) {
        shot_fire(SHOT_LASER, at, dir, ride.k.speed);
        ride.gun_cd = 0.22f;
        sfx_at(SFX_ZAP, at, 0.4f);
    } else {
        dir.z += 0.12f;   // (lobbed)
        shot_fire(SHOT_SOUP, at, dir, maxf(0, ride.k.speed) * 0.7f);
        ride.gun_cd = ride.kind == RIDE_KART ? 0.7f : 0.45f;
        sfx_at(SFX_SWIPE, at, 0.6f);
    }
    leo_fire_t = 0.3f;
}

// ---------------------------------------------------------------- each frame

static void truck_rams(float dt)
{
    body_t *b = &player.body;
    vec3 fwd = yaw_vec(b->yaw);
    float sp = fabsf(ride.k.speed);
    // junk underneath and ahead goes flat
    if (junk_crush_near(vmad(b->pos, fwd, ride.k.speed > 0 ? 60 : -60), b->radius - 20, sp)) ride.k.speed *= 0.9f;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        ride.hit_cd[i] = maxf(0, ride.hit_cd[i] - dt);
        enemy_t *e = &enemies[i];
        if (!e->alive || e->dead || ride.hit_cd[i] > 0) continue;
        float d = vdist2d(b->pos, e->body.pos);
        bool over = body_feet(b) > body_feet(&e->body) - 40 && body_feet(b) < enemy_top(e) + 30;
        if (!over || d > b->radius + e->body.radius + 15) continue;
        bool landing = b->landed && b->landed_vz < -500;
        if (sp < 350 && !landing) continue;
        int dmg = landing ? 3 : sp > 800 ? 3 : 2;
        if (enemy_is_boss(e)) dmg = mini(dmg, 2);
        enemy_take_hit(e, dmg, b->pos, landing);
        ride.hit_cd[i] = 0.8f;
        ride.k.speed *= 0.55f;
        player.invuln = maxf(player.invuln, 0.5f);   // (ramming them doesn't hurt you)
        player_shake(8);
        input_rumble(0.25f);
        sfx_at(SFX_CLANG, e->body.pos, 1);
    }
}

#if defined(DEV_AUTO) || defined(DEV_COOP)
// dev: the computer drives: round the track, through the rings, at the junk and the beacons
static controls_t autopilot(int who, const controls_t *cin)
{
    controls_t c = *cin;
    ride_t *R = &rides[who];
    body_t *b = body_of(who);
    vec3 target = b->pos;
    bool have = false;
    if (race_active()) {
        extern vec3 race_autopilot_target(int who);
        target = race_autopilot_target(who);
        have = true;
    } else if (ring_next() >= 0) {
        target = ring_pos(ring_next());
        have = true;
    } else {
        float best = 1e9f;
        for (int i = 0; i < MAX_GOALS; i++)
            if (goals[i].alive && goals[i].active && vdist2d(goals[i].pos, b->pos) < best) { best = vdist2d(goals[i].pos, b->pos); target = goals[i].pos; have = true; }
        for (int i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].alive && !enemies[i].dead && vdist2d(enemies[i].body.pos, b->pos) < best) { best = vdist2d(enemies[i].body.pos, b->pos); target = enemies[i].body.pos; have = true; }
    }
    static float t;
    t += 1.0f / 30;
    if (!have) target = vadd(b->pos, vmul(yaw_vec(b->yaw + sinf(t) * 60), 1000));
    vec3 to = vsub(target, b->pos);
    float dy = delta_angle(b->yaw, vec_yaw(to));
    c.move_x = clampf(dy / 30, -1, 1);
    c.move_y = 0;
    if (R->kind == RIDE_ROCKET) c.move_y = clampf(-(vec_pitch(to) - R->pitch) / 25, -1, 1);
    c.jump_held = R->kind != RIDE_ROCKET || fabsf(dy) < 20;
    c.attack_held = R->kind == RIDE_ROCKET ? fmodf(t, 1) < 0.3f : (fabsf(dy) > 70 && fabsf(R->k.speed) > 900);
    c.crouch = fmodf(t, 3) < 0.04f;
    return c;
}
#endif

void ride_update(int who, const controls_t *cin, float dt)
{
    const controls_t *c = cin;
#ifdef DEV_AUTO
    controls_t auto_c = autopilot(0, cin);
    if (who == 0) c = &auto_c;
#endif
#ifdef DEV_COOP
    controls_t auto_l = autopilot(who, cin);
    if (who == 1) c = &auto_l;
#endif
    ride_t *R = &rides[who];
    body_t *b = body_of(who);
    int *ammo = ammo_of(who);
    if (who == 0) {   // (Leo's: coop.c)
        player.invuln = maxf(0, player.invuln - dt);
        player.down_time = player.down ? player.down_time + dt : 0;
    }
    R->fire_cd = maxf(0, R->fire_cd - dt);
    bool waiting = race_active() && (race_countdown() > 0 || race_finished_place() > 0);
    bool control = playing() && !is_down(who) && !player.cinematic && !waiting;
    vec3 fwd = yaw_vec(b->yaw);

    if (R->kind == RIDE_ROCKET) {
        bool boosting = control && c->jump_held && R->boost_meter > 0.02f;
        R->boost_meter = clampf(R->boost_meter + (boosting ? -0.4f : 0.18f) * dt, 0, 1);
        float target = is_down(who) ? 600 : boosting ? 2900 : 1800;
        if (!playing()) target = 0;
        R->k.speed = finterp(R->k.speed, target, dt, boosting ? 3 : 1.5f);
        float sx = control ? c->move_x : 0, sy = control ? c->move_y : 0;
        b->yaw += 95 * sx * dt;
        R->pitch = clampf(R->pitch - 80 * sy * dt, -65, 65);
        if (fabsf(sy) < 0.1f) R->pitch = finterp(R->pitch, 0, dt, 0.5f);   // (levels out by itself)
        R->k.roll = finterp(R->k.roll, sx * 40, dt, 5);
        vec3 vel = vadd(vmul(rot_vec(R->pitch, b->yaw), R->k.speed), singularity_drift(b->pos));
        b->vel = vel;
        b->gravity = 0;
        b->no_gravity = false;
        b->falling = true;
        b->floor = -1;
        body_update(b, dt);
        if (b->landed || (b->hit >= 0 && R->k.speed > 300)) {
            // scraped something: bounce off it
            vec3 n = b->landed ? V(0, 0, 1) : b->hit_normal;
            if (b->landed) { R->pitch = 25; b->pos.z += 20; }
            else {
                vec3 d = yaw_vec(b->yaw);
                float dn = d.x * n.x + d.y * n.y;
                if (dn < 0) b->yaw = vec_yaw(V(d.x - 2 * dn * n.x, d.y - 2 * dn * n.y, 0));
            }
            if (R->k.speed > 900) pawn_hurt(who, 1, vsub(b->pos, vmul(n, 100)));
            R->k.speed *= 0.5f;
            sfx_at(SFX_CLANG, b->pos, 0.8f);
        }
        if (control && c->attack_held && R->fire_cd <= 0) {
            vec3 nose = vadd(b->pos, vmul(rot_vec(R->pitch, b->yaw), 150));
            shot_fire(SHOT_LASER, nose, aim_assist(nose, rot_vec(R->pitch, b->yaw), 8, 5000), R->k.speed);
            R->fire_cd = 0.16f;
            sfx_at(SFX_ZAP, nose, 0.35f);
        }
        if (control && c->crouch && (*ammo) > 0 && R->fire_cd <= 0.1f) {
            vec3 nose = vadd(b->pos, vmul(rot_vec(R->pitch, b->yaw), 150));
            shot_fire(SHOT_ROCKET, nose, aim_assist(nose, rot_vec(R->pitch, b->yaw), 15, 6000), R->k.speed);
            (*ammo)--;
            R->fire_cd = 0.5f;
            sfx_at(SFX_BAZOOKA, nose, 0.9f);
        }
        if (control && fmodf(game.chapter_time, 0.1f) < dt && boosting) fx_spawn(FX_POOF, vsub(b->pos, vmul(rot_vec(R->pitch, b->yaw), 180)), C3(1, 0.7f, 0.3f), 0.5f);
        if (who == 0) sound_engine(playing() ? 0.6f + 0.4f * boosting : 0, 0.8f + R->k.speed / 2900);
    } else {
        drive_t in = { 0 };
        if (control) {
            // the stick eases in (a kart's twitchy): gently round the middle, all the way at the edge
            float stick = R->kind == RIDE_KART ? c->move_x * (0.6f + 0.4f * fabsf(c->move_x)) : c->move_x;
            R->steer = finterp(R->steer, stick, dt, R->kind == RIDE_KART ? 9 : 14);
            in.steer = R->steer;
            in.gas = c->jump_held ? 1 : maxf(0, c->move_y - 0.3f) * 1.4f;
            in.brake = c->attack_held ? 1 : maxf(0, -c->move_y - 0.4f) * 1.6f;
            in.hop = c->recenter && !b->falling;
        }
        vec3 drift = singularity_drift(b->pos);
        b->pos.x += drift.x * dt;
        b->pos.y += drift.y * dt;
        if (R->kind == RIDE_TRUCK) truck_rams(dt);
        bool was_air = b->falling;
        const ktune_t *t = R->kind == RIDE_KART ? &tune_kart : &tune_truck;
        kart_drive(b, &R->k, in, t, race_active() ? track_offroad(b->pos) : 0, dt);
        if (R->k.bonk == 0) {
            sfx_at(SFX_CLANG, b->pos, 0.7f);
            camera_shake(who, 4);
        }
        if (was_air && b->landed) {
            sfx_at(SFX_LAND, b->pos, 0.8f);
            if (b->landed_vz < -700) {
                camera_shake(who, R->kind == RIDE_TRUCK ? 8 : 4);
                input_rumble_port(who, 0.15f);
                if (R->kind == RIDE_TRUCK) body_launch(b, V(0, 0, -b->landed_vz * 0.22f), false, true);   // the big tyres bounce
            }
        }
        if (in.hop) sfx_at(SFX_BOING, b->pos, 0.4f);
        if (control && c->crouch && (*ammo) > 0 && R->fire_cd <= 0) {
            vec3 from = vadd(vmad(b->pos, fwd, b->radius + 40), V(0, 0, R->kind == RIDE_TRUCK ? 160 : 40));
            shot_fire(SHOT_ROCKET, from, aim_assist(from, fwd, 18, 4000), maxf(0, R->k.speed));
            (*ammo)--;
            R->fire_cd = 0.5f;
            sfx_at(SFX_BAZOOKA, from, 1);
        }
        if (R->k.boost > 0 && fmodf(game.chapter_time, 0.08f) < dt) fx_spawn(FX_POOF, vsub(b->pos, vmul(fwd, b->radius + 20)), C3(1, 0.6f, 0.25f), 0.5f);
        float sp = fabsf(R->k.speed) / t->max_speed;
        if (who == 0) sound_engine(playing() || game.state == GS_CUTSCENE ? 0.5f + 0.4f * sp : 0, (R->kind == RIDE_TRUCK ? 0.55f : 0.7f) + sp * 1.0f);
    }
    if (who == 1) {
        if (b->pos.z < theme.kill_z) race_fell(1);
        return;
    }
    gunner(dt);
    if (b->pos.z < theme.kill_z) on_fell();
}

// ---------------------------------------------------------------- the camera

void ride_camera(int who, const controls_t *c, float dt)
{
    const ride_t *R = &rides[who];
    const body_t *b = body_of(who);
    view_cam_t *k = &cams[who];
    static int zooms[2] = { 1, 1 };
    int zoom = zooms[who];
    if (c->zoom && playing()) zoom = zooms[who] = clampi(zoom + c->zoom, 0, 2);
    static const float zk[3] = { 0.75f, 1, 1.35f };
    float dist = (R->kind == RIDE_TRUCK ? 900 : R->kind == RIDE_ROCKET ? 650 : 540) * zk[zoom] * (coop_split() ? 0.9f : 1);
    float up = R->kind == RIDE_TRUCK ? 330 : R->kind == RIDE_ROCKET ? 120 : 170;
    float ahead = R->kind == RIDE_ROCKET ? 400 : 250;
    // behind it, catching up with its turns; C-Left / C-Right: a look to the side while held
    float look = c->cam_snap != 0 ? c->cam_snap * 90 : 0;
    k->yaw += delta_angle(k->yaw, b->yaw + look) * clampf(dt * (R->kind == RIDE_ROCKET ? 6 : 4.5f), 0, 1);
    float pitch = R->kind == RIDE_ROCKET ? R->pitch * 0.75f : R->k.pitch * 0.3f;
    vec3 back = rot_vec(pitch, k->yaw);
    vec3 focus = vadd(b->pos, V(0, 0, R->kind == RIDE_ROCKET ? 30 : 40));
    vec3 want = vadd(vsub(focus, vmul(back, dist)), V(0, 0, up));
    float t = w_ray(focus, want, 24, true);
    if (t < 1) want = vlerp(focus, want, maxf(t - 0.05f, 0.1f));
    if (!k->live && who == 1) { k->yaw = b->yaw; k->pos = want; k->live = true; }
    vec3 pos = vinterp(k->pos, want, dt, R->kind == RIDE_ROCKET ? 10 : 8);
    // (on its way there it mustn't cut a corner through anything either)
    t = w_ray(focus, pos, 24, true);
    k->pos = t < 1 ? vlerp(focus, pos, t) : pos;
    k->look = vadd(focus, vmul(back, ahead));
    k->focus = focus;
    k->yaw_target = k->yaw;
}

// ---------------------------------------------------------------- the models

static rspq_block_t *kart_paint_far, *kart_fixed_far;
static rspq_block_t *kart_paint, *kart_fixed, *sidecar, *truck_paint, *truck_fixed, *rocket_paint, *rocket_fixed;
static rspq_block_t *flame, *lamp;

static rspq_block_t *truck_wheel, *kart_wheel_f, *kart_wheel_b, *side_wheel;

// The same light all round (a turning wheel can't have one baked into its top)
static col3 wheel_light(vec3 p, vec3 n, void *ctx) { float k = 0.55f + 0.35f * fabsf(n.y); (void)p; (void)ctx; return C3(k, k, k); }

// A wheel to turn, round its own middle: three spokes (more, and at speed they'd seem to stand still)
static rspq_block_t *turning_wheel(float r, float w, col3 spokes, bool treads)
{
    rmesh *m = p2_mesh(false);
    rm_set_light(m, LIGHT_FN, wheel_light, NULL);
    rm_tire(m, V(0, 0, 0), r, w, C3(0.11f, 0.11f, 0.12f), treads ? 12 : 8);
    for (int i = 0; i < 3; i++) {
        float a = i * 120.f;
        vec3 d = rot_vec(a, 0);
        rm_box_rot(m, vmul(d, r * 0.34f), V(r * 0.3f, w * 0.5f + 2, r * 0.1f), a, 0, 0, spokes);
        for (int k = 0; k < 3 && treads; k++) {
            float b = a + k * 40;
            rm_box_rot(m, vmul(rot_vec(b, 0), r * 0.99f), V(5, w * 0.5f, 7), b, 0, 0, k ? C3(0.17f, 0.17f, 0.18f) : C3(0.34f, 0.33f, 0.32f));
        }
    }
    return p2_block(m);
}

// One of x's wheels, rolled and (the front ones) steered
static void draw_wheel(rspq_block_t *w, const xf_t *x, vec3 at, float steer, const kstate_t *k, col3 tint)
{
    p2_model(w, xf_mul(*x, xf_rot(at, -k->turned, steer, 0)), tint);
}

static void draw_kart_wheels(const xf_t *x, const kstate_t *k, col3 tint)
{
    for (int y = -1; y <= 1; y += 2) {
        draw_wheel(kart_wheel_f, x, V(55, y * 44.f, 20), k->wheel, k, tint);
        draw_wheel(kart_wheel_b, x, V(-55, y * 46.f, 22), 0, k, tint);
    }
}

void rides_build_models(void)
{
    static bool built;
    if (built) return;
    built = true;
    col3 dark = C3(0.18f, 0.18f, 0.2f), steel = C3(0.6f, 0.62f, 0.66f), seat = C3(0.25f, 0.12f, 0.1f), glass = C3(0.35f, 0.55f, 0.75f);

    // ---- the kart (white where it's painted), and a plainer one for far off
    rmesh *m;
    for (int far = 0; far < 2; far++) {
#define KS(c, h, col) rm_soft_rot(m, c, h, 0, 0, 0, col, 0.55f, far)
        m = p2_mesh(false);
        KS(V(0, 0, 24), V(72, 36, 9), WHITE);
        rm_rbox(m, V(80, 0, 22), V(16, 30, 7), WHITE, 0.55f, 3, far ? 4 : 6);
        rm_rbox(m, V(-4, 40, 26), V(42, 7, 11), WHITE, 0.55f, 3, far ? 4 : 6);
        rm_rbox(m, V(-4, -40, 26), V(42, 7, 11), WHITE, 0.55f, 3, far ? 4 : 6);
        rm_rbox(m, V(-80, 0, 62), V(7, 44, 4), WHITE, 0.55f, 3, far ? 4 : 6);   // spoiler
        if (!far) KS(V(96, 0, 22), V(2, 34, 5), WHITE);    // front wing
        *(far ? &kart_paint_far : &kart_paint) = p2_block(m);
        m = p2_mesh(false);
        if (far) {
            for (int x = -1; x <= 1; x += 2)
                for (int y = -1; y <= 1; y += 2) {
                    *rm_xf(m) = xf_rot(V(x * 55.f, y * 45.f, 21), 0, 0, 90);
                    rm_prism(m, V(0, 0, -9), 21, 18, 6, C3(0.09f, 0.09f, 0.1f), -1);
                }
            *rm_xf(m) = xf_ident();
        }   // (close to, its wheels turn: draw_kart_wheels)
        KS(V(-26, 0, 44), V(10, 22, 16), seat);
        KS(V(-62, 0, 40), V(14, 22, 14), steel);   // engine
        if (!far) {
            KS(V(-80, 18, 50), V(4, 3, 12), dark);
            KS(V(-80, -18, 50), V(4, 3, 12), dark);
            *rm_xf(m) = xf_rot(V(-78, 12, 34), -90, 180, 0);
            rm_prism(m, V(0, 0, 0), 4, 16, 6, steel, -1);        // exhaust
            *rm_xf(m) = xf_rot(V(18, 0, 48), 40, 0, 0);
            rm_prism(m, V(0, 0, -12), 2, 14, 4, dark, -1);       // steering column
            *rm_xf(m) = xf_ident();
            KS(V(24, 0, 46), V(2, 12, 2), dark);       // wheel
        }
        *(far ? &kart_fixed_far : &kart_fixed) = p2_block(m);
#undef KS
    }
    m = p2_mesh(false);
    rm_soft(m, V(0, 58, 20), V(30, 6, 4), steel);       // the arm
    rm_soft(m, V(-5, 92, 34), V(42, 30, 18), C3(0.85f, 0.75f, 0.2f));   // the tub
    rm_soft(m, V(-5, 92, 54), V(40, 28, 2), dark);
    sidecar = p2_block(m);
    kart_wheel_f = turning_wheel(20, 16, C3(0.75f, 0.75f, 0.78f), false);
    kart_wheel_b = turning_wheel(22, 20, C3(0.75f, 0.75f, 0.78f), false);
    side_wheel = turning_wheel(20, 14, C3(0.75f, 0.75f, 0.78f), false);
    truck_wheel = turning_wheel(72, 58, C3(0.85f, 0.75f, 0.2f), true);

    // ---- the monster truck
    m = p2_mesh(false);
    rm_soft(m, V(20, 0, 170), V(150, 82, 34), WHITE);   // body
    rm_soft(m, V(150, 0, 158), V(28, 78, 22), WHITE);   // nose
    rm_soft(m, V(60, 0, 210), V(42, 30, 12), WHITE);    // bonnet scoop
    rm_soft(m, V(-120, 82, 228), V(48, 4, 26), WHITE);  // the bed's sides
    rm_soft(m, V(-120, -82, 228), V(48, 4, 26), WHITE);
    rm_soft(m, V(-166, 0, 228), V(4, 80, 26), WHITE);
    truck_paint = p2_block(m);
    m = p2_mesh(false);
    rm_soft(m, V(0, 0, 112), V(140, 40, 12), dark);     // frame
    for (int x = -1; x <= 1; x += 2) {
        rm_soft(m, V(x * 115.f, 0, 100), V(8, 105, 8), steel);   // axles
        for (int y = -1; y <= 1; y += 2) rm_soft_rot(m, V(x * 105.f, y * 60.f, 130), V(5, 5, 32), 0, 0, y * 25.f, C3(0.85f, 0.75f, 0.2f), 0.55f, false);   // springs
    }
    // the roll cage round the open cab
    for (int x = -1; x <= 1; x += 2)
        for (int y = -1; y <= 1; y += 2) rm_soft(m, V(-10 + x * 45.f, y * 70.f, 250), V(4, 4, 46), steel);
    rm_soft(m, V(-10, 70, 296), V(49, 4, 4), steel);
    rm_soft(m, V(-10, -70, 296), V(49, 4, 4), steel);
    rm_soft(m, V(35, 0, 296), V(4, 74, 4), steel);
    rm_soft(m, V(-55, 0, 296), V(4, 74, 4), steel);
    rm_soft(m, V(36, 0, 235), V(2, 62, 22), glass);       // windscreen
    rm_soft(m, V(10, -20, 222), V(14, 20, 14), seat);
    for (int y = -1; y <= 1; y += 2) {
        *rm_xf(m) = xf_at(V(-40, y * 62.f, 205));
        rm_prism(m, V(0, 0, 0), 7, 90, 6, steel, -1);       // exhaust stacks
        *rm_xf(m) = xf_ident();
    }
    rm_soft(m, V(178, 50, 160), V(2, 14, 10), C3(1, 1, 0.85f));   // headlights
    rm_soft(m, V(178, -50, 160), V(2, 14, 10), C3(1, 1, 0.85f));
    rm_soft(m, V(-120, 0, 206), V(46, 78, 4), dark);      // the bed's floor
    truck_fixed = p2_block(m);

    // ---- the rocket fighter (round its middle, pointing +X)
    m = p2_mesh(false);
    *rm_xf(m) = xf_rot(V(-150, 0, 0), -90, 0, 0);
    rm_prism(m, V(0, 0, 0), 40, 240, 10, WHITE, -1);
    rm_prism(m, V(0, 0, 240), 40, 95, 10, WHITE, 5);
    *rm_xf(m) = xf_ident();
    rm_soft(m, V(-50, 0, -8), V(50, 150, 5), WHITE);          // wings
    rm_soft(m, V(-130, 0, 60), V(28, 4, 40), WHITE);          // tail fin
    rm_soft(m, V(-95, 148, 12), V(20, 4, 24), WHITE);         // wingtip fins
    rm_soft(m, V(-95, -148, 12), V(20, 4, 24), WHITE);
    rocket_paint = p2_block(m);
    m = p2_mesh(false);
    *rm_xf(m) = xf_rot(V(-170, 0, 0), -90, 0, 0);
    rm_prism(m, V(0, 0, 0), 30, 22, 8, dark, 36);              // the nozzle
    *rm_xf(m) = xf_ident();
    // the cockpit: a dark bubble canopy over the pair of them, in a frame
    rm_rbox(m, V(18, 0, 38), V(92, 30, 30), C3(0.16f, 0.3f, 0.48f), 0.8f, 4, 8);
    rm_soft(m, V(18, 0, 40), V(4, 32, 29), steel);
    rm_soft(m, V(-40, 0, 40), V(4, 28, 24), steel);
    rm_rbox(m, V(62, -10, 58), V(16, 6, 4), C3(0.65f, 0.85f, 1), 0.8f, 2, 4);   // (a glint on it)
    rm_soft(m, V(-50, 150, -14), V(40, 8, 6), C3(0.85f, 0.15f, 0.12f));   // stripes
    rm_soft(m, V(-50, -150, -14), V(40, 8, 6), C3(0.85f, 0.15f, 0.12f));
    rm_soft(m, V(30, 120, -16), V(30, 5, 5), dark);          // the guns
    rm_soft(m, V(30, -120, -16), V(30, 5, 5), dark);
    rocket_fixed = p2_block(m);

    rmesh *g = p2_mesh(true);
    *rm_xf(g) = xf_rot(V(0, 0, 0), 90, 0, 0);   // pointing back along -X
    rm_prism(g, V(0, 0, 0), 26, 100, 8, C3(1, 0.7f, 0.3f), 2);
    *rm_xf(g) = xf_ident();
    flame = p2_block(g);
    g = p2_mesh(true);
    rm_diamond(g, V(0, 0, 0), 1, WHITE, 1);
    lamp = p2_block(g);
}

// (they're inside a rocket, not sat on it)
static void draw_leo(xf_t *x, float yaw)
{
    if (!ride.leo || leo_riding() || ride.kind == RIDE_ROCKET) return;
    vec3 at = xf_point(x, vadd(seat_leo(), V(0, 0, 89 * 0.66f)));
    pose_t p = { .crouch = ride.kind == RIDE_TRUCK ? 0.25f : 1, .attack = leo_fire_t > 0 ? 1 - leo_fire_t / 0.3f : 0 };
    rig_animate(&leo_rig, 0.016f, &p);
    leo_rig.tint = w_model_tint(at);
    draw_mode(DRAW_MODEL);
    rig_draw(&leo_rig, at, yaw + ride.gun_yaw);
}

void kart_draw(vec3 feet, float yaw, const kstate_t *k, col3 paint, rig_t *rider, float tint_k)
{
    yaw += kart_twirl(k);
    xf_t x = xf_rot(feet, k->pitch, yaw, k->roll);
    col3 tint = cmul(w_model_tint(vadd(feet, V(0, 0, 40))), tint_k);
    bool far = vdist(feet, part2_eye()) > (coop_split() ? 540 : 1000);
    p2_model(far ? kart_paint_far : kart_paint, x, cmul3(paint, tint));
    p2_model(far ? kart_fixed_far : kart_fixed, x, tint);
    if (!far) draw_kart_wheels(&x, k, tint);
    if (rider) {
        vec3 at = xf_point(&x, V(-22, 0, 30 + rider->height * 0.4f));
        rider->tint = tint;
        rider->lod = coop_split() ? 0.1f : 0.45f;   // (sat in a kart, half of them hidden: the plainer model soon does)
        draw_mode(DRAW_MODEL);
        rig_draw(rider, at, yaw);
    }
}

void ride_draw(int who)
{
    const ride_t *R = &rides[who];
    if (R->kind == RIDE_NONE) return;
    body_t *b = body_of(who);
    xf_t x = ride_xf(who);
    col3 tint = w_model_tint(b->pos);
    float flash = who ? (coop.down ? 0.6f : maxf(0, coop.invuln - 0.9f) * 2) : player.rig.flash;
    col3 fl = cmul(C3(1, 0.2f, 0.1f), clampf(flash, 0, 1));
    float yaw = b->yaw + kart_twirl(&R->k);
    switch (R->kind) {
    case RIDE_KART:
        p2_model_flash(kart_paint, x, cmul3(who ? C3(1, 0.8f, 0.2f) : C3(0.35f, 0.75f, 1), tint), fl);
        p2_model_flash(kart_fixed, x, tint, fl);
        draw_kart_wheels(&x, &R->k, tint);
        if (who == 0 && ride.leo && !leo_riding()) {
            p2_model(sidecar, x, tint);
            draw_wheel(side_wheel, &x, V(-5, 128, 20), 0, &R->k, tint);
        }
        break;
    case RIDE_TRUCK:
        p2_model_flash(truck_paint, x, cmul3(C3(0.95f, 0.45f, 0.1f), tint), fl);
        p2_model_flash(truck_fixed, x, tint, fl);
        for (int i = -1; i <= 1; i += 2)
            for (int y = -1; y <= 1; y += 2) draw_wheel(truck_wheel, &x, V(i * 115.f, y * 110.f, 72), i > 0 ? R->k.wheel : 0, &R->k, tint);
        break;
    case RIDE_ROCKET:
        // (nobody to see: they're inside)
        p2_model_flash(rocket_paint, x, cmul3(who ? C3(1, 0.82f, 0.35f) : C3(0.92f, 0.92f, 0.95f), tint), fl);
        p2_model_flash(rocket_fixed, x, tint, fl);
        return;
    default: break;
    }
    if (who) {
        // Leo, at his own wheel
        pose_t p = { .crouch = 1 };
        rig_animate(&leo_rig, 0.016f, &p);
        vec3 at = xf_point(&x, V(-22, 0, 30 + 89 * 0.62f));
        leo_rig.tint = tint;
        leo_rig.lod = 0.1f;   // (two screens to draw: his plainer model)
        draw_mode(DRAW_MODEL);
        rig_draw(&leo_rig, at, yaw);
        return;
    }
    // Sparky in his seat
    if (!player.rig.hidden) {
        vec3 at = xf_point(&x, vadd(seat_sparky(), V(0, 0, SPARKY_HALF * 0.8f)));
        player.rig.tint = tint;
        player.rig.flash_color = C3(1, 0.2f, 0.1f);
        draw_mode(DRAW_MODEL);
        rig_draw(&player.rig, at, yaw);
    }
    draw_leo(&x, yaw);
    // whoever's been rescued, riding in the back
    for (int i = 0; i < ride.aboard && ride.kind == RIDE_TRUCK; i++) {
        vec3 at = xf_point(&x, V(-135 + (i % 2) * 40.f, (i - 1) * 55.f, 210 + passenger_rig.height * 0.5f * 0.65f));
        pose_t p = { .crouch = 0.5f, .talk = 1 };
        rig_animate(&passenger_rig, 0.016f, &p);
        passenger_rig.tint = tint;
        draw_mode(DRAW_MODEL);
        rig_draw(&passenger_rig, at, b->yaw + 90 * (i - 1));
    }
}

static void draw_glow_of(int who)
{
    const ride_t *R = &rides[who];
    xf_t x = ride_xf(who);
    float t = game.real_time;
    if (R->kind == RIDE_ROCKET) {
        float k = clampf(R->k.speed / 2900, 0.2f, 1);
        xf_t f = xf_mul(x, xf_at(V(-172, 0, 0)));
        p2_glow(flame, xf_scale(f, V(k * (0.9f + 0.2f * sinf(t * 50)), 1, 1)), WHITE, 0.9f);
        p2_glow(lamp, xf_uscale(xf_mul(x, xf_at(V(-175, 0, 0))), 45 * k), C3(1, 0.5f, 0.2f), 0.6f);
    } else if (R->kind == RIDE_TRUCK) {
        for (int y = -1; y <= 1; y += 2) p2_glow(lamp, xf_uscale(xf_mul(x, xf_at(V(185, y * 50.f, 160))), 30), C3(1, 0.95f, 0.7f), 0.7f);
        if (R->k.speed > 300 && fmodf(t, 0.2f) < 0.1f)
            for (int y = -1; y <= 1; y += 2) p2_glow(lamp, xf_uscale(xf_mul(x, xf_at(V(-40, y * 62.f, 305))), 14), C3(1, 0.5f, 0.2f), 0.8f);
    } else if (R->k.boost > 0) {
        p2_glow(lamp, xf_uscale(xf_mul(x, xf_at(V(-90, 12, 34))), 22 + 6 * sinf(t * 60)), C3(1, 0.6f, 0.2f), 1);
    }
}

void ride_draw_glow(void)
{
    if (riding()) draw_glow_of(0);
    if (leo_riding()) draw_glow_of(1);
}

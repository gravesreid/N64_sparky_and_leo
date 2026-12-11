#include "body.h"
#include "world.h"

#define GRAVITY_Z 980.0f
#define TERMINAL 4000.0f
#define FALL_STEP 12.0f      // a falling capsule's round bottom slides up onto edges this low
#define BRAKE_TO_STOP 10.0f

void body_init(body_t *b, vec3 pos, float radius, float half)
{
    *b = (body_t){
        .pos = pos, .radius = radius, .half = half,
        // UCharacterMovementComponent's defaults
        .max_speed = 600, .max_accel = 2048, .braking = 2048, .friction = 8, .air_control = 0.05f, .gravity = 2.4f,
        .rot_rate = 360, .step = 45, .jump_z = 420, .jump_hold_max = 0,
        .falling = true, .floor = -1, .hit = -1, .walk_off_ledges = true,
    };
}

void body_input(body_t *b, vec3 dir, float scale)
{
    b->accel = vadd(b->accel, vmul(V(dir.x, dir.y, 0), scale));
}

void body_launch(body_t *b, vec3 v, bool xy, bool z)
{
    b->launch = v;
    b->launch_xy = xy;
    b->launch_z = z;
    b->has_launch = true;
}

void body_jump(body_t *b)
{
    if (b->falling) return;
    b->vel.z = maxf(b->vel.z, b->jump_z);
    b->falling = true;
    b->floor = -1;
    b->jump_hold = b->jump_hold_max;
    b->jump_held = true;
}

void body_stop_jump(body_t *b)
{
    b->jump_held = false;
    b->jump_hold = 0;
}

void body_teleport(body_t *b, vec3 pos)
{
    b->pos = pos;
    b->vel = V(0, 0, 0);
    b->falling = true;
    b->floor = -1;
    b->has_launch = false;
}

// CalcVelocity's braking: friction (x BrakingFrictionFactor 2) and a constant deceleration
static void brake(body_t *b, float dt, float friction, float decel)
{
    vec3 v = V(b->vel.x, b->vel.y, 0);
    if (vzero(v)) return;
    friction *= 2;
    vec3 old = v;
    vec3 rev = decel > 0 ? vmul(vnorm(v), -decel) : V(0, 0, 0);
    float left = dt;
    while (left > 1e-5f) {
        float s = minf(left, 0.03f);
        left -= s;
        v = vadd(v, vmul(vadd(vmul(v, -friction), rev), s));
        if (vdot(v, old) <= 0) { v = V(0, 0, 0); break; }
    }
    if (vdot(v, v) < BRAKE_TO_STOP * BRAKE_TO_STOP) v = V(0, 0, 0);
    b->vel.x = v.x;
    b->vel.y = v.y;
}

static void calc_velocity(body_t *b, float dt, float friction, float decel, vec3 accel, float max_input)
{
    vec3 v = V(b->vel.x, b->vel.y, 0);
    bool zero = vzero(accel);
    float speed = vlen(v);
    bool over = speed > b->max_speed * 1.01f;
    if (zero || over) {
        vec3 old = v;
        brake(b, dt, friction, decel);
        v = V(b->vel.x, b->vel.y, 0);
        if (over && vdot(v, v) < sq(b->max_speed) && vdot(accel, old) > 0) v = vmul(vnorm(old), b->max_speed);
    } else {
        vec3 dir = vnorm(accel);
        v = vsub(v, vmul(vsub(v, vmul(dir, speed)), minf(dt * friction, 1)));
    }
    if (!zero) {
        float cap = vlen(v) > max_input ? vlen(v) : max_input;
        v = vadd(v, vmul(accel, dt));
        float l = vlen(v);
        if (l > cap) v = vmul(v, cap / l);
    }
    b->vel.x = v.x;
    b->vel.y = v.y;
}

void body_update(body_t *b, float dt)
{
    b->pos.z = maxf(b->pos.z, -50000);   // (nothing falls for ever: much further down, and its matrix overflows)
    b->landed = false;
    b->hit = -1;
    vec3 input = b->accel;
    b->accel = V(0, 0, 0);
    if (b->frozen) { b->vel = V(0, 0, 0); return; }

    // carried by what it stands on
    if (!b->falling && b->floor >= 0) {
        shape_t *s = w_dynamic(b->floor);
        if (s) b->pos = vadd(b->pos, s->move);
    }
    if (b->has_launch) {
        b->has_launch = false;
        b->vel.x = b->launch_xy ? b->launch.x : b->vel.x + b->launch.x;
        b->vel.y = b->launch_xy ? b->launch.y : b->vel.y + b->launch.y;
        b->vel.z = b->launch_z ? b->launch.z : b->vel.z + b->launch.z;
        b->falling = true;
        b->floor = -1;
        b->jump_hold = 0;
    }
    if (b->jump_held && b->jump_hold > 0) {
        b->vel.z = maxf(b->vel.z, b->jump_z);
        b->jump_hold -= dt;
    }

    // velocity over the ground
    float in = minf(vlen(input), 1);
    vec3 accel = vmul(input, b->max_accel);
    if (b->falling) {
        float ac = b->air_control * (vlen2d(b->vel) < 25 ? 2 : 1);
        calc_velocity(b, dt, 0, 0, vmul(accel, ac), b->max_speed * in);
    } else {
        calc_velocity(b, dt, b->friction, b->braking, accel, b->max_speed * in);
    }
    if (b->orient_to_move && in > 0.01f) b->yaw = fixed_turn(b->yaw, vec_yaw(input), b->rot_rate * dt);
    if (b->falling && !b->no_gravity) b->vel.z = maxf(b->vel.z - GRAVITY_Z * b->gravity * dt, -TERMINAL);
    if (b->no_gravity && b->falling) b->vel.z = 0;

    // across, in steps no longer than half a radius (fast pounces mustn't pass through walls)
    vec3 d = vmul(V(b->vel.x, b->vel.y, 0), dt);
    float dist = vlen(d);
    int n = clampi((int)ceilf(dist / (b->radius * 0.5f)), 1, 8);
    float step = b->falling ? FALL_STEP : b->step;
    vec3 start = b->pos;
    for (int i = 0; i < n; i++) {
        vec3 feet = V(b->pos.x + d.x / n, b->pos.y + d.y / n, body_feet(b));
        vec3 nrm;
        int hit = w_push(&feet, b->radius, b->half * 2, step, &nrm);
        if (hit >= 0) {
            b->hit = hit;
            b->hit_normal = nrm;
            float into = b->vel.x * nrm.x + b->vel.y * nrm.y;
            if (into < 0) { b->vel.x -= nrm.x * into; b->vel.y -= nrm.y * into; }
        }
        b->pos.x = feet.x;
        b->pos.y = feet.y;
    }

    // up and down
    float feet = body_feet(b);
    if (!b->falling) {
        float z;
        int f = w_floor(V(b->pos.x, b->pos.y, 0), b->radius * 0.6f, feet - b->step, feet + b->step, &z);
        if (f < 0 && !b->walk_off_ledges) {
            // (Leo doesn't walk off ledges)
            b->pos.x = start.x;
            b->pos.y = start.y;
            b->vel.x = b->vel.y = 0;
            f = w_floor(V(b->pos.x, b->pos.y, 0), b->radius * 0.6f, feet - b->step, feet + b->step, &z);
        }
        if (f >= 0) {
            b->pos.z = z + b->half;
            b->vel.z = 0;
            b->floor = f;
            b->floor_z = z;
        } else {
            b->falling = true;
            b->floor = -1;
            b->vel.z = minf(b->vel.z, 0);
        }
    } else {
        float nz = b->pos.z + b->vel.z * dt;
        if (b->vel.z <= 0) {
            float z;
            int f = w_floor(V(b->pos.x, b->pos.y, 0), b->radius * 0.6f, nz - b->half - 1, feet + FALL_STEP, &z);
            if (f >= 0) {
                b->landed_vz = b->vel.z;
                b->pos.z = z + b->half;
                b->vel.z = 0;
                b->falling = false;
                b->floor = f;
                b->floor_z = z;
                b->landed = true;
                b->jump_hold = 0;
            } else {
                b->pos.z = nz;
            }
        } else {
            float head = body_top(b);
            float c = w_ceiling(b->pos, b->radius, head - 1, nz + b->half);
            if (c < 1e8f) {
                b->pos.z = c - b->half - 0.5f;
                b->vel.z = 0;
                b->jump_hold = 0;
            } else {
                b->pos.z = nz;
            }
        }
    }
}

void body_separate(body_t *a, body_t *b, bool move_a, bool move_b)
{
    if (!move_a && !move_b) return;
    // standing on its head (a stomp coming) is not a collision
    if (body_feet(a) > body_top(b) - 35 || body_feet(b) > body_top(a) - 35) return;
    vec3 d = V(a->pos.x - b->pos.x, a->pos.y - b->pos.y, 0);
    float dist = vlen(d), r = a->radius + b->radius;
    if (dist >= r) return;
    if (dist < 1e-3f) { d = V(1, 0, 0); dist = 1; }
    vec3 push = vmul(d, (r - dist) / dist);
    if (move_a && move_b) {
        a->pos = vmad(a->pos, push, 0.5f);
        b->pos = vmad(b->pos, push, -0.5f);
    } else if (move_a) a->pos = vadd(a->pos, push);
    else b->pos = vsub(b->pos, push);
}

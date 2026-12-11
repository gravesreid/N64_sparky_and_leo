#pragma once
// How characters move: the Unreal version's UCharacterMovementComponent, walking and falling,
// with its tuning (max speed, acceleration, friction, braking, air control, gravity scale,
// jump hold, step height) and its formulas, against the world's collision shapes.

#include "common.h"

typedef struct {
    vec3 pos;              // the capsule's middle (the Unreal actor's location)
    vec3 vel;
    float radius, half;    // the capsule
    float yaw;
    // tuning
    float max_speed, max_accel, braking, friction, air_control, gravity, rot_rate, step, jump_z, jump_hold_max;
    bool orient_to_move, walk_off_ledges;
    // state
    bool falling;
    int floor;             // the shape stood on (-1: none)
    float floor_z;
    vec3 accel;            // this frame's input direction x scale
    float jump_hold;       // seconds the jump can still be held
    bool jump_held;
    bool landed;           // touched down this frame
    float landed_vz;
    int hit;               // a shape bumped sideways this frame (-1: none)
    vec3 hit_normal;
    vec3 launch;
    bool launch_xy, launch_z, has_launch;
    bool frozen;           // not moving at all (MOVE_None)
    bool no_gravity;       // (clinging to velcro)
} body_t;

void body_init(body_t *b, vec3 pos, float radius, float half);
// AddMovementInput: a direction, scaled 0..1 (the analog stick)
void body_input(body_t *b, vec3 dir, float scale);
// LaunchCharacter
void body_launch(body_t *b, vec3 v, bool xy_override, bool z_override);
void body_jump(body_t *b);        // Jump(), held for up to jump_hold_max
void body_stop_jump(body_t *b);   // StopJumping()
void body_update(body_t *b, float dt);
void body_teleport(body_t *b, vec3 pos);
// Pawns don't walk through each other
void body_separate(body_t *a, body_t *b, bool move_a, bool move_b);
static inline float body_feet(const body_t *b) { return b->pos.z - b->half; }
static inline float body_top(const body_t *b) { return b->pos.z + b->half; }
// how far p is from its middle line
static inline float body_dist(const body_t *b, vec3 p) { return seg_dist(p, V(b->pos.x, b->pos.y, body_feet(b)), V(b->pos.x, b->pos.y, body_top(b))); }
static inline float body_speed2d(const body_t *b) { return vlen2d(b->vel); }

#pragma once
// Every character, as the Unreal version's UCreatureRig built them: rigid low-poly parts (body,
// head, tail, four limbs, a hat, something held), each pivoting at its joint, animated in code.
// Models face +X with the feet at the origin.

#include <libdragon.h>
#include "common.h"

typedef enum {
    CR_SPARKY, CR_LEO, CR_LOCAL, CR_ELDER, CR_ALLEYCAT, CR_MEATBALL, CR_PIRATEDOG, CR_CAPTAIN, CR_BOGBLOB,
    CR_FLUFF,        // small, furry, big soulful eyes
    CR_FLUFFBIG,     // ...transformed: muscles bulging, eyes glowing
    CR_VILLAGER,     // the green planet's people (chapter 5)
    CR_BEING,        // a luminous floating being (chapter 9), also the riddle stones
    CR_ROBOT,        // chapter 10: the station's mechanical guards
    CR_WHISKERTRON,  // chapter 10: Professor Whiskertron
    CR_TURRET,       // part two: a rocket turret (its head turns)
    CR_ORB,          // the Null's shield orbs
    CR_COUNT
} creature_t;

enum { P_BODY, P_HEAD, P_TAIL, P_LEGFL, P_LEGFR, P_LEGBL, P_LEGBR, P_HAT, P_PROP, P_COUNT };

// What the owner is doing this frame; the rig turns it into a pose
typedef struct {
    float speed;    // cm/s over the ground
    bool air;
    float vz;
    float attack;   // 0..1 through a swipe / swing (0: not attacking)
    float flip;     // 0..1 through a somersault
    bool cling;     // stuck to a velcro wall
    float crouch;   // 0..1
    bool weld, dizzy;
    float talk;     // > 0 while speaking: head bob
} pose_t;

typedef struct model_s model_t;

typedef struct {
    creature_t kind;
    int variant;
    const model_t *model, *model_far;   // (the far one: less detail)
    const model_t *model_tiny;          // (people: right off in the distance, hat and all)
    const model_t *model_mid, *hat_mid; // (Sparky and Leo, on half a screen: between the two, limbs and all)
    const model_t *hat, *hat_far;       // NULL: no hat on
    float height;            // top of the model (name tags, stomps)
    float phase, time;
    float base_z;            // where the feet are, relative to the actor (minus its half height)
    float scale;             // drawn bigger (the Guardian's giant forms, the ancient entity)
    float lod;               // how far off its plainer model takes over (x the usual; 1 by default)
    col3 tint;
    float flash;
    col3 flash_color;
    bool hidden;
    bool settled;            // posed at least once
    bool posed;              // drawn near to since it last moved: its limbs want posing
    // the pose, worked out by rig_animate
    xf_t whole;
    xf_t part[P_COUNT];
} rig_t;

void rig_build(rig_t *r, creature_t kind, int variant);
void rig_set_hat(rig_t *r, bool on);
void rig_animate(rig_t *r, float dt, const pose_t *p);
// at: the actor (its middle, as the Unreal capsule's) and the way it faces
void rig_draw(rig_t *r, vec3 at, float yaw);
void rig_set_eye(vec3 eye, float lod);   // the camera, for picking near or far models (lod: x how far off)
// Frees every model built (between chapters)
void rig_clear_cache(void);

#pragma once
#include "common.h"

// Sound effects, made by tools/make_audio.py (the Unreal version's) and make_audio_more.py
typedef enum {
    SFX_JUMP, SFX_DOUBLEJUMP, SFX_LAND, SFX_FOOTSTEP, SFX_SWIPE, SFX_POUNCE, SFX_GROUNDPOUND, SFX_HIT, SFX_POOF,
    SFX_HURT, SFX_MEOW, SFX_PURR, SFX_HISS, SFX_CATNIP, SFX_PICKUP, SFX_STYRO, SFX_VELCRO, SFX_TALK, SFX_MENUMOVE,
    SFX_MENUSELECT, SFX_PAUSE, SFX_OBJECTIVE, SFX_CHECKPOINT, SFX_BARK, SFX_GROWL, SFX_LASERWARN, SFX_LASERBLAST,
    SFX_EXPLOSION, SFX_ALARM, SFX_WELD, SFX_ZAP, SFX_STEAM, SFX_HYPERSPACE, SFX_CHEER, SFX_BOING, SFX_SPLASH,
    SFX_HATCRAFT, SFX_CHAPTERSTART, SFX_CHAPTERCOMPLETE, SFX_DEATH, SFX_CLANG, SFX_GUN, SFX_ONEUP,
    SFX_CHIRP, SFX_ROAR, SFX_PORTAL, SFX_CORRECT, SFX_WRONG,
    // chapter 10
    SFX_ROBOTSTEP, SFX_ROBOTHURT, SFX_BEEP, SFX_FORCEFIELD, SFX_DRONE,
    // part two
    SFX_ENGINE, SFX_BAZOOKA, SFX_BOOST, SFX_GO, SFX_RING, SFX_CRUSH,
    // Leo's voice (he's no cat)
    SFX_LEOHURT, SFX_LEOFALL, SFX_LEODOWN,
    SFX_COUNT
} sfx_t;

typedef enum {
    MUS_NONE, MUS_TITLE, MUS_CRANBERRY, MUS_CHINATOWN, MUS_PIRATES, MUS_CRISIS, MUS_JUNGLE, MUS_LABYRINTH,
    MUS_DIMENSION, MUS_STATION, MUS_WHISKERTRON,
    MUS_RACE, MUS_EMERGENCY, MUS_TRUCK, MUS_ROCKET, MUS_SINGULARITY, MUS_FINALE,
    MUS_COUNT
} music_t;

void sound_init(void);
void sound_update(void);
// Where the ears are, each frame: one listener, or one for each half of the screen (a sound is heard
// by the nearer)
void sound_listener(int i, vec3 pos, float yaw);
void sound_listeners(int n);
// at NULL: flat (menus, voices); otherwise it fades over 40 m and pans
void sfx(sfx_t s, float volume);
void sfx_at(sfx_t s, vec3 at, float volume);
void music_play(music_t m);
void music_enable(bool on);
void music_volume(float k);   // 0..1 (quieter while paused)
void sound_stop_all(void);
// A vehicle's engine, looping on its own channel: level 0 (off) .. 1, pitch 0.5 .. 2
void sound_engine(float level, float pitch);

#include <libdragon.h>
#include "sound.h"

#define CHANNELS 13          // sound effects
#define ENGINE_CH CHANNELS   // a vehicle's engine
#define MUSIC_CH (CHANNELS + 1)   // stereo music takes two channels
#define VARIANTS 3

static const char *const files[SFX_COUNT][VARIANTS] = {
    { "Jump" }, { "DoubleJump" }, { "Land" }, { "Footstep1", "Footstep2" }, { "Swipe" }, { "Pounce" }, { "GroundPound" },
    { "Hit" }, { "Poof" }, { "Hurt" }, { "Meow1", "Meow2", "Meow3" }, { "Purr" }, { "Hiss" }, { "Catnip" }, { "Pickup" },
    { "Styro" }, { "Velcro" }, { "Talk" }, { "MenuMove" }, { "MenuSelect" }, { "Pause" }, { "Objective" }, { "Checkpoint" },
    { "Bark" }, { "Growl" }, { "LaserWarn" }, { "LaserBlast" }, { "Explosion" }, { "Alarm" }, { "Weld" }, { "Zap" },
    { "Steam" }, { "Hyperspace" }, { "Cheer" }, { "Boing" }, { "Splash" }, { "HatCraft" }, { "ChapterStart" },
    { "ChapterComplete" }, { "Death" }, { "Clang" }, { "Gun" }, { "OneUp" }, { "Chirp1", "Chirp2" }, { "Roar" },
    { "Portal" }, { "Correct" }, { "Wrong" },
    { "RobotStep" }, { "RobotHurt" }, { "Beep" }, { "ForceField" }, { "Drone" },
    { "Engine" }, { "Bazooka" }, { "Boost" }, { "Go" }, { "Ring" }, { "Crush" },
    { "LeoHurt1", "LeoHurt2" }, { "LeoFall" }, { "LeoDown" },
};

static const char *const music_files[MUS_COUNT] = {
    NULL, "MusicTitle", "MusicCranberry", "MusicChinatown", "MusicPirates", "MusicCrisis", "MusicJungle",
    "MusicLabyrinth", "MusicDimension", "MusicStation", "MusicWhiskertron",
    "MusicRace", "MusicEmergency", "MusicTruck", "MusicRocket", "MusicSingularity", "MusicFinale",
};

static wav64_t *sounds[SFX_COUNT][VARIANTS];
static int variants[SFX_COUNT];
static wav64_t *music;
static music_t music_now = MUS_NONE;
static bool music_on = true;
static float music_level = 1;
static int next_ch;
static vec3 ears[2];
static float ear_yaws[2];
static int ear_count = 1;

void sound_init(void)
{
    audio_init(22050, 4);
    mixer_init(CHANNELS + 3);
    for (int i = 0; i < CHANNELS; i++) mixer_ch_set_limits(i, 16, 22050 * 1.1f, 0);
    mixer_ch_set_limits(ENGINE_CH, 16, 22050 * 2.1f, 0);
    for (int s = 0; s < SFX_COUNT; s++)
        for (int v = 0; v < VARIANTS && files[s][v]; v++) {
            char path[64];
            snprintf(path, sizeof path, "rom:/sfx/%s.wav64", files[s][v]);
            FILE *f = fopen(path, "rb");
            if (!f) continue;
            fclose(f);
            sounds[s][variants[s]++] = wav64_load(path, NULL);   // streamed from the ROM: RAM is short
        }
}

void sound_update(void) { mixer_try_play(); }

void sound_listener(int i, vec3 pos, float yaw)
{
    ears[i] = pos;
    ear_yaws[i] = yaw;
}

void sound_listeners(int n) { ear_count = n; }

static void play(sfx_t s, const vec3 *at, float volume)
{
    if (!variants[s]) return;
    float l = volume, r = volume;
    if (at) {
        // the Unreal version's falloff: full within 6 m, gone by 46
        int e = ear_count > 1 && vdist(*at, ears[1]) < vdist(*at, ears[0]);
        vec3 d = vsub(*at, ears[e]);
        float dist = vlen(d);
        float att = clampf(1 - (dist - 600) / 4000, 0, 1);
        if (att <= 0.01f) return;
        vec3 right = yaw_vec(ear_yaws[e] + 90);
        float pan = dist > 50 ? clampf(vdot(vmul(d, 1 / dist), right), -1, 1) : 0;
        l = volume * att * (1 - 0.6f * maxf(0, pan));
        r = volume * att * (1 + 0.6f * minf(0, pan));
    }
    // a free channel, or the one used longest ago
    int ch = next_ch;
    for (int i = 0; i < CHANNELS; i++) {
        int c = (next_ch + i) % CHANNELS;
        if (!mixer_ch_playing(c)) { ch = c; break; }
    }
    next_ch = (ch + 1) % CHANNELS;
    wav64_t *w = sounds[s][rand() % variants[s]];
    wav64_play(w, ch);
    mixer_ch_set_vol(ch, l * 0.8f, r * 0.8f);
}

void sfx(sfx_t s, float volume) { play(s, NULL, volume); }
void sfx_at(sfx_t s, vec3 at, float volume) { play(s, &at, volume); }

static void apply_music_volume(void)
{
    float v = music_on ? 0.5f * music_level : 0;
    if (music) mixer_ch_set_vol(MUSIC_CH, v, v);
}

void music_play(music_t m)
{
    if (m == music_now) return;
    if (music) {
        mixer_ch_stop(MUSIC_CH);
        rspq_wait();
        wav64_close(music);
        music = NULL;
    }
    music_now = m;
    if (m == MUS_NONE) return;
    char path[64];
    snprintf(path, sizeof path, "rom:/music/%s.wav64", music_files[m]);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    fclose(f);
    music = wav64_load(path, NULL);
    wav64_set_loop(music, true);
    wav64_play(music, MUSIC_CH);
    apply_music_volume();
}

void music_enable(bool on)
{
    music_on = on;
    apply_music_volume();
}

void music_volume(float k)
{
    music_level = clampf(k, 0, 1);
    apply_music_volume();
}

void sound_stop_all(void)
{
    for (int i = 0; i < CHANNELS; i++) mixer_ch_stop(i);
    sound_engine(0, 1);
}

void sound_engine(float level, float pitch)
{
    static bool on;
    wav64_t *w = variants[SFX_ENGINE] ? sounds[SFX_ENGINE][0] : NULL;
    if (!w) return;
    if (level <= 0.01f) {
        if (on) { mixer_ch_stop(ENGINE_CH); on = false; }
        return;
    }
    if (!on) {
        wav64_set_loop(w, true);
        wav64_play(w, ENGINE_CH);
        on = true;
    }
    mixer_ch_set_freq(ENGINE_CH, 22050 * clampf(pitch, 0.4f, 2));
    mixer_ch_set_vol(ENGINE_CH, level * 0.45f, level * 0.45f);
}

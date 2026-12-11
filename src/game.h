#pragma once
// The game: its state, everything in a chapter, and the modules' interfaces. Ported from the
// Unreal version's game mode (SparkyGameMode*.cpp), character, props and enemies.

#include <libdragon.h>
#include "common.h"
#include "body.h"
#include "input.h"
#include "rig.h"
#include "save.h"
#include "sound.h"
#include "world.h"

// ---------------------------------------------------------------- the story's words

// Who is talking (picks the dialog portrait)
typedef enum {
    WHO_NONE, WHO_SPARKY, WHO_LEO, WHO_ELDER, WHO_LOCAL, WHO_CAPTAIN, WHO_MEATBALL, WHO_CROWD, WHO_FLUFF, WHO_CHIEF,
    WHO_SCIENTIST, WHO_PRINCESS, WHO_GUARDIAN, WHO_ENTITY, WHO_ECHO, WHO_BEING, WHO_PROFESSOR, WHO_ROBOT,
    WHO_COMMANDER, WHO_COLONIST, WHO_RACER, WHO_CRUSHER, WHO_NULL,   // part two
    WHO_COUNT
} who_t;
typedef struct { who_t who; const char *text; } line_t;

typedef struct {
    const char *title, *place;
    const line_t *intro, *outro;
    int intro_n, outro_n;
} story_chapter_t;
const story_chapter_t *story_get(int chapter);
const char *who_name(who_t w);
col3 who_color(who_t w);

// ---------------------------------------------------------------- things to pick up

typedef enum {
    PK_CATNIP, PK_STYRO, PK_PEANUTBUTTER, PK_CATFOOD, PK_TANG, PK_SOUP, PK_DRIVEPART, PK_WELDER, PK_FISH,
    PK_BERRY,     // chapter 5: moonberries
    PK_SHARD,     // chapter 7: time shards
    PK_KEY,       // chapter 8: the ancients' keys
    PK_MOTE,      // chapter 9: motes of living light
    PK_SPRITE,    // chapter 9: energy sprites that run away
    PK_KEYCARD,   // chapter 10: the station's access cards
    PK_BAZOOKA,   // part two: a bazooka, loaded (whoever picks it up carries it)
    PK_AMMO,      // ... more rockets for it (or for the vehicle's launcher)
    PK_CORE,      // stabilizer cores (chapter 16)
    PK_PART,      // stabilizer parts (chapter 20)
    PK_OXYGEN,    // chapter 4: a bottle of it
    PK_COUNT
} pickup_kind;
const char *pickup_name(pickup_kind p);

#define MAX_PICKUPS 240
typedef struct {
    bool alive, active;
    pickup_kind type;
    vec3 home, origin, pos;
    float time;
} pickup_t;

// ---------------------------------------------------------------- people

#define MAX_NPCS 40
typedef struct {
    bool alive, talk, dance;
    bool along;          // co-op: the story's Leo, riding along with player 2's Leo (not drawn)
    char id[16];
    rig_t rig;
    vec3 pos;            // its middle
    float half, yaw, home_yaw, time, talk_time;
    int shape;           // its collision (people block)
} npc_t;

// A friend tagging along: Leo or Fluffernutter
#define MAX_BUDDIES 2
typedef struct {
    bool alive;
    creature_t kind;
    body_t body;
    rig_t rig;
    float side, talk_time, stuck_time, tele_cd, idle;
    int next_quip;
} buddy_t;

// ---------------------------------------------------------------- the world's moving parts

typedef enum {
    MV_LINEAR, MV_SPIN, MV_BOB, MV_SINKER, MV_FLOAT,
    MV_CRUMBLE,   // falls away under whoever stands on it; back after its period
    MV_BLINK,     // there for a bit more than half its period, then not
    MV_CIRCLE,    // round and round: offset.x its radius (offset.y: across, if it's not a circle), offset.z up and down
    MV_SWITCHED,  // only there for a while after switch number offset.x is stepped on
} move_kind;
#define MAX_MOVERS 64
typedef struct {
    bool alive, glow_edge, gate;
    move_kind move;
    vec3 start, offset, pos, half;
    float period, time, sink, pitch, roll;
    tex_id tex;
    int shape;
    bool gone;           // (crumbled, or blinked out)
    rspq_block_t *block, *edge;
} mover_t;

typedef enum {
    HZ_LASER,      // pirate laser strike: warning ring, then the beam
    HZ_SPARKS,     // live wire arcing between two points, on and off
    HZ_STEAM,      // a vent that throws Sparky upward while it blows
    HZ_SHOCKWAVE,  // a ground slam's ring: jump it
    HZ_RIFT,       // a temporal rift: a crackling orb drifting along offset
    HZ_GRAVITY,    // a gravity distortion: inside the sphere (radius offset.x) everything floats
    HZ_LIFT,       // a beam of light that carries Sparky up (offset.z its height)
    HZ_SWEEP,      // chapter 10: a laser fence sweeping back and forth along offset
    HZ_METEOR,     // part two: a burning rock falling out of the sky (a warning ring first)
} hazard_kind;
#define MAX_HAZARDS 56
typedef struct {
    bool alive, on, done;
    hazard_kind type;
    vec3 pos, offset;
    float period, time, scale, flicker;
    uint32_t seed;
    uint8_t hit;         // the pawns a shockwave has already hit (1: Sparky, 2: Leo)
} hazard_t;

#define MAX_CHECKPOINTS 20
typedef struct { bool alive, lit; vec3 pos; float yaw, time; tex_id tex; } checkpoint_t;

#define MAX_GOALS 24
typedef struct { bool alive, active; char id[12]; vec3 pos; float radius, time; } goal_t;

#define MAX_REPAIRS 12
typedef struct { bool alive, fixed, enabled, big; char id[8]; vec3 pos; float yaw, progress, time, spark; } repair_t;

#define MAX_PODS 8
typedef struct { bool alive, loose; int clamps; float wait; vec3 pos, out, vel, rot; float time; int shape; } pod_t;

typedef struct { bool alive, gone; vec3 home, pos; float time, shot, pitch, roll; } ship_t;
extern vec3 turret_pos;

#define MAX_TELEPORTERS 14
typedef struct { bool alive; char id[8]; vec3 pos; float yaw, time; col3 color; } teleporter_t;

// (index: 0..8 chapter 8's quantum tiles; SWITCH_PAD + n: switch number n)
#define MAX_PADS 16
#define SWITCH_PAD 100
#define MAX_SWITCHES 6
typedef struct { bool alive, lit, on, locked; int index; vec3 pos; int shape; float time; } floorpad_t;

// Chapter 10: force-field doors that open with a keycard, or a switch
#define MAX_DOORS 12
typedef struct { bool alive, open; char id[12]; vec3 pos, half; float yaw, k; int shape; } door_t;

typedef enum { FX_POOF, FX_BURST, FX_SPARKS, FX_TRACER, FX_SPLASH, FX_STARS } fx_kind;
#define MAX_FX 48
typedef struct { bool alive; fx_kind type; vec3 pos, to; col3 color; float size, life, age; uint32_t seed; } fx_t;

// ---------------------------------------------------------------- enemies

typedef enum {
    EN_BOGBLOB,     // chapter 1: a hopping lump of cranberry jelly
    EN_ALLEYCAT,    // chapter 2: crouches, hisses, lunges
    EN_MEATBALL,    // chapter 2 boss: lunges, and leaps to slam out shockwaves
    EN_PIRATEDOG,   // chapter 3: Captain Crotch Sniffer's boarders, with cutlasses
    EN_CAPTAIN,     // chapter 6 boss: Captain Crotch Sniffer himself
    EN_WRAITH,      // chapter 8: ghostly cats in the warrior princess's trial
    EN_GUARDIAN,    // chapter 8 boss: the shapeshifting guardian of the Labyrinth
    EN_ROBOT,       // chapter 10: the station's mechanical guards
    EN_PROFESSOR,   // chapter 10 boss: Professor Whiskertron
    EN_TURRET,      // part two: a cannon that turns and fires rockets
    EN_ORB,         // a floating shield orb that fires lasers
    EN_CRUSHER,     // chapter 13 boss: the junk king's giant robot
    EN_MECH,        // chapter 22 boss: Captain Crotch Sniffer's Mega Sniffer
    EN_NULL,        // chapter 24 boss: the Null, the hunger at the heart of the singularity
    // all over (see arena.c)
    EN_SPIKER,      // a bog blob with a prickly top: no stomping it (a ground pound's all right)
    EN_GUNNER,      // a pirate (or a robot) with a blaster, who keeps his distance
    EN_BRUTE,       // a big tough one: a pirate, a robot, a cat, a blob or a wraith (brute_kind)
    EN_DRONE,       // hovers about overhead, shooting, and swoops
} enemy_kind;
typedef enum { ES_IDLE, ES_CHASE, ES_WINDUP, ES_ATTACK, ES_RECOVER, ES_HURT, ES_LEAP, ES_DIZZY } enemy_state;

// a brute's (or a gunner's: pirate or robot) variant
enum { BRUTE_PIRATE, BRUTE_ROBOT, BRUTE_CAT, BRUTE_BLOB, BRUTE_WRAITH };
#define MAX_ENEMIES 28
typedef struct {
    bool alive, dead;
    enemy_kind type, act;   // act: how it fights (the Captain like his crew, wraiths like alley cats...)
    int form;               // the Guardian's shape, the Professor's phase
    bool charge, summoned;
    enemy_state state;
    float state_time, dead_time, flash, cooldown, leash, aggro, wander_yaw, wander_time, laser_t;
    int hp, max_hp, lunges;
    int target;             // co-op: who it's after (0 Sparky, 1 Leo)
    bool shielded;          // can't be hurt (the Null, while its orbs stand)
    float fire_cd;          // turrets, orbs, the mech's rockets
    float guard;            // just been hit: can't be again for a moment (bosses, brutes)
    int ambush;             // one of an ambush's (its number + 1)
    bool hit_this;
    vec3 home;
    body_t body;
    rig_t rig;
} enemy_t;

// ---------------------------------------------------------------- Sparky

#define MAX_HEALTH 5
typedef struct {
    body_t body;
    rig_t rig;
    int health;
    float invuln, down_time, attack_time, flip_time, slam_time, cling_cd, zone_gravity, zone_time, base_gravity;
    float step_time, crouch_amount, ice;
    bool down, pounce, pounce_used, double_used, big, sneaking, model_hidden, cling, welding, hat, welder, god;
    int slam_state;           // 0 none, 1 hanging, 2 falling
    vec3 cling_normal;
    int interact;             // the NPC in reach (-1: none)
    bool hit_this_swing[MAX_ENEMIES];
    vec3 checkpoint;
    float checkpoint_yaw;
    bool has_checkpoint;
    // the camera's, on the title and in the cutscenes
    bool cinematic, attract;
    vec3 cine_pos, cine_look, attract_center;
    float attract_radius, attract_angle;
    // part two: rockets in the bazooka
    int ammo;
    float fire_cd;
} player_t;

// ---------------------------------------------------------------- the game

typedef enum { GS_TITLE, GS_STORY, GS_PLAYING, GS_PAUSED, GS_CUTSCENE, GS_QUESTION, GS_CLEAR, GS_GAMEOVER, GS_END, GS_SELECT } gstate_t;
typedef enum { AFTER_PLAY, AFTER_NEXT, AFTER_END } after_t;

#define MAX_CONVO 12
#define LINE_LEN 300
typedef struct {
    gstate_t state;
    int chapter;
    float state_time, chapter_time, real_time;
    // story pages
    const line_t *pages;
    int page_count, page;
    after_t after;
    // dialog
    line_t convo[MAX_CONVO];
    char convo_text[MAX_CONVO][LINE_LEN];
    int convo_n, convo_i;
    float convo_time;
    void (*convo_then)(void);
    line_t radio_line;
    char radio_text[LINE_LEN];
    float radio_time;
    line_t radio_queue[8];
    char radio_queue_text[8][LINE_LEN];
    int radio_n;
    char message[64];
    col3 message_color;
    float message_time;
    // a question (the riddles)
    who_t q_who;
    char q_text[LINE_LEN];
    const char *q_opts[4];
    int q_n, q_choice;
    void (*q_then)(int);
    // menus
    int menu_index, select_chapter;
    bool records;             // the title's chapter line shows its records
    // choosing who's who (two players): what each is on (0 Sparky, 1 Leo), and whether that's settled
    int pick[2], pick_chapter;
    bool picked[2];
    float pick_clash;         // both want the same one: the moment's buzz
    // progress
    int lives, catnip, catnip_total;
    float down_timer;
    bool new_record;
    // the boss on the health bar
    int boss;
    char boss_name[24];
    // chapter 1
    int styro, supplies;          // (of STYRO_ALL blocks)
    bool hat, drive_part, met_elder;
    // chapter 2
    int wave;
    bool cage_shut;
    float wave_delay;
    // chapter 3
    int pods_left;
    float laser_timer, hyper_time, captain_taunt;
    // chapter 4
    float oxygen, crisis_time;
    int repairs, leo_report;
    bool crisis_on;
    float float_amount;        // how far the chapter 4 crates have drifted up
    // chapter 5
    int ch5_phase, berries, fluff_spot;
    float trust;
    // chapter 6
    int ch6_wave;
    // chapter 7
    int shards;
    // chapter 8
    int keys, princess_wave, riddles;
    bool pads_solved, guardian_up;
    // chapter 9
    int motes, sprites;
    // chapter 10
    int cards, ch10_phase, guards_down, consoles;
    bool cell_open, prof_up;
    float alarm_t;
    // part two: a chapter's phase, what's been counted, and a clock running down (< 0: none)
    int p2_phase, p2_count, p2_count2, p2_goal;
    float p2_timer, p2_t;
    bool p2_flag;
    // floor switches: how long each is still on
    float switch_t[MAX_SWITCHES];
    int tickets;               // chapter 2
    int trials;                // chapter 5: how many times Fluffernutter's been won over
} game_t;

// ---------------------------------------------------------------- co-op: one's Sparky, one's Leo

typedef struct {
    bool on;                  // two players (kept across chapters)
    bool swap;                // player 1 plays Leo, player 2 Sparky (kept too)
    int buddy;                // the Leo buddy player 2 drives (-1: none)
    int npc;                  // the story's Leo riding along with him (-1: none)
    controls_t pad;           // this frame's controls for Leo
    int picker;               // who picked up the thing being picked up (0 Sparky, 1 Leo)
    int health, slam_state, interact;
    bool down, double_used, air_punch, crouching;
    int ammo;                 // rockets in Leo's bazooka
    float fire_cd;
    float down_time, invuln, attack_time, flip_time, slam_time, zone_time, step_time, leash_time, catch_cd;
    bool hit_this_swing[MAX_ENEMIES];
    // Sparky going to Leo's side: chosen for when he's back from a lost life; waiting for Leo to land,
    // a moment's rest, and how long to mention it on the screen
    bool to_leo;
    float to_leo_time, to_leo_cd, to_leo_hint, to_leo_wait;
} coop_t;
extern coop_t coop;

// coop.c
void coop_chapter_start(void);       // after a chapter is built: hand Leo to player 2
void coop_set(bool on);              // join or drop out (from the menus, or player 2's Start)
bool coop_driving(void);             // player 2 has a Leo in this chapter (and a pad plugged in)
bool coop_drives(int buddy);         // ... this one
bool coop_active(void);              // two players, with both pads plugged in
bool coop_swapped(void);             // ... and player 1 is Leo
bool coop_split(void);               // a screen each
void coop_sparky(const controls_t *c, float dt);   // L: Sparky to Leo's side
void coop_sparky_back(void);         // (he's back from a fall or a lost life)
bool coop_sparky_waits(float dt);    // (not back just yet: Leo's in the air)
bool coop_can_go_to_leo(void);
void coop_leo_out(void);             // (out of a race: he's a passenger again)
void coop_buddy_update(buddy_t *b, float dt);
void coop_hurt(int amount, vec3 from);
void coop_bounce(float vz, bool reset_jumps);

// Who enemies and hazards care about: 0 Sparky, 1 Leo (when player 2 plays him). NULL when that
// one isn't in play (Leo not joined, or knocked out; Sparky down)
#define PAWNS 2
body_t *pawn_body(int i);
void pawn_hurt(int i, int amount, vec3 from);
void pawn_bounce(int i, float vz, bool reset_jumps);
void pawn_zone_gravity(int i, float scale);
body_t *pawn_any(void);              // one of them at random (where the lasers aim)
static inline vec3 pawn_feet(const body_t *b) { return V(b->pos.x, b->pos.y, body_feet(b)); }

// ---------------------------------------------------------------- the cameras

// 0 follows Sparky, 1 Leo (on his own half of the screen, in co-op)
typedef struct {
    float yaw, yaw_target, pitch, dist, pitch_used, dist_used, idle, shake;
    float swing;              // which way it's swinging round something (-1, 0, 1)
    int zoom;
    bool live;                // following already (else it starts right behind)
    vec3 pos, focus, look;
} view_cam_t;
extern view_cam_t cams[2];

// camera.c
void camera_init(void);
void camera_place(int i, vec3 pos, float yaw);   // straight behind it at once
void cameras_update(const controls_t *c, float dt);
void camera_shake(int i, float amount);
void shake_all(float amount);
void shake_near(vec3 at, float range, float amount);   // a bang: felt by whoever's near it

extern game_t game;
extern player_t player;
extern pickup_t pickups[MAX_PICKUPS];
extern npc_t npcs[MAX_NPCS];
extern buddy_t buddies[MAX_BUDDIES];
extern mover_t movers[MAX_MOVERS];
extern hazard_t hazards[MAX_HAZARDS];
extern checkpoint_t checkpoints[MAX_CHECKPOINTS];
extern goal_t goals[MAX_GOALS];
extern repair_t repairs[MAX_REPAIRS];
extern pod_t pods[MAX_PODS];
extern ship_t ship;
extern teleporter_t teleporters[MAX_TELEPORTERS];
extern floorpad_t pads[MAX_PADS];
extern door_t doors[MAX_DOORS];
extern fx_t fxs[MAX_FX];
extern enemy_t enemies[MAX_ENEMIES];

// how many of each there are to find
#define STYRO_ALL 8       // chapter 1
#define TICKETS_ALL 3     // 2
#define CAGE_ROUNDS 5
#define PODS_ALL 6        // 3
#define CONDUITS_ALL 7    // 4
#define BERRIES_ALL 5     // 5
#define SHARDS_ALL 6      // 7
#define KEYS_ALL 4        // 8
#define MOTES_ALL 5       // 9
#define SPRITES_ALL 8
#define CARDS_ALL 4       // 10

static inline bool playing(void) { return game.state == GS_PLAYING; }

// ---------------------------------------------------------------- game.c

void game_init(void);
void game_update(const controls_t *c, const controls_t *c2, float dt);
void converse(const line_t *lines, int n, void (*then)(void));
void radio(who_t who, const char *text);
void message(const char *text, col3 color);
void ask(who_t who, const char *question, const char *const *options, int n, void (*then)(int));
void chapter_won(void);
void activate_goal(const char *id);
int find_npc(const char *id);
int foes_left(void);
// events from the world
void on_pickup(pickup_t *p);
void on_enemy_killed(enemy_t *e);
void on_talk(npc_t *n);
void on_repaired(repair_t *r);
void on_pod_detached(pod_t *p);
void on_goal(goal_t *g);
void on_checkpoint(void);
void on_player_down(void);
void on_fell(void);
void on_pad_step(floorpad_t *p);
void on_guardian_shift(int form);
void on_professor_shift(int form);
const char *objective(void);

// chapters.c: chapters 5-10's scripts
void late_reset(void);
void late_begin(void);
void late_tick(float dt);
void late_pickup(pickup_t *p);
void late_talk(npc_t *n);
void late_goal(goal_t *g);
void late_enemy_killed(enemy_t *e);
const char *late_objective(void);
void ch8_reset_pads(void);

// levels.c
typedef struct { vec3 start; float yaw; music_t music; } level_setup_t;
level_setup_t levels_build(int chapter);
// places the chapter scripts need to know about
extern const vec3 spot_ch5_forest, spot_ch5_fluff[3], spot_ch6_wave1[4], spot_ch6_wave2[4], spot_ch6_captain;
extern const vec3 spot_ch8_hub, spot_ch8_lab, spot_ch8_arena, spot_ch8_riddles, spot_ch9_sprite_mote;
extern const vec3 spot_ch10_bridge, spot_ch10_prof, spot_ch10_cell;

// actors.c: spawning (levels and scripts) and running the props
void actors_clear(void);
void actors_build_models(void);
pickup_t *spawn_pickup(pickup_kind type, vec3 pos, bool active);
npc_t *spawn_npc(creature_t kind, int variant, vec3 feet, float yaw, const char *id, bool talk, bool dance);
buddy_t *spawn_buddy(creature_t kind, vec3 pos, float side);
mover_t *spawn_mover(vec3 c, vec3 half, tex_id tex, col3 col, move_kind mv, vec3 offset, float period, float phase, bool glow);
hazard_t *spawn_hazard(hazard_kind type, vec3 pos, vec3 offset, float period, float phase);
checkpoint_t *spawn_checkpoint(vec3 feet, float yaw, tex_id tex);
goal_t *spawn_goal(const char *id, vec3 feet, float radius, bool active);
repair_t *spawn_repair(const char *id, vec3 pos, float yaw, bool big);
pod_t *spawn_pod(vec3 pos, vec3 out);
teleporter_t *spawn_teleporter(const char *id, vec3 pos, float yaw, col3 color);
floorpad_t *spawn_pad(vec3 pos, int index);
door_t *spawn_door(const char *id, vec3 c, vec3 half, float yaw);
void spawn_ship(vec3 pos);
void fx_spawn(fx_kind type, vec3 at, col3 color, float size);
void fx_tracer(vec3 from, vec3 to, col3 color);
void actors_update(float dt);
void actors_view(int pawn, vec3 focus);   // whose screen the next actors_draw is for, and where they are
void actors_draw(const T3DViewport *vp, vec3 eye, float far);
void actors_draw_glow(const T3DViewport *vp, vec3 eye, float far);
repair_t *repair_near(void);
bool pods_try_slam(vec3 where);   // true: a pod came off (the slammer bounces)
void buddy_poof_to_sparky(buddy_t *b);
// a spot beside a (seen from yaw) for somebody this half tall, with a floor no further down than drop
vec3 spot_beside(const body_t *a, float yaw, float half, float drop);
void npc_set_pos(npc_t *n, vec3 feet);
void door_open(const char *id);
void buddy_quip_lines(creature_t kind, int chapter, const line_t **lines, int *n);

// enemy.c
enemy_t *spawn_enemy(enemy_kind type, vec3 feet, float yaw, int variant);
void enemy_set_leash(enemy_t *e, float r);
void enemy_take_hit(enemy_t *e, int damage, vec3 from, bool stomp);
void enemy_heal(enemy_t *e, int n);
float enemy_top(const enemy_t *e);
bool enemy_close(vec3 p);   // one that moves, near enough to fight
bool enemy_is_boss(const enemy_t *e);
bool enemy_is_small(const enemy_t *e);   // (a stomp hurts it twice as much)
bool enemy_prickly(const enemy_t *e);    // no landing on its head
void enemies_update(float dt);
void enemies_draw(const T3DViewport *vp, vec3 eye, float far);

// arena.c: ambushes. Come near one and a ring of light shuts round you, till every wave's beaten.
// waves: a letter for each enemy, '|' between waves:
//   b blob  s spiker  c alley cat  d pirate  g pirate gunner  r robot  h robot gunner  w wraith  o drone
//   and brutes: B blob  C cat  D pirate  R robot  W wraith
typedef struct {
    bool alive, armed;
    char id[12];
    vec3 c;
    float r;
    const char *waves;
    int wave, waves_n;
    int state;               // 0 waiting, 1 fighting, 2 beaten
    float t;
} ambush_t;
#define MAX_AMBUSHES 12
ambush_t *ambush_add(const char *id, vec3 c, float r, const char *waves, bool armed);
void ambush_arm(const char *id);
bool ambush_beaten(const char *id);
const char *ambush_status(void);   // what's left to beat ("": no ambush on)
int ambush_spawn(const char *letters, vec3 c, float r, float face);   // one wave's enemies, round c
void on_ambush_beaten(const char *id);   // game.c, chapters.c, chapters2.c
void late_ambush_beaten(const char *id);
void part2_ambush_beaten(const char *id);
void arena_hold(body_t *b, vec3 c, float r);   // keeps it within r of c
void arena_clear(void);
void arena_update(float dt);
void arena_draw_glow(void);

// course.c: platforms to jump along, from a table. Each: what it is, where its top is, and how big.
typedef struct {
    char k;                 // s stone  c crumbles  b B blinks (B: the other half of the beat)  m moves by (a, b, c)
                            // o circles (radius a, c up and down)  t there while switch a is on
                            // K a stone with a checkpoint (facing a)  W switch a (on for period seconds, on a stone)
    float x, y, z, h;       // its top's middle, and its half width
    float a, b, c, period, phase;
} plat_t;
void course(const plat_t *p, int n, tex_id stone, tex_id odd, tex_id check);
#define COURSE(arr, stone, odd, check) course(arr, sizeof arr / sizeof arr[0], stone, odd, check)

// player.c
void player_init(void);
void player_reset_for_chapter(void);
void player_update(const controls_t *c, float dt);
void player_draw(void);
void player_animate(float dt);
void player_place(vec3 pos, float yaw);
void player_set_checkpoint(vec3 pos, float yaw);
void player_respawn(void);
void player_fell_out(void);
void player_hurt(int amount, vec3 from);
void player_heal(int amount);
void player_bounce(float vz, bool reset_jumps);
void player_set_hat(bool on);
void player_set_form(bool fluffernutter);
void player_set_gravity(float scale);
void player_set_zone_gravity(float scale);
void player_set_ice(float a);
void player_cinematic(bool on, vec3 pos, vec3 look);
void player_attract(bool on, vec3 center, float radius);
static inline vec3 player_feet(void) { return V(player.body.pos.x, player.body.pos.y, body_feet(&player.body)); }
static inline void player_shake(float amount) { camera_shake(0, amount); }

// hud.c
void hud_init(void);
void hud_draw(void);

// render.c
void render_init(void);
void render_frame(void);

#include "part2.h"

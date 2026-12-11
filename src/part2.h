#pragma once
// Part two (chapters 11-24, "The Singularity"): go-karts, monster trucks and a rocket for
// Sparky to drive (Leo riding along at the gun), races against rivals, flights through rings and
// asteroid fields, the bazooka, turrets, the pirate armada, and the singularity itself.
// (Included at the end of game.h.)

// ---------------------------------------------------------------- rides (ride.c)

typedef enum { RIDE_NONE, RIDE_KART, RIDE_TRUCK, RIDE_ROCKET } ride_kind;

// a wheeled vehicle's state, and how it handles (Sparky's, and the rivals')
typedef struct {
    float speed;          // along where it points, cm/s (negative: reversing)
    float ground_vz;      // how fast the ground's been rising under it (ramps launch it)
    float pitch, roll;    // drawn
    float spin, spin_len; // spinning out (seconds left, of how many)
    float spin_safe;      // can't be spun out again yet (seconds)
    float boost;          // turbo (seconds left)
    float wheel;          // wheel turn, for drawing
    float turned;         // how far round the wheels have rolled (degrees), for drawing
    float bonk;           // since the last wall bump
} kstate_t;
typedef struct { float max_speed, accel, brake, reverse, drag, steer, grip, hop, wheel_r; } ktune_t;
typedef struct { float gas, brake, steer; bool hop; } drive_t;
extern const ktune_t tune_kart, tune_truck;
// One step of driving: the controls, the handling, how far off the road (0..1)
void kart_drive(body_t *b, kstate_t *k, drive_t in, const ktune_t *t, float offroad, float dt);

typedef struct {
    ride_kind kind;
    kstate_t k;
    float pitch;          // the rocket's
    float boost_meter;    // the rocket's boost: 0..1
    float steer;          // the stick, eased
    float fire_cd;
    float gun_yaw, gun_cd;   // Leo at the gun: where he aims (relative to the ride), cooldown
    bool leo;             // Leo's aboard
    int aboard;           // chapter 18: citizens in the truck's bed
    float hit_cd[MAX_ENEMIES];
} ride_t;
// 0: Sparky's; 1: Leo's, when player 2's in one of his own (karts and rockets; a truck they share)
extern ride_t rides[2];
#define ride rides[0]
static inline bool riding(void) { return ride.kind != RIDE_NONE; }
bool leo_riding(void);                // player 2's Leo has a vehicle of his own
bool rides_apart(void);               // this chapter's is the kind they'd have one each of

void rides_build_models(void);
void ride_begin(ride_kind k);         // Sparky climbs in (player.body becomes the vehicle's)
void ride_end(void);
void ride_begin_leo(void);            // ... and Leo gets one like it, beside him
void ride_end_leo(void);
void ride_placed(int who);            // he's been moved: stop dead
void ride_update(int who, const controls_t *c, float dt);
void ride_camera(int who, const controls_t *c, float dt);
void ride_hurt(int who, vec3 from);   // knocked about (player_hurt, coop_hurt)
void ride_draw(int who);
vec3 part2_eye(void);                 // the camera being drawn for
void ride_draw_glow(void);
bool coop_gunner(void);               // player 2 is at the gun of Sparky's (coop.c)
bool kart_spin(kstate_t *k, float seconds);   // spin it out (false: it's only just been)
// a kart (rivals): paint, rider, its state
void kart_draw(vec3 feet, float yaw, const kstate_t *k, col3 paint, rig_t *rider, float tint_k);

// ---------------------------------------------------------------- races (race.c)

void track_begin(void);
void track_add(vec3 p, float width);
// road: its texture; floating: no ground under it (falling off puts you back on); curbs at
// the corners
void track_build(tex_id road, bool floating);
// laps, how many rivals, who drives them, how fast (0..1)
void race_setup(int laps, int rivals, const creature_t *riders, const int *variants, const col3 *paints, float skill);
void race_begin(void);                // the grid and the countdown
void race_clear(void);
void race_ease(void);                 // lost one: the rivals ease off a little
void race_update(float dt);
void race_draw(void);
bool race_active(void);               // set up in this chapter
void race_join(void);                 // Leo's just got a kart: where he starts
void race_fell(int who);              // back on the track, a moment lost
bool race_running(void);              // green flag to chequered flag
float race_countdown(void);           // > 0: still counting
int race_place(int who);              // 1st.. (0 Sparky, 1 Leo)
int race_lap(int who);
int race_laps(void);
int race_finished_place(void);        // 0: still racing
float race_clock(void);
float track_offroad(vec3 p);
void track_respawn(vec3 p, vec3 *at, float *yaw);
bool race_shot(vec3 a, vec3 b);       // a shot hits a rival: it spins out
bool race_target(vec3 from, vec3 dir, float cone, float range, vec3 *out);
void race_bump_player(void);
void race_boost_pad(vec3 p, float yaw);
void race_item(vec3 p);               // an item box (rockets for the kart's launcher), back a while after it's taken

// ---------------------------------------------------------------- space (space.c)

typedef enum { FLY_FIGHTER, FLY_FLAGSHIP } flyer_kind;

void ring_add(vec3 p, float yaw, float pitch, float radius);
void asteroid_add(vec3 p, float r, vec3 drift);
void asteroid_field(vec3 center, vec3 half, int n, float rmin, float rmax, int seed, const vec3 *avoid, int navoid, float clear);
void spawn_flyer(flyer_kind k, vec3 p);
void space_bounds(vec3 center, float radius);
void space_clear(void);
void space_update(float dt);
void space_draw(void);
void space_draw_glow(void);
int rings_passed(void);
int rings_total(void);
int ring_next(void);                  // the next ring to fly through (-1: none left)
vec3 ring_pos(int i);
void ring_sway(vec3 amp, float period);   // the last ring added moves to and fro
void rings_lock(bool on);             // no going through any for now
bool rings_locked(void);
void space_belt(void);                // the asteroids keep turning up ahead, however long the way
int flyers_left(void);
int flyers_down(void);
float flagship_health(void);          // 0..1 (-1: none)
bool space_shot(vec3 a, vec3 b, int dmg, vec3 *hit);   // a shot hits a flyer or an asteroid
bool space_target(vec3 from, vec3 dir, float cone, float range, vec3 *out);
void space_explode(vec3 at, float r, int dmg);

// ---------------------------------------------------------------- weapons (weapons.c)

typedef enum { SHOT_ROCKET, SHOT_SOUP, SHOT_LASER, SHOT_EROCKET, SHOT_ELASER } shot_kind;
void shot_fire(shot_kind k, vec3 from, vec3 dir, float extra_speed);
void explode(vec3 at, float r, int dmg, bool friendly);
// the nearest thing worth shooting within cone degrees of dir (enemies, flyers, rivals)
bool aim_target(vec3 from, vec3 dir, float cone, float range, vec3 *out);
vec3 aim_assist(vec3 from, vec3 dir, float cone, float range);
// on foot: B with rockets in the bazooka (the one holding it: Sparky or Leo)
bool bazooka_fire(body_t *b, float pitch);
void bazooka_draw(vec3 at, float yaw, float half, bool leo);

// junk cars to flatten with the monster truck
void spawn_junk(vec3 feet, float yaw, int look);
int junk_left(void);
int junk_crushed(void);
bool junk_crush_near(vec3 p, float r, float speed);   // the truck's run into some

// the singularity: pulls everything toward c (reach, strength cm/s at the core's edge), and
// hurts at its core
void singularity_set(vec3 c, float reach, float pull, float core);
void singularity_off(void);
bool singularity_on(void);
vec3 singularity_pos(void);
vec3 singularity_drift(vec3 p);         // how fast it drags something at p

// all of part two's things together
void part2_clear(void);
void part2_update(float dt);
void part2_draw(const T3DViewport *vp, vec3 eye, float far);
void part2_draw_glow(const T3DViewport *vp, vec3 eye, float far);
bool part2_visible(vec3 p, float r);   // in the view (for this frame's drawing)

// ---------------------------------------------------------------- the chapters (levels2.c, chapters2.c)

level_setup_t levels2_build(int chapter);
void part2_placed(void);              // after Sparky's put at the start: into the vehicle, onto the grid
void part2_reset(void);
void part2_begin(void);
void part2_tick(float dt);
void part2_pickup(pickup_t *p);
void part2_talk(npc_t *n);
void part2_goal(goal_t *g);
void part2_enemy_killed(enemy_t *e);
void part2_fell(void);                // fell off the world (in a vehicle chapter: back on track)
const char *part2_objective(void);
void on_mech_shift(int form);
void on_null_shift(int form);
void part2_hud(void);                 // hud.c's: the race, the rings, the timer, rockets
// where the chapters' scripts need to know about
extern const vec3 spot_ch12_shuttle, spot_ch14_ship, spot_ch16_rocket, spot_ch18_evac, spot_ch20_prof, spot_ch24_core;

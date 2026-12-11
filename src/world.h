#pragma once
// The static world of a chapter, as the Unreal version's ALevelGeo built it: textured blocks,
// cylinders and ramps with the lighting baked into their vertex colours, decoration without
// collision, glow, and the sky. Drawn in chunks (culled by the view and the fog). And the
// collision: the solid shapes, and the queries the characters and the camera ask of them.

#include <t3d/t3d.h>
#include "common.h"
#include "mesh.h"

typedef enum {
    T_ASPHALT, T_AWNING, T_BARK, T_BLANKET, T_BOG, T_BRICK, T_CAGE, T_CARPET, T_COMPUTER, T_CRATE, T_CRYSTAL,
    T_DUMPSTER, T_ENERGY, T_FUNGUS, T_GLASS, T_GRASS, T_GRATE, T_HAZARD, T_HULL, T_ISLAND, T_JELLY, T_JUNGLEGRASS,
    T_LEAVES, T_LILY, T_MARBLE, T_MAT, T_PAD, T_PANEL, T_PLANKS, T_PLASMA, T_ROCK, T_RUNE, T_STUCCO, T_STYRO, T_THATCH,
    T_TILE, T_VELCRO, T_WATER, T_WHITE,
    T_STATION, T_CIRCUIT, T_PRISON, T_CHROME,
    T_CHECKER, T_DIRT, T_ICE, T_VOID, T_RUST, T_CURB,   // part two
    TEX_COUNT,
    T_INVISIBLE = -1,   // collision only
} tex_id;

void tex_init(void);
void tex_use(tex_id t);   // uploads it to TMEM (into the open block, or now)

// How a chapter looks
#define MAX_SKY_BODIES 4
typedef struct {
    col3 ambient, sun, fog;
    vec3 sun_dir;
    float fog_start, fog_end;
    col3 sky_top, sky_horizon, sky_bottom;
    int stars;
    float gravity;     // gravity scale for everyone (x 980 cm/s^2)
    float kill_z;      // below this the player has fallen out of the world
    // moons and planets: a direction, its angular radii (across, up) and colour
    struct { vec3 dir; float rx, ry; col3 c; } bodies[MAX_SKY_BODIES];
    int body_count;
} theme_t;
extern theme_t theme;
void theme_default(void);

// ---------------------------------------------------------------- building

void w_begin(void);
// A box with world-sized UVs (one texture tile per tex_size cm), cut up so the light has vertices;
// tex T_INVISIBLE: collision only
void w_block(vec3 c, vec3 h, tex_id tex, col3 col, float tex_size, float yaw, bool solid, int skip);
// A cylinder standing on base (towers, huts, pillars); top_r < 0: straight
void w_cyl(vec3 base, float r, float h, int sides, tex_id tex, col3 col, bool solid, float top_r);
// A wedge rising along its local +X from base.z to base.z + rise
void w_ramp(vec3 bottom_center, float hx, float hy, float rise, tex_id tex, float yaw, col3 col);
// A wall Sparky sticks to (the fuzzy pink velcro)
void w_velcro(vec3 c, vec3 h);
// A lamp, baked into everything's vertex colours, with a glowing bulb at p when bulb > 0
void w_lamp(vec3 p, col3 c, float radius, float bulb);
// Glow and decoration meshes of the chunk at p, for shapes added straight to them
rmesh *w_glow(vec3 p);
rmesh *w_deco(tex_id tex, vec3 p);
// ... small scattered decoration (cranberries, bushes): drawn only within 70 m
rmesh *w_detail(tex_id tex, vec3 p);
// A moon or planet in the sky (as the Unreal version's glowing spheres far off)
void w_sky_body(vec3 pos, vec3 radii, col3 c);
// Builds the meshes. Call once after everything is added.
void w_commit(void);
void w_free(void);

// The light at a point (1 = neutral), lamps and all
col3 w_light_at(vec3 p, vec3 n);
// A model's tint where it stands: how the level's light falls on it (1 = as built)
col3 w_model_tint(vec3 p);

// ---------------------------------------------------------------- drawing

void w_detail_reach(float scattered, float thin);   // how far off the details are drawn (x the usual)
void w_draw(const T3DViewport *vp, vec3 eye, float far);
void w_draw_glow(const T3DViewport *vp, vec3 eye, float far);
extern int w_drawn_tris;

// ---------------------------------------------------------------- collision

enum { SH_BOX, SH_CYL, SH_RAMP };
enum {
    SF_VELCRO = 1,     // Sparky sticks to it
    SF_NOCAM = 2,      // the camera ignores it (movers, people, invisible walls)
    SF_OFF = 4,        // not there at the moment
    SF_PAWN = 8,       // someone standing there (an NPC): blocks, but nobody stands on it
};

typedef struct {
    uint8_t kind, flags, sides;
    vec3 c;            // box: centre; cylinder: base; ramp: bottom centre
    vec3 h;            // box, ramp: half extents (ramp: h.z its rise)
    float cs, sn;      // yaw
    float r, rt, ht;   // cylinder: radius at the base, at the top, height
    vec3 mn, mx;       // bounds
    vec3 move;         // moving shapes: how far it went this frame (carries whoever stands on it)
} shape_t;

// Shapes that move (platforms, pods, people): their own, updated by whoever owns them
int w_add_dynamic(const shape_t *s);
shape_t *w_dynamic(int id);
void w_dynamic_moved(int id);   // recompute its bounds after moving it
shape_t w_box_shape(vec3 c, vec3 h, float yaw);
shape_t w_cyl_shape(vec3 base, float r, float h);

#define NO_FLOOR -1e9f
// The highest floor under the circle (x, y, rr) between zlo and zhi; returns the shape it's on
// (-1: none), its height in *z
int w_floor(vec3 p, float rr, float zlo, float zhi, float *z);
// Pushes a standing cylinder (feet at pos.z, radius r, height) out of whatever it's in, above
// step: returns the shape it last hit (-1: none), the push's direction in *n
int w_push(vec3 *pos, float r, float height, float step, vec3 *n);
// The lowest underside over the circle between zlo and zhi (1e9: none)
float w_ceiling(vec3 p, float r, float zlo, float zhi);
// A ray from a to b, its shapes padded by pad: the fraction along it of the first hit (1: none)
float w_ray(vec3 a, vec3 b, float pad, bool camera);
// A moving shape comes between a and b (within pad)
bool w_crosses(int id, vec3 a, vec3 b, float pad);
bool w_inside(vec3 p, float pad);   // in the solid world (or within pad of it)
bool w_shape_flag(int id, int flag);

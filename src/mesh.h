#pragma once
// Low-poly meshes built on the CPU the N64 way, as the Unreal version's FRetroMesh built them:
// flat-coloured quads, boxes, prisms and spheres with the lighting baked into the vertex
// colours. Shapes go in in game space (cm, X forward, Y right, Z up) through the mesh's
// transform; rm_draw packs them into Tiny3D vertex batches and records the draw commands into
// the open rspq block.

#include "common.h"

typedef struct rmesh rmesh;
typedef col3 (*light_fn)(vec3 p, vec3 n, void *ctx);

typedef enum {
    LIGHT_SHADE,   // models: a fixed key light from above and in front (FRetroMesh::Shade)
    LIGHT_FLAT,    // glow: the colours exactly as given
    LIGHT_FN,      // the level: its lamps and sun (rm_set_light)
} light_kind;

// pos_scale: vertex units per centimetre (the level's are drawn as they are, models through a
// matrix that scales them back down); tex_px: the texture's size in texels (0: untextured)
rmesh *rm_new(float pos_scale, int tex_px);
void rm_free(rmesh *m);
void rm_set_light(rmesh *m, light_kind k, light_fn fn, void *ctx);
xf_t *rm_xf(rmesh *m);                  // applied to everything added from now on
void rm_reset(rmesh *m);
// Models: leave out prisms' bottom caps (stacked or standing, nobody sees them)
void rm_no_bottoms(rmesh *m);

// Corners in order around the face; the winding is fixed up from the normal
void rm_quad_uv(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, col3 col,
                float ua, float va, float ub, float vb, float uc, float vc, float ud, float vd);
void rm_quad(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, col3 col);
void rm_tri(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 n, col3 col);
void rm_tri_uv(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 n, col3 col, float ua, float va, float ub, float vb, float uc, float vc);
// The quad a, a+u, a+u+v, a+v cut into nu x nv tiles (so baked light has vertices to live on);
// (u0, v0) and (u1, v1) are the texture coordinates at a and at a+u+v, in tiles
void rm_grid(rmesh *m, vec3 a, vec3 u, vec3 v, int nu, int nv, vec3 n, col3 col, float u0, float v0, float u1, float v1);
// A band of rows round an axis, sharing corners (level cylinders): begin, the (sides + 1) vertices
// of each row bottom to top, end (rows: how many gaps between them)
// A flat polygon facing up (a cylinder's top): texture coordinates by position, x tex_k + tex_o
void rm_cap(rmesh *m, vec3 c, float r, int sides, col3 col, float tex_k, float tex_o);
void rm_ring_begin(rmesh *m);
void rm_ring_vert(rmesh *m, vec3 p, vec3 n, float u, float v, col3 col);
void rm_ring_end(rmesh *m, int sides, int rows, vec3 axis_base);
// Box; skip: faces to leave out, 1 +X, 2 -X, 4 +Y, 8 -Y, 16 +Z, 32 -Z
void rm_box(rmesh *m, vec3 c, vec3 h, col3 col, int skip);
void rm_box_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col);
// N-sided prism standing on base along +Z; top_r < 0: same as r
void rm_prism(rmesh *m, vec3 base, float r, float h, int sides, col3 col, float top_r);
void rm_prism_x(rmesh *m, vec3 base, float r, float len, int sides, col3 col);   // lying along +X
// Flat-shaded ellipsoid (inside: faces turned inward)
void rm_sphere(rmesh *m, vec3 c, vec3 r, int rings, int segs, col3 col, bool inside);
// A rounded box, smooth-shaded (a superellipsoid): e how round (1: an ellipsoid; toward 0: a
// box), rings x segs as a sphere's (segs 4: a square cross-section with its corners rounded off)
void rm_rbox(rmesh *m, vec3 c, vec3 h, col3 col, float e, int rings, int segs);
void rm_rbox_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e, int rings, int segs);
// A tyre: round, its tread flat and its shoulders rounded, its axle along Y
void rm_tire(rmesh *m, vec3 at, float r, float w, col3 col, int segs);
// A model's block, rounded off as finely as its size warrants (tiny ones stay plain boxes; far:
// the cheapest rounding)
void rm_soft(rmesh *m, vec3 c, vec3 h, col3 col);
void rm_soft_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e, bool far);
// A four-faced pip (the little styrofoam balls round a hat's rim)
void rm_pip(rmesh *m, vec3 c, float r, col3 col);
// Eight-faced diamond (stars, gems, sparks)
void rm_diamond(rmesh *m, vec3 c, float r, col3 col, float tall);

// Copies another mesh's shapes in (through x): parts merged into one (far models)
void rm_merge(rmesh *dst, const rmesh *src, const xf_t *x);
bool rm_empty(const rmesh *m);
int rm_vert_count(const rmesh *m);
int rm_tri_count(const rmesh *m);
void rm_bounds(const rmesh *m, vec3 *mn, vec3 *mx);   // game space
// Lights and packs the vertices and records the draw commands into the open rspq block. The
// mesh can't take more shapes afterwards; free it only once its block is freed.
void rm_draw(rmesh *m);

// Model vertices are stored at this many units per centimetre, and drawn scaled back down
#define MODEL_PREC 4.0f
// The level's vertices: units per centimetre (Tiny3D's vertices are 16-bit: +-655 m)
#define LEVEL_SCALE 0.5f

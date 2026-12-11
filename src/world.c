#include <libdragon.h>
#include <t3d/t3d.h>
#include "world.h"
#include "draw.h"

theme_t theme;

static const char *const tex_names[TEX_COUNT] = {
    "T_Asphalt", "T_Awning", "T_Bark", "T_Blanket", "T_Bog", "T_Brick", "T_Cage", "T_Carpet", "T_Computer", "T_Crate",
    "T_Crystal", "T_Dumpster", "T_Energy", "T_Fungus", "T_Glass", "T_Grass", "T_Grate", "T_Hazard", "T_Hull", "T_Island",
    "T_Jelly", "T_JungleGrass", "T_Leaves", "T_Lily", "T_Marble", "T_Mat", "T_Pad", "T_Panel", "T_Planks", "T_Plasma",
    "T_Rock", "T_Rune", "T_Stucco", "T_Styro", "T_Thatch", "T_Tile", "T_Velcro", "T_Water", "T_White",
    "T_Station", "T_Circuit", "T_Prison", "T_Chrome",
    "T_Checker", "T_Dirt", "T_Ice", "T_Void", "T_Rust", "T_Curb",
};
static sprite_t *sprites[TEX_COUNT];

void tex_init(void)
{
    for (int i = 0; i < TEX_COUNT; i++) {
        char path[64];
        snprintf(path, sizeof path, "rom:/textures/%s.sprite", tex_names[i]);
        sprites[i] = sprite_load(path);
    }
}

void tex_use(tex_id t)
{
    rdpq_sprite_upload(TILE0, sprites[t], &(rdpq_texparms_t){ .s.repeats = REPEAT_INFINITE, .t.repeats = REPEAT_INFINITE });
}

void theme_default(void)
{
    theme = (theme_t){
        .ambient = C3(0.6f, 0.6f, 0.62f), .sun_dir = vnorm(V(0.4f, -0.3f, 0.85f)), .sun = C3(0.5f, 0.48f, 0.45f),
        .fog = C3(0.4f, 0.3f, 0.4f), .fog_start = 5000, .fog_end = 30000,
        .sky_top = C3(0.1f, 0.05f, 0.2f), .sky_horizon = C3(0.8f, 0.4f, 0.5f), .sky_bottom = C3(0.2f, 0.05f, 0.1f),
        .stars = 0, .gravity = 2.4f, .kill_z = -1500,
    };
}

// ---------------------------------------------------------------- lamps

#define MAX_LAMPS 96
typedef struct { vec3 p; col3 c; float r; } lamp_t;
static lamp_t lamps[MAX_LAMPS];
static int lamp_count;

col3 w_light_at(vec3 p, vec3 n)
{
    col3 l = cadd(theme.ambient, cmul(theme.sun, maxf(0, vdot(n, theme.sun_dir))));
    for (int i = 0; i < lamp_count; i++) {
        const lamp_t *lp = &lamps[i];
        vec3 d = vsub(lp->p, p);
        float d2 = vdot(d, d);
        if (d2 >= lp->r * lp->r) continue;
        float dist = sqrtf(d2);
        float f = sq(1 - dist / lp->r);
        float facing = maxf(0.25f, vdot(n, vmul(d, 1 / maxf(dist, 1))));
        l = cadd(l, cmul(lp->c, f * facing));
    }
    return l;
}

// the tints lately worked out, by where (most things stay put, and all the lamps do)
#define TINTS 128
static struct { int16_t x, y, z; bool ok; col3 c; } tints[TINTS];

col3 w_model_tint(vec3 p)
{
    int x = (int)floorf(p.x / 32), y = (int)floorf(p.y / 32), z = (int)floorf(p.z / 32);
    typeof(tints[0]) *e = &tints[(unsigned)(x * 73 + y * 179 + z * 37) % TINTS];
    if (e->ok && e->x == x && e->y == y && e->z == z) return e->c;
    // models were built lit by a fixed key light: shade them by how much brighter or darker it
    // is where they stand than a plain daylit spot (0.6 ambient, a little sun)
    col3 l = w_light_at(p, V(0, 0, 1));
    col3 t = cmul(l, 1 / 0.95f);
    t = C3(clampf(powf(t.r, 0.4545f), 0.6f, 1), clampf(powf(t.g, 0.4545f), 0.6f, 1), clampf(powf(t.b, 0.4545f), 0.6f, 1));
    e->x = x; e->y = y; e->z = z; e->ok = true; e->c = t;
    return t;
}

static col3 light_cb(vec3 p, vec3 n, void *ctx) { (void)ctx; return w_light_at(p, n); }

// ---------------------------------------------------------------- chunks

#define CHUNK_SIZE 2400.0f
#define MAX_CHUNKS 160
typedef struct {
    int gx, gy;                 // grid cell
    int detail;                 // 1: small scattered decoration, 2: thin things (a shorter draw distance)
    rmesh *meshes[TEX_COUNT];
    rmesh *glow;
    rspq_block_t *block, *glow_block;
    vec3 mn, mx, gmn, gmx;
    int tris;
} chunk_t;
static chunk_t chunks[MAX_CHUNKS];
static int chunk_count;
int w_drawn_tris;

static chunk_t *chunk_find(vec3 p, int detail)
{
    int gx = (int)floorf(p.x / CHUNK_SIZE), gy = (int)floorf(p.y / CHUNK_SIZE);
    for (int i = 0; i < chunk_count; i++)
        if (chunks[i].gx == gx && chunks[i].gy == gy && chunks[i].detail == detail) return &chunks[i];
    assertf(chunk_count < MAX_CHUNKS, "too many chunks");
    chunk_t *c = &chunks[chunk_count++];
    memset(c, 0, sizeof *c);
    c->gx = gx;
    c->gy = gy;
    c->detail = detail;
    return c;
}
static chunk_t *chunk_at(vec3 p) { return chunk_find(p, 0); }
#define DETAIL_DIST 7000.0f
static float detail_reach[3] = { 1, 1, 1 };
void w_detail_reach(float scattered, float thin) { detail_reach[1] = scattered; detail_reach[2] = thin; }

static rmesh *chunk_mesh(chunk_t *c, tex_id t)
{
    if (!c->meshes[t]) {
        c->meshes[t] = rm_new(LEVEL_SCALE, t == T_WHITE ? 8 : 64);
        rm_set_light(c->meshes[t], LIGHT_FN, light_cb, NULL);
    }
    return c->meshes[t];
}

rmesh *w_deco(tex_id tex, vec3 p) { return chunk_mesh(chunk_at(p), tex); }
rmesh *w_detail(tex_id tex, vec3 p) { return chunk_mesh(chunk_find(p, 1), tex); }

rmesh *w_glow(vec3 p)
{
    chunk_t *c = chunk_at(p);
    if (!c->glow) {
        c->glow = rm_new(LEVEL_SCALE, 0);
        rm_set_light(c->glow, LIGHT_FLAT, NULL, NULL);
    }
    return c->glow;
}

// ---------------------------------------------------------------- collision shapes

#define MAX_DYNAMIC 140
static shape_t *shapes;
static int shape_count, shape_cap;
static shape_t dyn[MAX_DYNAMIC];
static int dyn_count;
#define DYN_BASE 100000

// broadphase: a grid of cells, each listing the static shapes over it
#define GRID 700.0f
static float grid_x0, grid_y0;
static int grid_w, grid_h;
static uint16_t *grid_first, *grid_count, *grid_items;

static void shape_bounds(shape_t *s)
{
    switch (s->kind) {
    case SH_BOX:
    case SH_RAMP: {
        float ex = fabsf(s->cs) * s->h.x + fabsf(s->sn) * s->h.y, ey = fabsf(s->sn) * s->h.x + fabsf(s->cs) * s->h.y;
        float z0 = s->kind == SH_BOX ? s->c.z - s->h.z : s->c.z, z1 = s->kind == SH_BOX ? s->c.z + s->h.z : s->c.z + s->h.z;
        s->mn = V(s->c.x - ex, s->c.y - ey, z0);
        s->mx = V(s->c.x + ex, s->c.y + ey, z1);
        break;
    }
    case SH_CYL: {
        float r = maxf(s->r, s->rt);
        s->mn = V(s->c.x - r, s->c.y - r, s->c.z);
        s->mx = V(s->c.x + r, s->c.y + r, s->c.z + s->ht);
        break;
    }
    }
}

shape_t w_box_shape(vec3 c, vec3 h, float yaw)
{
    shape_t s = { .kind = SH_BOX, .c = c, .h = h, .cs = cosf(DEG2RAD(yaw)), .sn = sinf(DEG2RAD(yaw)) };
    shape_bounds(&s);
    return s;
}

shape_t w_cyl_shape(vec3 base, float r, float h)
{
    shape_t s = { .kind = SH_CYL, .c = base, .r = r, .rt = r, .ht = h, .sides = 16 };
    shape_bounds(&s);
    return s;
}

static void add_static(const shape_t *s)
{
    if (shape_count == shape_cap) {
        shape_cap = shape_cap ? shape_cap * 2 : 256;
        shapes = realloc(shapes, shape_cap * sizeof *shapes);
    }
    shapes[shape_count] = *s;
    shape_bounds(&shapes[shape_count]);
    shape_count++;
}

int w_add_dynamic(const shape_t *s)
{
    assertf(dyn_count < MAX_DYNAMIC, "too many moving shapes");
    dyn[dyn_count] = *s;
    shape_bounds(&dyn[dyn_count]);
    return DYN_BASE + dyn_count++;
}

shape_t *w_dynamic(int id) { return id >= DYN_BASE && id < DYN_BASE + dyn_count ? &dyn[id - DYN_BASE] : NULL; }
void w_dynamic_moved(int id) { shape_t *s = w_dynamic(id); if (s) shape_bounds(s); }

static shape_t *shape_get(int id) { return id >= DYN_BASE ? &dyn[id - DYN_BASE] : &shapes[id]; }

bool w_shape_flag(int id, int flag)
{
    if (id < 0) return false;
    return (shape_get(id)->flags & flag) != 0;
}

static void build_grid(void)
{
    free(grid_first); free(grid_count); free(grid_items);
    grid_first = grid_count = grid_items = NULL;
    if (!shape_count) { grid_w = grid_h = 0; return; }
    vec3 mn = V(1e9f, 1e9f, 0), mx = V(-1e9f, -1e9f, 0);
    for (int i = 0; i < shape_count; i++) {
        mn.x = minf(mn.x, shapes[i].mn.x); mn.y = minf(mn.y, shapes[i].mn.y);
        mx.x = maxf(mx.x, shapes[i].mx.x); mx.y = maxf(mx.y, shapes[i].mx.y);
    }
    grid_x0 = mn.x;
    grid_y0 = mn.y;
    grid_w = clampi((int)((mx.x - mn.x) / GRID) + 1, 1, 128);
    grid_h = clampi((int)((mx.y - mn.y) / GRID) + 1, 1, 128);
    grid_first = calloc(grid_w * grid_h, sizeof *grid_first);
    grid_count = calloc(grid_w * grid_h, sizeof *grid_count);
    int total = 0;
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) {
            grid_items = malloc(sizeof *grid_items * (total + 1));
            int run = 0;
            for (int c = 0; c < grid_w * grid_h; c++) { grid_first[c] = run; run += grid_count[c]; grid_count[c] = 0; }
        }
        for (int i = 0; i < shape_count; i++) {
            int x0 = clampi((int)((shapes[i].mn.x - grid_x0) / GRID), 0, grid_w - 1), x1 = clampi((int)((shapes[i].mx.x - grid_x0) / GRID), 0, grid_w - 1);
            int y0 = clampi((int)((shapes[i].mn.y - grid_y0) / GRID), 0, grid_h - 1), y1 = clampi((int)((shapes[i].mx.y - grid_y0) / GRID), 0, grid_h - 1);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    int c = y * grid_w + x;
                    if (pass == 0) total++;
                    else grid_items[grid_first[c] + grid_count[c]] = i;
                    grid_count[c]++;
                }
        }
    }
}

// The shapes near a box (x0..x1, y0..y1): static ones from the grid (each once), then the moving
// ones. Calls fn(id) for each, stopping if it returns true.
static uint16_t visit_mark[4096];
static uint16_t visit_gen = 1;
static int query(float x0, float y0, float x1, float y1, int *out, int max)
{
    int n = 0;
    if (++visit_gen == 0) { memset(visit_mark, 0, sizeof visit_mark); visit_gen = 1; }
    if (grid_w) {
        int gx0 = clampi((int)((x0 - grid_x0) / GRID), 0, grid_w - 1), gx1 = clampi((int)((x1 - grid_x0) / GRID), 0, grid_w - 1);
        int gy0 = clampi((int)((y0 - grid_y0) / GRID), 0, grid_h - 1), gy1 = clampi((int)((y1 - grid_y0) / GRID), 0, grid_h - 1);
        for (int y = gy0; y <= gy1; y++)
            for (int x = gx0; x <= gx1; x++) {
                int c = y * grid_w + x;
                for (int k = 0; k < grid_count[c]; k++) {
                    int id = grid_items[grid_first[c] + k];
                    if (id < 4096) {
                        if (visit_mark[id] == visit_gen) continue;
                        visit_mark[id] = visit_gen;
                    }
                    const shape_t *s = &shapes[id];
                    if (s->mx.x < x0 || s->mn.x > x1 || s->mx.y < y0 || s->mn.y > y1) continue;
                    if (n < max) out[n++] = id;
                }
            }
    }
    for (int i = 0; i < dyn_count; i++) {
        const shape_t *s = &dyn[i];
        if (s->flags & SF_OFF) continue;
        if (s->mx.x < x0 || s->mn.x > x1 || s->mx.y < y0 || s->mn.y > y1) continue;
        if (n < max) out[n++] = DYN_BASE + i;
    }
    return n;
}

// a point in a box's own (yaw) frame, relative to its centre
static void local2(const shape_t *s, float x, float y, float *lx, float *ly)
{
    float dx = x - s->c.x, dy = y - s->c.y;
    *lx = dx * s->cs + dy * s->sn;
    *ly = -dx * s->sn + dy * s->cs;
}

static float poly_r(const shape_t *s, float r)
{
    // the polygon lies between its corners and its flat sides: in between
    return r * (1 + cosf(PI / maxi(s->sides, 3))) * 0.5f;
}

#define WALKABLE_TAN 1.19f   // tan(50 degrees): steeper isn't floor

// The floor height the shape offers over the circle (x, y, rr); false: none
static bool shape_top(const shape_t *s, float x, float y, float rr, float *top)
{
    if (s->flags & SF_PAWN) return false;
    switch (s->kind) {
    case SH_BOX: {
        float lx, ly;
        local2(s, x, y, &lx, &ly);
        float qx = clampf(lx, -s->h.x, s->h.x), qy = clampf(ly, -s->h.y, s->h.y);
        if (sq(lx - qx) + sq(ly - qy) > rr * rr) return false;
        *top = s->c.z + s->h.z;
        return true;
    }
    case SH_RAMP: {
        float lx, ly;
        local2(s, x, y, &lx, &ly);
        float qx = clampf(lx, -s->h.x, s->h.x), qy = clampf(ly, -s->h.y, s->h.y);
        if (sq(lx - qx) + sq(ly - qy) > rr * rr) return false;
        // the highest point of the slope under the circle
        float hx = clampf(lx + rr, -s->h.x, s->h.x);
        *top = s->c.z + s->h.z * (hx + s->h.x) / (2 * s->h.x);
        return true;
    }
    case SH_CYL: {
        float d = sqrtf(sq(x - s->c.x) + sq(y - s->c.y));
        float r = poly_r(s, s->r), rt = poly_r(s, s->rt);
        if (rt > 0 && d <= rt + rr) { *top = s->c.z + s->ht; return true; }
        if (r > rt && d < r + rr) {
            // a cone's side: floor if it's not too steep
            if (s->ht / (r - rt) > WALKABLE_TAN) return false;
            float dd = clampf(d - rr, rt, r);
            *top = s->c.z + s->ht * (r - dd) / (r - rt);
            return true;
        }
        return false;
    }
    }
    return false;
}

int w_floor(vec3 p, float rr, float zlo, float zhi, float *z)
{
    int ids[96];
    int n = query(p.x - rr, p.y - rr, p.x + rr, p.y + rr, ids, 96);
    int best = -1;
    float bz = NO_FLOOR;
    for (int i = 0; i < n; i++) {
        const shape_t *s = shape_get(ids[i]);
        if (s->mx.z < zlo || s->mn.z > zhi) continue;
        float t;
        if (!shape_top(s, p.x, p.y, rr, &t)) continue;
        if (t < zlo || t > zhi || t <= bz) continue;
        bz = t;
        best = ids[i];
    }
    *z = bz;
    return best;
}

// The height of a shape's surface at the circle, for the "is it a step or a wall" test
static float wall_top(const shape_t *s, float x, float y, float rr)
{
    float t;
    if (s->kind == SH_CYL || s->kind == SH_RAMP) {
        if (shape_top(s, x, y, rr, &t)) return t;
        // not over it yet (a wide body's edge touching it): a slope's height at the nearest point,
        // so the low end of a ramp or a gentle mound is a step, not a wall
        if (s->kind == SH_RAMP) {
            float lx, ly;
            local2(s, x, y, &lx, &ly);
            return s->c.z + s->h.z * (clampf(lx, -s->h.x, s->h.x) + s->h.x) / (2 * s->h.x);
        }
        float r = poly_r(s, s->r), rt = poly_r(s, s->rt);
        if (r > rt && s->ht / (r - rt) <= WALKABLE_TAN) {
            float d = sqrtf(sq(x - s->c.x) + sq(y - s->c.y));
            return s->c.z + s->ht * (r - clampf(d, rt, r)) / (r - rt);
        }
        return s->mx.z;
    }
    return s->c.z + s->h.z;
}

int w_push(vec3 *pos, float r, float height, float step, vec3 *nout)
{
    int ids[96];
    int n = query(pos->x - r, pos->y - r, pos->x + r, pos->y + r, ids, 96);
    int hit = -1;
    float z0 = pos->z + step, z1 = pos->z + height;
    for (int i = 0; i < n; i++) {
        const shape_t *s = shape_get(ids[i]);
        if (s->mx.z <= z0 || s->mn.z >= z1) continue;
        if (!(s->flags & SF_PAWN) && wall_top(s, pos->x, pos->y, r * 0.5f) <= pos->z + step) continue;   // a step: stand on it
        float px, py;
        if (s->kind == SH_CYL) {
            // the radius at whichever end of the overlap is wider
            float za = clampf(z0, s->c.z, s->c.z + s->ht), zb = clampf(z1, s->c.z, s->c.z + s->ht);
            float ka = s->ht > 0 ? (za - s->c.z) / s->ht : 0, kb = s->ht > 0 ? (zb - s->c.z) / s->ht : 0;
            float rr = poly_r(s, maxf(lerpf(s->r, s->rt, ka), lerpf(s->r, s->rt, kb)));
            float dx = pos->x - s->c.x, dy = pos->y - s->c.y, d = sqrtf(dx * dx + dy * dy);
            if (d >= rr + r) continue;
            if (d < 1e-3f) { dx = 1; dy = 0; d = 1; }
            px = dx / d * (rr + r - d);
            py = dy / d * (rr + r - d);
        } else {
            float lx, ly;
            local2(s, pos->x, pos->y, &lx, &ly);
            float qx = clampf(lx, -s->h.x, s->h.x), qy = clampf(ly, -s->h.y, s->h.y);
            float dx = lx - qx, dy = ly - qy, d2 = dx * dx + dy * dy;
            if (d2 >= r * r) continue;
            float ox, oy;
            if (d2 > 1e-6f) {
                float d = sqrtf(d2);
                ox = dx / d * (r - d);
                oy = dy / d * (r - d);
            } else {
                // inside: out the nearest side
                float ex = s->h.x - fabsf(lx), ey = s->h.y - fabsf(ly);
                if (ex < ey) { ox = (lx < 0 ? -1 : 1) * (ex + r); oy = 0; }
                else { ox = 0; oy = (ly < 0 ? -1 : 1) * (ey + r); }
            }
            px = ox * s->cs - oy * s->sn;
            py = ox * s->sn + oy * s->cs;
        }
        pos->x += px;
        pos->y += py;
        hit = ids[i];
        if (nout) *nout = vnorm(V(px, py, 0));
    }
    return hit;
}

float w_ceiling(vec3 p, float r, float zlo, float zhi)
{
    int ids[96];
    int n = query(p.x - r, p.y - r, p.x + r, p.y + r, ids, 96);
    float best = 1e9f;
    for (int i = 0; i < n; i++) {
        const shape_t *s = shape_get(ids[i]);
        float bottom = s->mn.z;
        if (bottom < zlo || bottom > zhi || bottom >= best) continue;
        float t;
        // over its footprint (a shape's top test with no floor height cares only about where)
        shape_t flat = *s;
        flat.flags &= ~SF_PAWN;
        if (flat.kind == SH_CYL) flat.rt = flat.r;
        if (!shape_top(&flat, p.x, p.y, r * 0.7f, &t)) continue;
        best = bottom;
    }
    return best;
}

// How far along a -> a + d (0..1) a ray enters a shape grown by pad: 1 if it doesn't, 0 if it starts
// inside it. Ramps and cones as they are, not the boxes round them.
static float ray_shape(const shape_t *s, vec3 a, vec3 d, float pad)
{
    float t0 = 0, t1 = 1;
    if (s->kind == SH_CYL) {
        // between its ends
        float zlo = s->c.z - pad, zhi = s->c.z + s->ht + pad;
        if (fabsf(d.z) > 1e-6f) {
            float za = (zlo - a.z) / d.z, zb = (zhi - a.z) / d.z;
            if (za > zb) { float t = za; za = zb; zb = t; }
            t0 = maxf(t0, za);
            t1 = minf(t1, zb);
        } else if (a.z < zlo || a.z > zhi) return 1;
        if (t0 > t1) return 1;
        // ... and inside its side: how far out it is, less the radius there (R0 + R1 t)
        float r = poly_r(s, s->r), rt = poly_r(s, s->rt);
        float slope = s->ht > 0 ? (rt - r) / s->ht : 0;
        float g = pad * sqrtf(1 + slope * slope);
        float R0 = r + slope * (a.z - s->c.z) + g, R1 = slope * d.z;
        float ox = a.x - s->c.x, oy = a.y - s->c.y;
        float A = d.x * d.x + d.y * d.y - R1 * R1, B = 2 * (ox * d.x + oy * d.y - R0 * R1), C = ox * ox + oy * oy - R0 * R0;
#define IN(t) (R0 + R1 * (t) > 0 && (A * (t) + B) * (t) + C <= 0)
        if (IN(t0)) return t0;
        float at[2];
        int n = 0;
        if (fabsf(A) > 1e-3f) {
            float disc = B * B - 4 * A * C;
            if (disc < 0) return 1;
            float q = sqrtf(disc);
            at[0] = (-B - q) / (2 * A);
            at[1] = (-B + q) / (2 * A);
            if (at[0] > at[1]) { float t = at[0]; at[0] = at[1]; at[1] = t; }
            n = 2;
        } else if (fabsf(B) > 1e-3f) {
            at[0] = -C / B;
            n = 1;
        }
        for (int i = 0; i < n; i++)
            if (at[i] > t0 && at[i] < t1 && R0 + R1 * at[i] > 0) return at[i];
        return 1;
#undef IN
    }
    // a box (and a ramp's, less what's over its slope), in its own frame
    float lax, lay;
    local2(s, a.x, a.y, &lax, &lay);
    float dx = d.x * s->cs + d.y * s->sn, dy = -d.x * s->sn + d.y * s->cs;
    float z0 = s->kind == SH_BOX ? s->c.z - s->h.z : s->c.z, z1 = s->c.z + s->h.z;
    float o[3] = { lax, lay, a.z }, dd[3] = { dx, dy, d.z };
    float lo[3] = { -s->h.x - pad, -s->h.y - pad, z0 - pad }, hi[3] = { s->h.x + pad, s->h.y + pad, z1 + pad };
    for (int k = 0; k < 3; k++) {
        if (fabsf(dd[k]) < 1e-6f) {
            if (o[k] < lo[k] || o[k] > hi[k]) return 1;
            continue;
        }
        float ta = (lo[k] - o[k]) / dd[k], tb = (hi[k] - o[k]) / dd[k];
        if (ta > tb) { float t = ta; ta = tb; tb = t; }
        t0 = maxf(t0, ta);
        t1 = minf(t1, tb);
        if (t0 > t1) return 1;
    }
    if (s->kind == SH_RAMP) {
        // how far above the slope it is: f0 + f1 t
        float k = s->h.z / (2 * s->h.x), g = pad * sqrtf(1 + k * k);
        float f0 = a.z - s->c.z - k * (lax + s->h.x) - g, f1 = d.z - k * dx;
        if (f0 + f1 * t0 > 0) {
            if (f1 >= 0) return 1;
            t0 = -f0 / f1;
            if (t0 > t1) return 1;
        }
    }
    return minf(t0, 1);
}

float w_ray(vec3 a, vec3 b, float pad, bool camera)
{
    vec3 d = vsub(b, a);
    int ids[96];
    int n = query(minf(a.x, b.x) - pad, minf(a.y, b.y) - pad, maxf(a.x, b.x) + pad, maxf(a.y, b.y) + pad, ids, 96);
    float zlo = minf(a.z, b.z) - pad, zhi = maxf(a.z, b.z) + pad;
    float best = 1;
    for (int i = 0; i < n; i++) {
        const shape_t *s = shape_get(ids[i]);
        if (s->mx.z < zlo || s->mn.z > zhi) continue;
        if (camera && (s->flags & SF_NOCAM)) continue;
        // (the line passes it by, seen from above: most of them)
        float cx = (s->mn.x + s->mx.x) * 0.5f, cy = (s->mn.y + s->mx.y) * 0.5f;
        if (fabsf(d.x * (cy - a.y) - d.y * (cx - a.x)) > fabsf(d.x) * (s->mx.y - cy + pad) + fabsf(d.y) * (s->mx.x - cx + pad)) continue;
        float t = ray_shape(s, a, d, pad);
        // the camera's line of sight may start right up against something (under a low ceiling), or
        // even in it: that mustn't blind it
        if (camera && t <= 0) {
            t = ray_shape(s, a, d, 0);
            if (t <= 0) continue;
        }
        best = minf(best, t);
    }
    return best;
}

bool w_crosses(int id, vec3 a, vec3 b, float pad)
{
    const shape_t *s = w_dynamic(id);
    return s && !(s->flags & SF_OFF) && ray_shape(s, a, vsub(b, a), pad) < 1;
}

bool w_inside(vec3 p, float pad)
{
    int ids[96];
    int n = query(p.x - pad, p.y - pad, p.x + pad, p.y + pad, ids, 96);
    for (int i = 0; i < n; i++) {
        const shape_t *s = shape_get(ids[i]);
        if (!(s->flags & (SF_PAWN | SF_NOCAM)) && ray_shape(s, p, V(0, 0, 0), pad) <= 0) return true;
    }
    return false;
}

// ---------------------------------------------------------------- building

typedef struct { vec3 p; float r; } bulb_t;

void w_begin(void)
{
    w_free();
    theme_default();
}

// ---- the level's shapes are kept until w_commit, when every lamp is known: then each face is cut
// up only as finely as its light needs (the Unreal version cut everything into 3 m tiles for its
// baked light; the N64's RSP sets up every triangle, so a wall in even light is just two)

typedef enum { PR_BLOCK, PR_CYL, PR_RAMP, PR_VELCRO } prim_kind;
typedef struct {
    prim_kind kind;
    tex_id tex;
    col3 col;
    vec3 c, h;
    float tex_size, yaw, r, top_r;
    int skip, sides;
} prim_t;
static prim_t *prims;
static int prim_count, prim_cap;

// poles, posts and ropes: a pixel wide, far off, so they go with the scattered details
static int thin(const prim_t *p)
{
    if (p->kind == PR_CYL) return maxf(p->r, p->top_r) <= 32 ? 2 : 0;
    if (p->kind != PR_BLOCK) return 0;
    float a = p->h.x, b = p->h.y, c = p->h.z;
    return a + b + c - maxf(a, maxf(b, c)) - minf(a, minf(b, c)) <= 16 ? 2 : 0;   // (the middling one)
}

static void add_prim(const prim_t *p)
{
    if (prim_count == prim_cap) {
        prim_cap = prim_cap ? prim_cap * 2 : 256;
        prims = realloc(prims, prim_cap * sizeof *prims);
    }
    prims[prim_count++] = *p;
}

#define LIGHT_TOLERANCE 0.05f

static float light_err(col3 a, col3 b) { return maxf(fabsf(a.r - b.r), maxf(fabsf(a.g - b.g), fabsf(a.b - b.b))); }

// How many cells a face (o + u * a + v * b, a and b in 0..1, facing n, in world space) needs
static void face_cells(vec3 o, vec3 u, vec3 v, vec3 n, int *nu, int *nv)
{
    float lu = vlen(u), lv = vlen(v);
    int su = clampi((int)ceilf(lu / 300), 1, 12), sv = clampi((int)ceilf(lv / 300), 1, 12);
    col3 L[13][13];
    for (int i = 0; i <= su; i++)
        for (int j = 0; j <= sv; j++) L[i][j] = w_light_at(vadd(vmad(o, u, (float)i / su), vmul(v, (float)j / sv)), n);
    static const float cand[4] = { 1e9f, 1800, 900, 450 };
    for (int k = 0; k < 4; k++) {
        int cu = clampi((int)ceilf(lu / cand[k]), 1, su), cv = clampi((int)ceilf(lv / cand[k]), 1, sv);
        bool ok = true;
        for (int i = 0; i <= su && ok; i++)
            for (int j = 0; j <= sv && ok; j++) {
                float fu = (float)i / su * cu, fv = (float)j / sv * cv;
                int iu = mini((int)fu, cu - 1), iv = mini((int)fv, cv - 1);
                float tu = fu - iu, tv = fv - iv;
                col3 c00 = w_light_at(vadd(vmad(o, u, (float)iu / cu), vmul(v, (float)iv / cv)), n);
                col3 c10 = w_light_at(vadd(vmad(o, u, (float)(iu + 1) / cu), vmul(v, (float)iv / cv)), n);
                col3 c01 = w_light_at(vadd(vmad(o, u, (float)iu / cu), vmul(v, (float)(iv + 1) / cv)), n);
                col3 c11 = w_light_at(vadd(vmad(o, u, (float)(iu + 1) / cu), vmul(v, (float)(iv + 1) / cv)), n);
                col3 lerp = clerp(clerp(c00, c10, tu), clerp(c01, c11, tu), tv);
                if (light_err(lerp, L[i][j]) > LIGHT_TOLERANCE) ok = false;
            }
        if (ok || k == 3) { *nu = cu; *nv = cv; return; }
    }
}

static void build_face(rmesh *m, vec3 a, vec3 u, vec3 v, vec3 n, col3 col, float u1, float v1)
{
    const xf_t *x = rm_xf(m);
    int nu, nv;
    face_cells(xf_point(x, a), xf_dir(x, u), xf_dir(x, v), vnorm(xf_dir(x, n)), &nu, &nv);
    rm_grid(m, a, u, v, nu, nv, n, col, 0, 0, u1, v1);
}

static void build_block(const prim_t *p)
{
    vec3 c = p->c, h = p->h;
    int skip = p->skip;
    // undersides on the ground (or under it) nobody ever sees
    if (c.z - h.z <= 0.5f) skip |= 32;
    float ts = p->tex_size;
    rmesh *m = chunk_mesh(chunk_find(c, thin(p)), p->tex);
    xf_t saved = *rm_xf(m);
    *rm_xf(m) = xf_rot(c, 0, p->yaw, 0);
    vec3 X = V(h.x, 0, 0), Y = V(0, h.y, 0), Z = V(0, 0, h.z);
    vec3 nX = vmul(X, -1), nY = vmul(Y, -1), nZ = vmul(Z, -1);
#define FACE(A, U, Vv, N, LU, LV) build_face(m, A, U, Vv, N, p->col, (LU) / ts, (LV) / ts)
    // sides: U along the face, V down from the top so textures stand upright
    if (!(skip & 1)) FACE(vadd(vadd(X, nY), Z), vmul(Y, 2), vmul(Z, -2), V(1, 0, 0), h.y * 2, h.z * 2);
    if (!(skip & 2)) FACE(vadd(vadd(nX, Y), Z), vmul(Y, -2), vmul(Z, -2), V(-1, 0, 0), h.y * 2, h.z * 2);
    if (!(skip & 4)) FACE(vadd(vadd(X, Y), Z), vmul(X, -2), vmul(Z, -2), V(0, 1, 0), h.x * 2, h.z * 2);
    if (!(skip & 8)) FACE(vadd(vadd(nX, nY), Z), vmul(X, 2), vmul(Z, -2), V(0, -1, 0), h.x * 2, h.z * 2);
    if (!(skip & 16)) FACE(vadd(vadd(nX, nY), Z), vmul(X, 2), vmul(Y, 2), V(0, 0, 1), h.x * 2, h.y * 2);
    if (!(skip & 32)) FACE(vadd(vadd(nX, Y), nZ), vmul(X, 2), vmul(Y, -2), V(0, 0, -1), h.x * 2, h.y * 2);
#undef FACE
    *rm_xf(m) = saved;
}

void w_block(vec3 c, vec3 h, tex_id tex, col3 col, float tex_size, float yaw, bool solid, int skip)
{
    if (solid) {
        shape_t s = w_box_shape(c, h, yaw);
        if (tex == T_INVISIBLE) s.flags |= SF_NOCAM;
        add_static(&s);
    }
    if (tex == T_INVISIBLE) return;
    add_prim(&(prim_t){ .kind = PR_BLOCK, .tex = tex, .col = col, .c = c, .h = h, .tex_size = tex_size, .yaw = yaw, .skip = skip });
}

static void build_cyl(const prim_t *p)
{
    vec3 base = p->c;
    float r = p->r, h = p->h.z, top_r = p->top_r;
    int sides = p->sides;
    if (sides >= 6) {
        // round things drawn rounder than they collide (a smooth tower, not a hexagon): as many
        // sides as their size wants, the radius set so they average out where the polygon does
        int vis = clampi((int)(maxf(r, top_r) / 22), sides, 20);
        vis = mini(vis, T3D_VERTEX_CACHE_SIZE / 2 - 1);
        if (vis > sides) {
            float k = (1 + cosf(PI / sides)) / (1 + cosf(PI / vis));
            r *= k;
            top_r *= k;
            sides = vis;
        }
    }
    rmesh *m = chunk_mesh(chunk_find(base, thin(p)), p->tex);
    float wrap = maxf(1, roundf(2 * PI * r / 256.0f));
    float slope = (r - top_r) / maxf(h, 1);
    // rows: as few as the light up the side allows
    int rows = 1, max_rows = clampi((int)ceilf(h / 450), 1, 8);
    for (; rows < max_rows; rows++) {
        bool ok = true;
        for (int i = 0; i < sides && ok; i += maxi(1, sides / 4))
            for (int k = 0; k <= 8 && ok; k++) {
                float a = 2 * PI * i / sides, t = k / 8.f;
                vec3 d = V(cosf(a), sinf(a), 0), n = vnorm(vadd(d, V(0, 0, slope)));
                vec3 pt = vadd(vmad(base, d, lerpf(r, top_r, t)), V(0, 0, h * t));
                float fr = t * rows;
                int ir = mini((int)fr, rows - 1);
                float tr = fr - ir;
                vec3 p0 = vadd(vmad(base, d, lerpf(r, top_r, (float)ir / rows)), V(0, 0, h * ir / rows));
                vec3 p1 = vadd(vmad(base, d, lerpf(r, top_r, (float)(ir + 1) / rows)), V(0, 0, h * (ir + 1) / rows));
                if (light_err(clerp(w_light_at(p0, n), w_light_at(p1, n), tr), w_light_at(pt, n)) > LIGHT_TOLERANCE) ok = false;
            }
        if (ok) break;
    }
    // the sides as a grid round the cylinder: shared corners, smooth shading (a round tower looks
    // round), rows at a time so each batch fits the vertex cache
    int band = maxi(1, T3D_VERTEX_CACHE_SIZE / (sides + 1) - 1);
    for (int r0w = 0; r0w < rows; r0w += band) {
        int r1w = mini(rows, r0w + band);
        rm_ring_begin(m);
        for (int row = r0w; row <= r1w; row++) {
            float z = h * row / rows, rr = lerpf(r, top_r, (float)row / rows);
            for (int i = 0; i <= sides; i++) {
                float a = 2 * PI * i / sides;
                vec3 d = V(cosf(a), sinf(a), 0);
                rm_ring_vert(m, vadd(vmad(base, d, rr), V(0, 0, z)), vnorm(vadd(d, V(0, 0, slope))), wrap * i / sides, (h - z) / 256.0f, p->col);
            }
        }
        rm_ring_end(m, sides, r1w - r0w, base);
    }
    if (top_r > 0) {
        vec3 top = vadd(base, V(0, 0, h));
        // texture coordinates by position, so the cap's texture lies flat (the landing pad's
        // markings once across it)
        float k = p->tex == T_PAD ? 0.5f / top_r : 1 / 256.0f, o = p->tex == T_PAD ? 0.5f : 0;
        // (a big one's lit in its middle too)
        if (top_r < 300) rm_cap(m, top, top_r, sides, p->col, k, o);
        else for (int i = 0; i < sides; i++) {
            float a0 = 2 * PI * i / sides, a1 = 2 * PI * (i + 1) / sides;
            vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0);
            rm_tri_uv(m, top, vmad(top, d0, top_r), vmad(top, d1, top_r), V(0, 0, 1), p->col, o, o,
                      o + d0.x * top_r * k, o + d0.y * top_r * k, o + d1.x * top_r * k, o + d1.y * top_r * k);
        }
    }
}

void w_cyl(vec3 base, float r, float h, int sides, tex_id tex, col3 col, bool solid, float top_r)
{
    if (top_r < 0) top_r = r;
    if (solid) {
        shape_t s = { .kind = SH_CYL, .c = base, .r = r, .rt = top_r, .ht = h, .sides = sides };
        add_static(&s);
    }
    add_prim(&(prim_t){ .kind = PR_CYL, .tex = tex, .col = col, .c = base, .h = V(0, 0, h), .r = r, .top_r = top_r, .sides = sides });
}

static void build_ramp(const prim_t *p)
{
    vec3 bc = p->c;
    float hx = p->h.x, hy = p->h.y, rise = p->h.z;
    rmesh *m = chunk_mesh(chunk_at(bc), p->tex);
    xf_t saved = *rm_xf(m);
    *rm_xf(m) = xf_rot(bc, 0, p->yaw, 0);
    vec3 A = V(-hx, -hy, 0), B = V(hx, -hy, rise), C = V(hx, hy, rise), D = V(-hx, hy, 0);
    vec3 n = vnorm(V(-rise, 0, hx * 2));
    float L = vdist(A, B);
    build_face(m, A, vsub(B, A), vsub(D, A), n, p->col, L / 256, hy * 2 / 256);
    rm_quad(m, V(hx, -hy, 0), V(hx, hy, 0), C, B, V(1, 0, 0), p->col);
    rm_tri(m, A, V(hx, -hy, 0), B, V(0, -1, 0), p->col);
    rm_tri(m, D, C, V(hx, hy, 0), V(0, 1, 0), p->col);
    *rm_xf(m) = saved;
}

void w_ramp(vec3 bc, float hx, float hy, float rise, tex_id tex, float yaw, col3 col)
{
    shape_t s = { .kind = SH_RAMP, .c = bc, .h = V(hx, hy, rise), .cs = cosf(DEG2RAD(yaw)), .sn = sinf(DEG2RAD(yaw)) };
    add_static(&s);
    add_prim(&(prim_t){ .kind = PR_RAMP, .tex = tex, .col = col, .c = bc, .h = V(hx, hy, rise), .yaw = yaw });
}

static void build_velcro(const prim_t *p)
{
    vec3 c = p->c, h = p->h;
    rmesh *m = chunk_mesh(chunk_at(c), T_VELCRO);
    xf_t saved = *rm_xf(m);
    *rm_xf(m) = xf_at(c);
    vec3 X = V(h.x, 0, 0), Y = V(0, h.y, 0), Z = V(0, 0, h.z);
    vec3 nX = vmul(X, -1), nY = vmul(Y, -1);
#define FACE(A, U, Vv, N, LU, LV) build_face(m, A, U, Vv, N, WHITE, (LU) / 128, (LV) / 128)
    FACE(vadd(vadd(X, nY), Z), vmul(Y, 2), vmul(Z, -2), V(1, 0, 0), h.y * 2, h.z * 2);
    FACE(vadd(vadd(nX, Y), Z), vmul(Y, -2), vmul(Z, -2), V(-1, 0, 0), h.y * 2, h.z * 2);
    FACE(vadd(vadd(X, Y), Z), vmul(X, -2), vmul(Z, -2), V(0, 1, 0), h.x * 2, h.z * 2);
    FACE(vadd(vadd(nX, nY), Z), vmul(X, 2), vmul(Z, -2), V(0, -1, 0), h.x * 2, h.z * 2);
    FACE(vadd(vadd(nX, nY), Z), vmul(X, 2), vmul(Y, 2), V(0, 0, 1), h.x * 2, h.y * 2);
#undef FACE
    *rm_xf(m) = saved;
}

void w_velcro(vec3 c, vec3 h)
{
    shape_t s = w_box_shape(c, h, 0);
    s.flags |= SF_VELCRO;
    add_static(&s);
    add_prim(&(prim_t){ .kind = PR_VELCRO, .c = c, .h = h });
}

void w_lamp(vec3 p, col3 c, float radius, float bulb)
{
    if (lamp_count < MAX_LAMPS) lamps[lamp_count++] = (lamp_t){ p, c, radius };
    if (bulb > 0) rm_diamond(w_glow(p), p, bulb, cadd(cmul(c, 0.8f), C3(0.2f, 0.2f, 0.2f)), 1);
}

void w_sky_body(vec3 pos, vec3 radii, col3 c)
{
    if (theme.body_count >= MAX_SKY_BODIES) return;
    float d = vlen(pos);
    theme.bodies[theme.body_count++] = (typeof(theme.bodies[0])){ vmul(pos, 1 / d), maxf(radii.x, radii.y) / d, radii.z / d, c };
}

static int tex_tris[TEX_COUNT];
// Faces of two shapes in one plane, facing the same way and overlapping, fight for the depth
// buffer: they flicker. Before building, each such pair is settled: a face wholly covered by the
// other is left out, otherwise the smaller is drawn 3 cm proud (its collision stays where it was).
// Tops of blocks and cylinders, and the sides of square-on blocks.
#define ZF_PUSH 3.0f
typedef struct { int prim, axis, bit; vec3 D; float at, a0, a1, b0, b1; int group; bool done; } zface_t;

static int zface_cmp(const void *x, const void *y)
{
    const zface_t *a = x, *b = y;
    if (a->group != b->group) return a->group - b->group;
    return a->at < b->at ? -1 : a->at > b->at;
}
// faces sorted by the way they face, then where: only neighbours in the list can share a plane
static int face_group(vec3 D) { return D.z > 0.5f ? 0 : D.x > 0.5f ? 1 : D.x < -0.5f ? 2 : D.y > 0.5f ? 3 : 4; }

static int collect_faces(zface_t *f)
{
    int n = 0;
    for (int i = 0; i < prim_count; i++) {
        const prim_t *p = &prims[i];
        if (p->kind == PR_BLOCK) {
            float yaw = fmodf(fabsf(p->yaw), 90);
            bool square = yaw < 0.5f || yaw > 89.5f;
            vec3 c = p->c, h = p->h;
            vec3 lx = yaw_vec(p->yaw), ly = yaw_vec(p->yaw + 90);
            // world half extents
            float wx = square ? fabsf(lx.x) * h.x + fabsf(ly.x) * h.y : sqrtf(h.x * h.x + h.y * h.y);
            float wy = square ? fabsf(lx.y) * h.x + fabsf(ly.y) * h.y : wx;
            if (!(p->skip & 16)) f[n++] = (zface_t){ i, 2, 16, V(0, 0, 1), c.z + h.z, c.x - wx, c.x + wx, c.y - wy, c.y + wy };
            if (!square) continue;
            for (int k = 0; k < 4; k++) {
                vec3 D = k == 0 ? V(1, 0, 0) : k == 1 ? V(-1, 0, 0) : k == 2 ? V(0, 1, 0) : V(0, -1, 0);
                int axis = vdot(D, lx) > 0.5f ? 0 : vdot(D, lx) < -0.5f ? 0 : 1;
                float s = axis == 0 ? vdot(D, lx) : vdot(D, ly);
                int bit = axis == 0 ? (s > 0 ? 1 : 2) : (s > 0 ? 4 : 8);
                if (p->skip & bit) continue;
                if (k < 2) f[n++] = (zface_t){ i, axis, bit, D, c.x + D.x * wx, c.y - wy, c.y + wy, c.z - h.z, c.z + h.z };
                else f[n++] = (zface_t){ i, axis, bit, D, c.y + D.y * wy, c.x - wx, c.x + wx, c.z - h.z, c.z + h.z };
            }
        } else if (p->kind == PR_CYL && p->top_r > 0) {
            float r = p->top_r * 0.8f;   // (the square inside the cap)
            f[n++] = (zface_t){ i, 2, 0, V(0, 0, 1), p->c.z + p->h.z, p->c.x - r, p->c.x + r, p->c.y - r, p->c.y + r };
        }
    }
    for (int i = 0; i < n; i++) f[i].group = face_group(f[i].D);
    qsort(f, n, sizeof *f, zface_cmp);
    return n;
}

static void zfix(void)
{
    uint32_t t0 = TICKS_READ();
    zface_t *f = malloc((prim_count * 5 + 8) * sizeof *f);
    int n, dropped = 0, pushed = 0;
    // (in passes: a face pushed out can land in another's plane)
    for (int pass = 0, changed = 1; pass < 6 && changed; pass++) {
    n = collect_faces(f);
    changed = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n && f[j].group == f[i].group && f[j].at - f[i].at <= 1.5f; j++) {
            zface_t *a = &f[i], *b = &f[j];
            if (a->done || b->done || a->prim == b->prim) continue;
            float ow = minf(a->a1, b->a1) - maxf(a->a0, b->a0), oh = minf(a->b1, b->b1) - maxf(a->b0, b->b0);
            if (ow < 2 || oh < 2) continue;
            // the smaller of the two gives way
            bool a_small = (a->a1 - a->a0) * (a->b1 - a->b0) <= (b->a1 - b->a0) * (b->b1 - b->b0);
            zface_t *sm = a_small ? a : b, *bg = a_small ? b : a;
            prim_t *p = &prims[sm->prim];
            bool inside = sm->a0 >= bg->a0 - 1 && sm->a1 <= bg->a1 + 1 && sm->b0 >= bg->b0 - 1 && sm->b1 <= bg->b1 + 1;
            float yaw = fmodf(fabsf(p->yaw), 90);
            bool exact = p->kind == PR_BLOCK && (sm->axis != 2 || yaw < 0.5f || yaw > 89.5f) && prims[bg->prim].kind == PR_BLOCK;
            if (inside && exact && sm->bit) {
                p->skip |= sm->bit;
                dropped++;
            } else if (p->kind == PR_CYL) {
                p->h.z += ZF_PUSH;
                pushed++;
            } else {
                float *he = sm->axis == 0 ? &p->h.x : sm->axis == 1 ? &p->h.y : &p->h.z;
                *he += ZF_PUSH * 0.5f;
                p->c = vmad(p->c, sm->D, ZF_PUSH * 0.5f);
                pushed++;
            }
            sm->done = true;   // (settled: out of the running)
            changed++;
        }
    }
#ifdef DEV_ZCHECK
    debugf("zfight: %d faces left out, %d pushed out (%.0f ms)\n", dropped, pushed, TICKS_DISTANCE(t0, TICKS_READ()) * 1000.0f / TICKS_PER_SECOND);
    // what's left
    n = collect_faces(f);
    int found = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n && f[j].group == f[i].group && f[j].at - f[i].at <= 1.5f; j++) {
            const zface_t *a = &f[i], *b = &f[j];
            if (a->prim == b->prim) continue;
            float ow = minf(a->a1, b->a1) - maxf(a->a0, b->a0), oh = minf(a->b1, b->b1) - maxf(a->b0, b->b0);
            if (ow < 2 || oh < 2) continue;
            const prim_t *pa = &prims[a->prim], *pb = &prims[b->prim];
            if (found++ < 30)
                debugf("zfight: left at %.0f: %s (%.0f %.0f %.0f) and %s (%.0f %.0f %.0f), overlap %.0f x %.0f\n", a->at,
                       tex_names[pa->tex] + 2, pa->c.x, pa->c.y, pa->c.z, tex_names[pb->tex] + 2, pb->c.x, pb->c.y, pb->c.z, ow, oh);
        }
    debugf("zfight: %d in all\n", found);
#else
    (void)dropped; (void)pushed; (void)t0;
#endif
    free(f);
}

void w_commit(void)
{
    memset(tex_tris, 0, sizeof tex_tris);
    zfix();
    // (a chunk at a time: the meshes are big before they're packed, and the biggest chapters haven't
    // the memory for all of them at once)
    for (int i = 0; i < prim_count; i++) chunk_find(prims[i].c, thin(&prims[i]));
    int tris = 0;
    size_t peak = 0;
    for (int i = 0; i < chunk_count; i++) {
        chunk_t *ch = &chunks[i];
        for (int k = 0; k < prim_count; k++) {
            const prim_t *p = &prims[k];
            if (chunk_find(p->c, thin(p)) != ch) continue;
            switch (p->kind) {
            case PR_BLOCK: build_block(p); break;
            case PR_CYL: build_cyl(p); break;
            case PR_RAMP: build_ramp(p); break;
            case PR_VELCRO: build_velcro(p); break;
            }
        }
#ifdef DEV_CHAPTER
        heap_stats_t hs;
        sys_get_heap_stats(&hs);
        if ((size_t)hs.used > peak) peak = hs.used;
#endif
        ch->mn = V(1e9f, 1e9f, 1e9f);
        ch->mx = V(-1e9f, -1e9f, -1e9f);
        bool any = false;
        for (int t = 0; t < TEX_COUNT; t++) any |= ch->meshes[t] && !rm_empty(ch->meshes[t]);
        if (any) {
            rspq_block_begin();
            for (int t = 0; t < TEX_COUNT; t++) {
                rmesh *m = ch->meshes[t];
                if (!m || rm_empty(m)) continue;
                vec3 a, b;
                rm_bounds(m, &a, &b);
                ch->mn = V(minf(ch->mn.x, a.x), minf(ch->mn.y, a.y), minf(ch->mn.z, a.z));
                ch->mx = V(maxf(ch->mx.x, b.x), maxf(ch->mx.y, b.y), maxf(ch->mx.z, b.z));
                ch->tris += rm_tri_count(m);
                tex_tris[t] += rm_tri_count(m);
                tex_use(t);
                rm_draw(m);
            }
            ch->block = rspq_block_end();
        }
        if (ch->glow && !rm_empty(ch->glow)) {
            rm_bounds(ch->glow, &ch->gmn, &ch->gmx);
            rspq_block_begin();
            rm_draw(ch->glow);
            ch->glow_block = rspq_block_end();
        }
        tris += ch->tris;
    }
    memset(tints, 0, sizeof tints);
    prim_count = 0;
    free(prims);
    prims = NULL;
    prim_cap = 0;
    build_grid();
    debugf("world: %d chunks, %d tris, %d shapes, %d lamps; memory's peak %d KB\n", chunk_count, tris, shape_count, lamp_count, (int)(peak / 1024));
#ifdef DEV_CHAPTER
    debugf("world tris by texture:");
    for (int t = 0; t < TEX_COUNT; t++) if (tex_tris[t]) debugf(" %s %d", tex_names[t] + 2, tex_tris[t]);
    debugf("\n");
#endif
}

void w_free(void)
{
    rspq_wait();
    for (int i = 0; i < chunk_count; i++) {
        chunk_t *ch = &chunks[i];
        if (ch->block) rspq_block_free(ch->block);
        if (ch->glow_block) rspq_block_free(ch->glow_block);
        for (int t = 0; t < TEX_COUNT; t++) rm_free(ch->meshes[t]);
        rm_free(ch->glow);
    }
    memset(chunks, 0, sizeof chunks);
    chunk_count = 0;
    lamp_count = 0;
    prim_count = 0;
    shape_count = 0;
    dyn_count = 0;
    free(grid_first); free(grid_count); free(grid_items);
    grid_first = grid_count = grid_items = NULL;
    grid_w = grid_h = 0;
}

// ---------------------------------------------------------------- drawing

static bool chunk_visible(const T3DViewport *vp, vec3 mn, vec3 mx, vec3 eye, float far)
{
    float dx = maxf(0, maxf(mn.x - eye.x, eye.x - mx.x));
    float dy = maxf(0, maxf(mn.y - eye.y, eye.y - mx.y));
    float dz = maxf(0, maxf(mn.z - eye.z, eye.z - mx.z));
    if (dx * dx + dy * dy + dz * dz > far * far) return false;
    T3DVec3 a = {{ mn.x * LEVEL_SCALE, mn.z * LEVEL_SCALE, mn.y * LEVEL_SCALE }};
    T3DVec3 b = {{ mx.x * LEVEL_SCALE, mx.z * LEVEL_SCALE, mx.y * LEVEL_SCALE }};
    return t3d_frustum_vs_aabb(&vp->viewFrustum, &a, &b);
}

void w_draw(const T3DViewport *vp, vec3 eye, float far)
{
    draw_mode(DRAW_TEX);
    for (int i = 0; i < chunk_count; i++) {
        chunk_t *ch = &chunks[i];
        if (!ch->block || !chunk_visible(vp, ch->mn, ch->mx, eye, ch->detail ? minf(far, DETAIL_DIST * detail_reach[ch->detail]) : far)) continue;
        rspq_block_run(ch->block);
        w_drawn_tris += ch->tris;
    }
}

void w_draw_glow(const T3DViewport *vp, vec3 eye, float far)
{
    bool any = false;
    for (int i = 0; i < chunk_count; i++) {
        chunk_t *ch = &chunks[i];
        if (!ch->glow_block || !chunk_visible(vp, ch->gmn, ch->gmx, eye, far)) continue;
        if (!any) {
            draw_mode(DRAW_GLOW);
            draw_glow(WHITE, 1);
            any = true;
        }
        rspq_block_run(ch->glow_block);
    }
}

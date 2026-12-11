#include <libdragon.h>
#include <t3d/t3d.h>
#include "mesh.h"

typedef struct {
    vec3 p, n;
    float u, v;
    col3 c;
} vert_t;

typedef struct {
    int first_vert, vert_count;
    int first_index, index_count;   // triangles, as vertex numbers within the patch
} patch_t;

struct rmesh {
    vert_t *verts;
    uint8_t *index;
    patch_t *patches;
    int vert_count, vert_cap, index_count, index_cap, patch_count, patch_cap;
    int tris;
    float scale;
    int tex_px;
    light_kind light;
    bool no_bottoms;
    light_fn fn;
    void *ctx;
    xf_t xf;
    vec3 mn, mx;
    T3DVertPacked *packed;
    int16_t *strips;
};

rmesh *rm_new(float pos_scale, int tex_px)
{
    rmesh *m = calloc(1, sizeof *m);
    m->scale = pos_scale;
    m->tex_px = tex_px;
    m->xf = xf_ident();
    m->mn = V(1e9f, 1e9f, 1e9f);
    m->mx = V(-1e9f, -1e9f, -1e9f);
    return m;
}

static void free_cpu(rmesh *m)
{
    free(m->verts);
    free(m->index);
    free(m->patches);
    m->verts = NULL;
    m->index = NULL;
    m->patches = NULL;
    m->vert_cap = m->index_cap = m->patch_cap = 0;
}

void rm_free(rmesh *m)
{
    if (!m) return;
    if (m->packed) free_uncached(m->packed);
    if (m->strips) free_uncached(m->strips);
    free_cpu(m);
    free(m);
}

void rm_reset(rmesh *m)
{
    m->vert_count = m->index_count = m->patch_count = m->tris = 0;
    m->mn = V(1e9f, 1e9f, 1e9f);
    m->mx = V(-1e9f, -1e9f, -1e9f);
}

void rm_no_bottoms(rmesh *m) { m->no_bottoms = true; }
void rm_set_light(rmesh *m, light_kind k, light_fn fn, void *ctx) { m->light = k; m->fn = fn; m->ctx = ctx; }
xf_t *rm_xf(rmesh *m) { return &m->xf; }
bool rm_empty(const rmesh *m) { return m->patch_count == 0; }


int rm_vert_count(const rmesh *m) { return m->vert_count; }
int rm_tri_count(const rmesh *m) { return m->tris; }
void rm_bounds(const rmesh *m, vec3 *mn, vec3 *mx) { *mn = m->mn; *mx = m->mx; }

static void begin_patch(rmesh *m)
{
    if (m->patch_count == m->patch_cap) {
        m->patch_cap = m->patch_cap ? m->patch_cap * 2 : 32;
        m->patches = realloc(m->patches, m->patch_cap * sizeof *m->patches);
    }
    m->patches[m->patch_count] = (patch_t){ m->vert_count, 0, m->index_count, 0 };
}

static void end_patch(rmesh *m)
{
    patch_t *p = &m->patches[m->patch_count];
    p->vert_count = m->vert_count - p->first_vert;
    p->index_count = m->index_count - p->first_index;
    if (p->index_count > 0) m->patch_count++;
}

// local position and normal, through the mesh's transform
static void add_vert(rmesh *m, vec3 p, vec3 n, float u, float v, col3 c)
{
    if (m->vert_count == m->vert_cap) {
        m->vert_cap = m->vert_cap ? m->vert_cap * 2 : 64;
        m->verts = realloc(m->verts, m->vert_cap * sizeof *m->verts);
        assertf(m->verts, "out of memory (a mesh of %d)", m->vert_cap);
    }
    vec3 wp = xf_point(&m->xf, p);
    vert_t *vt = &m->verts[m->vert_count++];
    vt->p = wp;
    vt->n = vnorm(xf_dir(&m->xf, n));
    vt->u = u;
    vt->v = v;
    vt->c = c;
    m->mn = V(minf(m->mn.x, wp.x), minf(m->mn.y, wp.y), minf(m->mn.z, wp.z));
    m->mx = V(maxf(m->mx.x, wp.x), maxf(m->mx.y, wp.y), maxf(m->mx.z, wp.z));
}

static void add_tri(rmesh *m, int a, int b, int c)
{
    if (m->index_count + 3 > m->index_cap) {
        m->index_cap = m->index_cap ? m->index_cap * 2 : 192;
        m->index = realloc(m->index, m->index_cap);
        assertf(m->index, "out of memory (a mesh's triangles, %d)", m->index_cap);
    }
    m->index[m->index_count++] = a;
    m->index[m->index_count++] = b;
    m->index[m->index_count++] = c;
    m->tris++;
}

void rm_merge(rmesh *dst, const rmesh *src, const xf_t *x)
{
    for (int p = 0; p < src->patch_count; p++) {
        const patch_t *pa = &src->patches[p];
        begin_patch(dst);
        xf_t saved = dst->xf;
        dst->xf = *x;
        for (int k = 0; k < pa->vert_count; k++) {
            const vert_t *v = &src->verts[pa->first_vert + k];
            add_vert(dst, v->p, v->n, v->u, v->v, v->c);
        }
        dst->xf = saved;
        for (int k = 0; k < pa->index_count; k += 3)
            add_tri(dst, src->index[pa->first_index + k], src->index[pa->first_index + k + 1], src->index[pa->first_index + k + 2]);
        end_patch(dst);
    }
}

// Unreal's front face: (c - a) x (b - a) points out. Through the swap of Y and Z to Tiny3D's
// right-handed space that's exactly Tiny3D's counter-clockwise front, so the rule carries over.
static bool front(vec3 a, vec3 b, vec3 c, vec3 n)
{
    return vdot(vcross(vsub(c, a), vsub(b, a)), n) >= 0;
}

void rm_quad_uv(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, col3 col,
                float ua, float va, float ub, float vb, float uc, float vc, float ud, float vd)
{
    begin_patch(m);
    add_vert(m, a, n, ua, va, col);
    add_vert(m, b, n, ub, vb, col);
    add_vert(m, c, n, uc, vc, col);
    add_vert(m, d, n, ud, vd, col);
    if (front(a, b, c, n)) { add_tri(m, 0, 1, 2); add_tri(m, 0, 2, 3); }
    else { add_tri(m, 0, 2, 1); add_tri(m, 0, 3, 2); }
    end_patch(m);
}

void rm_quad(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, col3 col)
{
    rm_quad_uv(m, a, b, c, d, n, col, 0, 0, 1, 0, 1, 1, 0, 1);
}

void rm_tri(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 n, col3 col)
{
    rm_tri_uv(m, a, b, c, n, col, 0, 0, 1, 0, 0, 1);
}

void rm_tri_uv(rmesh *m, vec3 a, vec3 b, vec3 c, vec3 n, col3 col, float ua, float va, float ub, float vb, float uc, float vc)
{
    begin_patch(m);
    add_vert(m, a, n, ua, va, col);
    add_vert(m, b, n, ub, vb, col);
    add_vert(m, c, n, uc, vc, col);
    if (front(a, b, c, n)) add_tri(m, 0, 1, 2);
    else add_tri(m, 0, 2, 1);
    end_patch(m);
}

void rm_grid(rmesh *m, vec3 a, vec3 u, vec3 v, int nu, int nv, vec3 n, col3 col, float u0, float v0, float u1, float v1)
{
    nu = maxi(1, nu);
    nv = maxi(1, nv);
    // texture coordinates are 16-bit (+-16 tiles of 64 texels): no tile of the grid may span
    // more than 12, and no patch either
    nu = maxi(nu, (int)ceilf(fabsf(u1 - u0) / 12));
    nv = maxi(nv, (int)ceilf(fabsf(v1 - v0) / 12));
    // larger grids are split so each patch fits Tiny3D's vertex cache
    while ((nu + 1) * (nv + 1) > T3D_VERTEX_CACHE_SIZE || (nu > 1 && fabsf(u1 - u0) > 12) || (nv > 1 && fabsf(v1 - v0) > 12)) {
        bool split_u = (nu + 1) * (nv + 1) > T3D_VERTEX_CACHE_SIZE ? nu >= nv : (nu > 1 && fabsf(u1 - u0) > 12);
        if (split_u) {
            int h = nu / 2;
            float um = lerpf(u0, u1, (float)h / nu);
            rm_grid(m, a, vmul(u, (float)h / nu), v, h, nv, n, col, u0, v0, um, v1);
            a = vmad(a, u, (float)h / nu);
            u = vmul(u, (float)(nu - h) / nu);
            u0 = um;
            nu -= h;
        } else {
            int h = nv / 2;
            float vm = lerpf(v0, v1, (float)h / nv);
            rm_grid(m, a, u, vmul(v, (float)h / nv), nu, h, n, col, u0, v0, u1, vm);
            a = vmad(a, v, (float)h / nv);
            v = vmul(v, (float)(nv - h) / nv);
            v0 = vm;
            nv -= h;
        }
    }
    begin_patch(m);
    for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
            float fa = (float)i / nu, fb = (float)j / nv;
            add_vert(m, vadd(vadd(a, vmul(u, fa)), vmul(v, fb)), n, lerpf(u0, u1, fa), lerpf(v0, v1, fb), col);
        }
    bool f = front(a, vadd(a, u), vadd(vadd(a, u), v), n);
    for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
            int A = j * (nu + 1) + i, B = A + 1, D = A + nu + 1, C = D + 1;
            if (f) { add_tri(m, A, B, C); add_tri(m, A, C, D); }
            else { add_tri(m, A, C, B); add_tri(m, A, D, C); }
        }
    end_patch(m);
}

void rm_cap(rmesh *m, vec3 c, float r, int sides, col3 col, float tex_k, float tex_o)
{
    begin_patch(m);
    for (int i = 0; i < sides; i++) {
        float a = 2 * PI * i / sides, x = cosf(a) * r, y = sinf(a) * r;
        add_vert(m, vadd(c, V(x, y, 0)), V(0, 0, 1), tex_o + x * tex_k, tex_o + y * tex_k, col);
    }
    const vert_t *v = &m->verts[m->patches[m->patch_count].first_vert];
    bool f = front(v[0].p, v[1].p, v[2].p, V(0, 0, 1));
    for (int i = 1; i < sides - 1; i++) {
        if (f) add_tri(m, 0, i, i + 1);
        else add_tri(m, 0, i + 1, i);
    }
    end_patch(m);
}

void rm_ring_begin(rmesh *m) { begin_patch(m); }

void rm_ring_vert(rmesh *m, vec3 p, vec3 n, float u, float v, col3 col)
{
    // (level shapes: no transform)
    xf_t saved = m->xf;
    m->xf = xf_ident();
    add_vert(m, p, n, u, v, col);
    m->xf = saved;
}

void rm_ring_end(rmesh *m, int sides, int rows, vec3 axis_base)
{
    const vert_t *v0 = &m->verts[m->patches[m->patch_count].first_vert];
    for (int row = 0; row < rows; row++)
        for (int i = 0; i < sides; i++) {
            int A = row * (sides + 1) + i, B = A + 1, D = A + sides + 1, C = D + 1;
            vec3 out = vsub(v0[A].p, axis_base);
            out.z = 0;
            bool top_point = vdist(v0[D].p, v0[C].p) < 0.01f;
            if (front(v0[A].p, v0[B].p, v0[C].p, out)) { add_tri(m, A, B, C); if (!top_point) add_tri(m, A, C, D); }
            else { add_tri(m, A, C, B); if (!top_point) add_tri(m, A, D, C); }
        }
    end_patch(m);
}

void rm_box(rmesh *m, vec3 c, vec3 h, col3 col, int skip)
{
    vec3 X = V(h.x, 0, 0), Y = V(0, h.y, 0), Z = V(0, 0, h.z);
#define P3(a, b, cc) vadd(vadd(vadd(c, a), b), cc)
    vec3 nX = vmul(X, -1), nY = vmul(Y, -1), nZ = vmul(Z, -1);
    if (!(skip & 1)) rm_quad_uv(m, P3(X, nY, nZ), P3(X, Y, nZ), P3(X, Y, Z), P3(X, nY, Z), V(1, 0, 0), col, 0, 1, 1, 1, 1, 0, 0, 0);
    if (!(skip & 2)) rm_quad_uv(m, P3(nX, Y, nZ), P3(nX, nY, nZ), P3(nX, nY, Z), P3(nX, Y, Z), V(-1, 0, 0), col, 0, 1, 1, 1, 1, 0, 0, 0);
    if (!(skip & 4)) rm_quad_uv(m, P3(Y, X, nZ), P3(Y, nX, nZ), P3(Y, nX, Z), P3(Y, X, Z), V(0, 1, 0), col, 0, 1, 1, 1, 1, 0, 0, 0);
    if (!(skip & 8)) rm_quad_uv(m, P3(nY, nX, nZ), P3(nY, X, nZ), P3(nY, X, Z), P3(nY, nX, Z), V(0, -1, 0), col, 0, 1, 1, 1, 1, 0, 0, 0);
    if (!(skip & 16)) rm_quad(m, P3(Z, nX, nY), P3(Z, X, nY), P3(Z, X, Y), P3(Z, nX, Y), V(0, 0, 1), col);
    if (!(skip & 32)) rm_quad(m, P3(nZ, nX, Y), P3(nZ, X, Y), P3(nZ, X, nY), P3(nZ, nX, nY), V(0, 0, -1), col);
#undef P3
}

void rm_box_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col)
{
    xf_t saved = m->xf;
    m->xf = xf_mul(saved, xf_rot(c, pitch, yaw, roll));
    rm_box(m, V(0, 0, 0), h, col, 0);
    m->xf = saved;
}

void rm_prism(rmesh *m, vec3 base, float r, float h, int sides, col3 col, float top_r)
{
    if (top_r < 0) top_r = r;
    vec3 top = vadd(base, V(0, 0, h));
    float slope = (r - top_r) / maxf(h, 1);
    if (sides >= 6 && 2 * (sides + 1) <= T3D_VERTEX_CACHE_SIZE) {
        // round: the sides share their edges (smooth), the caps are flat fans
        begin_patch(m);
        for (int i = 0; i <= sides; i++) {
            float a = 2 * PI * i / sides;
            vec3 d = V(cosf(a), sinf(a), 0), n = vnorm(vadd(d, V(0, 0, slope)));
            add_vert(m, vmad(base, d, r), n, (float)i / sides, 1, col);
            add_vert(m, top_r > 0 ? vmad(top, d, top_r) : top, n, (float)i / sides, 0, col);
        }
        for (int i = 0; i < sides; i++) {
            int a = i * 2, b = a + 2, at = a + 1, bt = a + 3;
            vec3 pa = vmad(base, V(cosf(2 * PI * i / sides), sinf(2 * PI * i / sides), 0), r);
            vec3 pb = vmad(base, V(cosf(2 * PI * (i + 1) / sides), sinf(2 * PI * (i + 1) / sides), 0), r);
            vec3 out = vsub(vmul(vadd(pa, pb), 0.5f), base);
            if (front(pa, pb, top, out)) { add_tri(m, a, b, bt); if (top_r > 0) add_tri(m, a, bt, at); }
            else { add_tri(m, a, bt, b); if (top_r > 0) add_tri(m, a, at, bt); }
        }
        end_patch(m);
        for (int cap = 0; cap < 2; cap++) {
            float rr = cap ? top_r : r;
            if (rr <= 0 || (!cap && m->no_bottoms)) continue;
            vec3 o = cap ? top : base, n = V(0, 0, cap ? 1 : -1);
            begin_patch(m);
            for (int i = 0; i < sides; i++) {
                float a = 2 * PI * i / sides;
                add_vert(m, vmad(o, V(cosf(a), sinf(a), 0), rr), n, 0, 0, col);
            }
            for (int i = 1; i < sides - 1; i++) {
                vec3 p0 = vmad(o, V(1, 0, 0), rr), p1 = vmad(o, V(cosf(2 * PI * i / sides), sinf(2 * PI * i / sides), 0), rr),
                     p2 = vmad(o, V(cosf(2 * PI * (i + 1) / sides), sinf(2 * PI * (i + 1) / sides), 0), rr);
                if (front(p0, p1, p2, n)) add_tri(m, 0, i, i + 1);
                else add_tri(m, 0, i + 1, i);
            }
            end_patch(m);
        }
        return;
    }
    for (int i = 0; i < sides; i++) {
        float a0 = 2 * PI * i / sides, a1 = 2 * PI * (i + 1) / sides;
        vec3 d0 = V(cosf(a0), sinf(a0), 0), d1 = V(cosf(a1), sinf(a1), 0);
        vec3 n = vnorm(vadd(vmul(vadd(d0, d1), 0.5f), V(0, 0, slope)));
        if (top_r > 0)
            rm_quad_uv(m, vmad(base, d0, r), vmad(base, d1, r), vmad(top, d1, top_r), vmad(top, d0, top_r), n, col,
                       (float)i / sides, 1, (float)(i + 1) / sides, 1, (float)(i + 1) / sides, 0, (float)i / sides, 0);
        else
            rm_tri(m, vmad(base, d0, r), vmad(base, d1, r), top, n, col);   // a cone: no wasted half-quads
        if (top_r > 0) rm_tri(m, top, vmad(top, d0, top_r), vmad(top, d1, top_r), V(0, 0, 1), col);
        if (!m->no_bottoms) rm_tri(m, base, vmad(base, d1, r), vmad(base, d0, r), V(0, 0, -1), col);
    }
}

void rm_prism_x(rmesh *m, vec3 base, float r, float len, int sides, col3 col)
{
    xf_t saved = m->xf;
    m->xf = xf_mul(saved, xf_rot(base, -90, 0, 0));   // +Z becomes +X
    rm_prism(m, V(0, 0, 0), r, len, sides, col, -1);
    m->xf = saved;
}

static float spow(float v, float e) { return v < 0 ? -powf(-v, e) : powf(v, e); }

// A superellipsoid round c: h its half extents, e how round (1: an ellipsoid; toward 0: a box);
// seg0: the first segment's angle in segments (0.5: flats facing the axes, as a rounded box's)
static void superq2(rmesh *m, vec3 c, vec3 r, int rings, int segs, col3 col, bool inside, float e, float e2, float seg0);
static void superq(rmesh *m, vec3 c, vec3 r, int rings, int segs, col3 col, bool inside, float e, float seg0)
{
    superq2(m, c, r, rings, segs, col, inside, e, e, seg0);
}

// ... e its roundness top to bottom, e2 round its middle
static void superq2(rmesh *m, vec3 c, vec3 r, int rings, int segs, col3 col, bool inside, float e, float e2, float seg0)
{
    // smooth: neighbouring faces share their corners (a quarter of the vertices of the Unreal
    // version's facets, and rounder shading); too big for one batch, it's cut into bands
    int band = maxi(1, (T3D_VERTEX_CACHE_SIZE / (segs + 1)) - 1);
    float ne = 2 - e, ne2 = 2 - e2;
    for (int i0 = 0; i0 < rings; i0 += band) {
        int i1 = mini(rings, i0 + band);
        begin_patch(m);
        for (int i = i0; i <= i1; i++)
            for (int j = 0; j <= segs; j++) {
                float th = PI * i / rings, ph = 2 * PI * (j + seg0) / segs;
                float st = sinf(th), ct = cosf(th), cp = cosf(ph), sp = sinf(ph);
                if (i == 0 || i == rings) st = 0;
                vec3 d = V(spow(st, e) * spow(cp, e2), spow(st, e) * spow(sp, e2), spow(ct, e));
                vec3 g = V(spow(st, ne) * spow(cp, ne2), spow(st, ne) * spow(sp, ne2), spow(ct, ne));
                vec3 n = vnorm(V(g.x / maxf(r.x, 1e-3f), g.y / maxf(r.y, 1e-3f), g.z / maxf(r.z, 1e-3f)));
                add_vert(m, vadd(c, vmul3(d, r)), inside ? vmul(n, -1) : n, (float)j / segs, (float)i / rings, col);
            }
        for (int i = i0; i < i1; i++)
            for (int j = 0; j < segs; j++) {
                int A = (i - i0) * (segs + 1) + j, B = A + 1, E = A + segs + 1, D = E + 1;
                vec3 pa = m->verts[m->patches[m->patch_count].first_vert + A].p;
                vec3 pb = m->verts[m->patches[m->patch_count].first_vert + B].p;
                vec3 pd = m->verts[m->patches[m->patch_count].first_vert + D].p;
                vec3 pe = m->verts[m->patches[m->patch_count].first_vert + E].p;
                vec3 out = vsub(vmul(vadd(vadd(pa, pb), vadd(pd, pe)), 0.25f), xf_point(&m->xf, c));
                if (inside) out = vmul(out, -1);
                // (at the poles one of each pair is a point: just the triangle that isn't)
                if (i > 0) { if (front(pa, pb, pd, out)) add_tri(m, A, B, D); else add_tri(m, A, D, B); }
                if (i < rings - 1) { if (front(pa, pd, pe, out)) add_tri(m, A, D, E); else add_tri(m, A, E, D); }
            }
        end_patch(m);
    }
}

void rm_sphere(rmesh *m, vec3 c, vec3 r, int rings, int segs, col3 col, bool inside)
{
    superq(m, c, r, rings, segs, col, inside, 1, 0);
}

void rm_rbox(rmesh *m, vec3 c, vec3 h, col3 col, float e, int rings, int segs)
{
    superq(m, c, h, rings, segs, col, false, e, 0.5f);
}

void rm_rbox_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e, int rings, int segs)
{
    xf_t saved = m->xf;
    m->xf = xf_mul(saved, xf_rot(c, pitch, yaw, roll));
    superq(m, V(0, 0, 0), h, rings, segs, col, false, e, 0.5f);
    m->xf = saved;
}

void rm_tire(rmesh *m, vec3 at, float r, float w, col3 col, int segs)
{
    xf_t saved = m->xf;
    m->xf = xf_mul(saved, xf_rot(at, 0, 0, 90));
    // (small ones: a flat face each side, the shoulders a single bevel)
    superq2(m, V(0, 0, 0), V(r, r, w * 0.5f), r > 40 ? 4 : 3, segs, col, false, r > 40 ? 0.4f : 0.3f, 1, 0);
    m->xf = saved;
}

void rm_soft_rot(rmesh *m, vec3 c, vec3 h, float pitch, float yaw, float roll, col3 col, float e, bool far)
{
    float big = maxf(h.x, maxf(h.y, h.z)), small = minf(h.x, minf(h.y, h.z));
    float mid = h.x + h.y + h.z - big - small;
#ifdef DEV_BOXY
    far = true;   // dev: the old boxy look, to compare the cost
#endif
    // (tiny things, panes and sheets: plain boxes)
    if (big < 1.8f || small < 0.45f || (far && big < 4) || (small <= 1.2f && big >= 10)) { rm_box_rot(m, c, h, pitch, yaw, roll, col); return; }
#ifdef DEV_BOXY
    rm_box_rot(m, c, h, pitch, yaw, roll, col);
    return;
#endif
    int rings = 3, segs = big >= 9 && mid >= 7 ? 8 : big >= 3 ? 6 : 4;
    if (segs == 8 && e >= 0.7f) rings = 4;   // (the egg-shaped: heads)
    if (small <= 5 && big >= small * 6) segs = 4;   // (bars and rails: square, their ends domed)
    if (far) { rings = 3; segs = 4; }
    rm_rbox_rot(m, c, h, pitch, yaw, roll, col, e, rings, segs);
}

void rm_soft(rmesh *m, vec3 c, vec3 h, col3 col) { rm_soft_rot(m, c, h, 0, 0, 0, col, 0.55f, false); }

void rm_pip(rmesh *m, vec3 c, float r, col3 col)
{
    vec3 top = vadd(c, V(0, 0, r)), a = vadd(c, V(r, 0, -r * 0.5f)), b = vadd(c, V(-r * 0.5f, r * 0.87f, -r * 0.5f)), d = vadd(c, V(-r * 0.5f, -r * 0.87f, -r * 0.5f));
    vec3 mid = vmul(vadd(vadd(top, a), vadd(b, d)), 0.25f);
    rm_tri(m, top, a, b, vnorm(vsub(vmul(vadd(vadd(top, a), b), 1 / 3.f), mid)), col);
    rm_tri(m, top, b, d, vnorm(vsub(vmul(vadd(vadd(top, b), d), 1 / 3.f), mid)), col);
    rm_tri(m, top, d, a, vnorm(vsub(vmul(vadd(vadd(top, d), a), 1 / 3.f), mid)), col);
    rm_tri(m, a, d, b, V(0, 0, -1), col);
}

void rm_diamond(rmesh *m, vec3 c, float r, col3 col, float tall)
{
    vec3 up = V(0, 0, r * tall), dn = V(0, 0, -r * tall);
    vec3 ring[4] = { V(r, 0, 0), V(0, r, 0), V(-r, 0, 0), V(0, -r, 0) };
    for (int i = 0; i < 4; i++) {
        vec3 a = ring[i], b = ring[(i + 1) % 4];
        vec3 mid = vmul(vadd(a, b), 0.5f);
        rm_tri(m, vadd(c, up), vadd(c, a), vadd(c, b), vnorm(vmad(mid, up, 0.5f)), col);
        rm_tri(m, vadd(c, dn), vadd(c, b), vadd(c, a), vnorm(vmad(mid, dn, 0.5f)), col);
    }
}

// ---------------------------------------------------------------- packing

// FRetroMesh::Shade: a fixed key light for models
static col3 shade(vec3 n)
{
    static const vec3 key = { 0.45f / 1.0618f, -0.3f / 1.0618f, 0.85f / 1.0618f };
    float v = 0.55f + 0.5f * maxf(0, vdot(n, key)) - 0.12f * maxf(0, -n.z);
    return C3(v, v, v);
}

// The Unreal version's material doubled a linear vertex colour (colour^2.2 x light / 2); on the
// N64 there's no overbright and no gamma, so the same picture comes from colour x light^(1/2.2),
// clamped
static uint32_t lit_rgba(const rmesh *m, const vert_t *v)
{
    col3 l;
    if (m->light == LIGHT_FLAT) {
        // glow: the colour at full strength, its brightness in alpha (see DRAW_GLOW)
        float k = maxf(v->c.r, maxf(v->c.g, v->c.b));
        if (k < 1e-3f) return 0;
        float s = 1 / minf(k, 1) / maxf(k, 1);
        return ((uint32_t)u8(v->c.r * s) << 24) | ((uint32_t)u8(v->c.g * s) << 16) | ((uint32_t)u8(v->c.b * s) << 8) | u8(minf(k, 1));
    }
    switch (m->light) {
    case LIGHT_FN: l = m->fn(v->p, v->n, m->ctx); break;
    default: l = shade(v->n); break;
    }
    l = C3(powf(maxf(l.r, 0), 0.4545f), powf(maxf(l.g, 0), 0.4545f), powf(maxf(l.b, 0), 0.4545f));
    return ((uint32_t)u8(v->c.r * l.r) << 24) | ((uint32_t)u8(v->c.g * l.g) << 16) | ((uint32_t)u8(v->c.b * l.b) << 8) | 255;
}

static void pack(const rmesh *m, T3DVertPacked *out, int i, const vert_t *v, float du, float dv, uint32_t rgba)
{
    T3DVertPacked *p = &out[i / 2];
    int16_t pos[3], st[2];
    // game (X, Y, Z) -> Tiny3D (X, Z, Y)
    pos[0] = (int16_t)clampf(lroundf(v->p.x * m->scale), -32767, 32767);
    pos[1] = (int16_t)clampf(lroundf(v->p.z * m->scale), -32767, 32767);
    pos[2] = (int16_t)clampf(lroundf(v->p.y * m->scale), -32767, 32767);
    float tp = m->tex_px * 32.0f;
    st[0] = (int16_t)clampf(lroundf((v->u - du) * tp), -32768, 32767);
    st[1] = (int16_t)clampf(lroundf((v->v - dv) * tp), -32768, 32767);
    if (i & 1) {
        memcpy(p->posB, pos, sizeof pos); p->normB = 0; p->rgbaB = rgba; memcpy(p->stB, st, sizeof st);
    } else {
        memcpy(p->posA, pos, sizeof pos); p->normA = 0; p->rgbaA = rgba; memcpy(p->stA, st, sizeof st);
    }
}

// What a patch is, for drawing it the quickest way: a lone quad (2), a lone triangle (1), or
// anything else (0). Quads and triangles in a row with nothing shared go to Tiny3D as a run, one
// command for the lot
static int patch_kind(const rmesh *m, const patch_t *pa, uint8_t order[4])
{
    const uint8_t *t = &m->index[pa->first_index];
    if (pa->vert_count == 3 && pa->index_count == 3) {
        memcpy(order, t, 3);
        return 1;
    }
    if (pa->vert_count != 4 || pa->index_count != 6) return 0;
    // (its corners as a run wants them: 0 1 2, 3 2 1)
    for (int k = 0; k < 3; k++) {
        int p = t[k], a = t[(k + 1) % 3], b = t[(k + 2) % 3];
        for (int j = 0; j < 3; j++)
            if (t[3 + (j + 1) % 3] == b && t[3 + (j + 2) % 3] == a && t[3 + j] != p) {
                order[0] = p; order[1] = a; order[2] = b; order[3] = t[3 + j];
                return 2;
            }
    }
    return 0;
}

// A patch's triangles as indices for Tiny3D's strips (base: where its vertices are in the batch):
// two that share an edge, one after the other, are a strip of four; any other's one of three.
// Returns how many indices
static int strip_patch(const rmesh *m, const patch_t *pa, int base, int16_t *out)
{
    const uint8_t *t = &m->index[pa->first_index];
    int n = 0;
    for (int i = 0; i < pa->index_count; i += 3) {
        int16_t s[4];
        int len = 0;
        for (int k = 0; i + 3 < pa->index_count && k < 3 && !len; k++)
            for (int j = 0; j < 3 && !len; j++)
                // (x y z) and then (z y w)
                if (t[i + 3 + j] == t[i + (k + 2) % 3] && t[i + 3 + (j + 1) % 3] == t[i + (k + 1) % 3]) {
                    s[0] = t[i + k]; s[1] = t[i + (k + 1) % 3]; s[2] = t[i + (k + 2) % 3]; s[3] = t[i + 3 + (j + 2) % 3];
                    len = 4;
                }
        if (len) i += 3;
        else { s[0] = t[i]; s[1] = t[i + 1]; s[2] = t[i + 2]; len = 3; }
        if (out)
            for (int k = 0; k < len; k++) out[n + k] = (int16_t)((s[k] + base) | (k == 0 ? 0x8000 : 0));
        n += len;
    }
    return n;
}

// (the strips' indices go in the vertex cache's spare end: 36 bytes a vertex there)
#define STRIP_ROOM(verts) ((T3D_VERTEX_CACHE_SIZE - (verts)) * 36 / 2 - 8)

void rm_draw(rmesh *m)
{
    if (m->patch_count == 0) { free_cpu(m); return; }
    // the quads first, then the triangles, then the rest (but the glows in the order they came: they
    // blend over one another, and don't hide one another)
    bool in_order = m->light == LIGHT_FLAT;
    uint16_t *list = malloc(m->patch_count * sizeof *list);
    assertf(list && m->patch_count < 65536, "out of memory (a mesh's patches, %d)", m->patch_count);
    uint8_t order[4];
    int listed = 0;
    for (int want = 2; want >= 0; want--)
        for (int i = 0; i < m->patch_count; i++)
            if (in_order ? want == 0 : patch_kind(m, &m->patches[i], order) == want) list[listed++] = i;
    int capacity = m->vert_count + m->patch_count + 2;
    m->packed = malloc_uncached(sizeof(T3DVertPacked) * ((capacity + 1) / 2));
    assertf(m->packed, "out of memory (a mesh to draw, %d)", capacity);
    int strip_total = 0, strip_at = 0;
    for (int i = 0; i < m->patch_count; i++)
        if (!patch_kind(m, &m->patches[i], order)) strip_total += strip_patch(m, &m->patches[i], 0, NULL) + 4;   // (and to keep each batch's aligned)
    if (strip_total) {
        m->strips = malloc_uncached(strip_total * sizeof *m->strips);
        assertf(m->strips, "out of memory (a mesh's strips, %d)", strip_total);
    }
    int out = 0, p = 0;
    while (p < m->patch_count) {
        int batch_start = out, n = 0, verts = 0, quads = 0, singles = 0, strip = 0;
        int last = 2;
        bool strips = true;   // (a patch that fills the cache by itself hasn't the room)
        while (p + n < m->patch_count) {
            const patch_t *pa = &m->patches[list[p + n]];
            int kind = patch_kind(m, pa, order), more = kind ? 0 : strip_patch(m, pa, 0, NULL);
            if (kind > last || verts + pa->vert_count > T3D_VERTEX_CACHE_SIZE) break;
            last = kind;
            if (strip + more && strip + more > STRIP_ROOM(verts + pa->vert_count)) {
                if (n > 0) break;
                strips = false;
            }
            strip += more;
            quads += kind == 2;
            singles += kind == 1;
            // texture coordinates are 16-bit: bring each patch's near zero (the textures repeat)
            float du = 1e9f, dv = 1e9f;
            for (int k = 0; k < pa->vert_count; k++) {
                du = minf(du, m->verts[pa->first_vert + k].u);
                dv = minf(dv, m->verts[pa->first_vert + k].v);
            }
            du = floorf(du);
            dv = floorf(dv);
            for (int k = 0; k < pa->vert_count; k++) {
                const vert_t *v = &m->verts[pa->first_vert + (kind ? order[k] : k)];
                pack(m, m->packed, out++, v, du, dv, lit_rgba(m, v));
            }
            verts += pa->vert_count;
            n++;
            if (!strips) break;
        }
        assertf(n > 0, "patch too large");
        t3d_vert_load(&m->packed[batch_start / 2], 0, verts);
        if (quads) t3d_quad_draw_unindexed(0, quads);
        if (singles) t3d_tri_draw_unindexed(quads * 4, singles);
        int base = quads * 4 + singles * 3;
        int16_t *idx = m->strips ? &m->strips[strip_at] : NULL;
        int idx_n = 0;
        for (int i = quads + singles; i < n; i++) {
            const patch_t *pa = &m->patches[list[p + i]];
            if (strips) idx_n += strip_patch(m, pa, base, idx + idx_n);
            else for (int k = 0; k < pa->index_count; k += 3) {
                const uint8_t *t = &m->index[pa->first_index + k];
                t3d_tri_draw(base + t[0], base + t[1], base + t[2]);
            }
            base += pa->vert_count;
        }
        if (idx_n) {
            idx[0] &= 0x7FFF;
            t3d_indexbuffer_convert(idx, idx_n);
            t3d_tri_draw_strip_and_sync(idx, idx_n);
            strip_at += (idx_n + 3) & ~3;
        } else t3d_tri_sync();
        p += n;
        if (out & 1) out++;
    }
    free(list);
    free_cpu(m);
}

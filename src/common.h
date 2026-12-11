#pragma once
// Shared maths. The game runs in the Unreal version's own space, so its levels and tuning carry
// over number for number: centimetres, X forward, Y right, Z up (left-handed); yaw 0 faces +X,
// 90 faces +Y. Only the renderer converts to Tiny3D's (right-handed, Y up).

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265f
#define DEG2RAD(d) ((d) * (PI / 180.0f))
#define RAD2DEG(r) ((r) * (180.0f / PI))
#define FB_COUNT 3

typedef struct { float x, y, z; } vec3;
typedef struct { float r, g, b; } col3;

static inline vec3 V(float x, float y, float z) { return (vec3){ x, y, z }; }
static inline vec3 vadd(vec3 a, vec3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline vec3 vsub(vec3 a, vec3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline vec3 vmul(vec3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline vec3 vmul3(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline vec3 vmad(vec3 a, vec3 b, float s) { return V(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
static inline float vdot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float vlen(vec3 a) { return sqrtf(vdot(a, a)); }
static inline float vlen2d(vec3 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline float vdist(vec3 a, vec3 b) { return vlen(vsub(a, b)); }
static inline float vdist2d(vec3 a, vec3 b) { float dx = a.x - b.x, dy = a.y - b.y; return sqrtf(dx * dx + dy * dy); }
static inline vec3 vcross(vec3 a, vec3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline vec3 vnorm(vec3 a)
{
    float l = vlen(a);
    return l > 1e-6f ? vmul(a, 1.0f / l) : V(0, 0, 0);
}
static inline vec3 vnorm2d(vec3 a) { return vnorm(V(a.x, a.y, 0)); }
static inline vec3 vlerp(vec3 a, vec3 b, float t) { return vmad(a, vsub(b, a), t); }
static inline bool vzero(vec3 a) { return a.x == 0 && a.y == 0 && a.z == 0; }

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int maxi(int a, int b) { return a > b ? a : b; }
static inline int mini(int a, int b) { return a < b ? a : b; }
static inline float sq(float v) { return v * v; }

// Unreal's FMath::FindDeltaAngleDegrees: b - a, wrapped to (-180, 180]
static inline float delta_angle(float a, float b)
{
    float d = fmodf(b - a, 360.0f);
    if (d > 180.0f) d -= 360.0f;
    else if (d <= -180.0f) d += 360.0f;
    return d;
}
static inline float wrap_deg(float a) { return delta_angle(0, a); }
// FMath::FixedTurn: yaw toward want by at most step degrees
static inline float fixed_turn(float yaw, float want, float step)
{
    float d = delta_angle(yaw, want);
    if (fabsf(d) <= step) return wrap_deg(want);
    return wrap_deg(yaw + (d > 0 ? step : -step));
}
// FMath::FInterpTo
static inline float finterp(float cur, float target, float dt, float speed)
{
    if (speed <= 0) return target;
    float d = target - cur;
    if (d * d < 1e-8f) return target;
    return cur + d * clampf(dt * speed, 0, 1);
}
static inline vec3 vinterp(vec3 cur, vec3 target, float dt, float speed)
{
    return vlerp(cur, target, clampf(dt * speed, 0, 1));
}

// FRotator(Pitch, Yaw, 0).Vector()
static inline vec3 rot_vec(float pitch, float yaw)
{
    float cp = cosf(DEG2RAD(pitch));
    return V(cp * cosf(DEG2RAD(yaw)), cp * sinf(DEG2RAD(yaw)), sinf(DEG2RAD(pitch)));
}
static inline vec3 yaw_vec(float yaw) { return V(cosf(DEG2RAD(yaw)), sinf(DEG2RAD(yaw)), 0); }
// FVector::Rotation().Yaw
static inline float vec_yaw(vec3 v) { return RAD2DEG(atan2f(v.y, v.x)); }
static inline float vec_pitch(vec3 v) { return RAD2DEG(atan2f(v.z, vlen2d(v))); }

// Distance from p to the segment a-b
static inline float seg_dist(vec3 p, vec3 a, vec3 b)
{
    vec3 ab = vsub(b, a);
    float l2 = vdot(ab, ab);
    float t = l2 > 0 ? clampf(vdot(vsub(p, a), ab) / l2, 0, 1) : 0;
    return vdist(p, vmad(a, ab, t));
}

// Random numbers: the global stream, and seeded streams (FRandomStream) for level decor
static inline float frand(void) { return (float)(rand() & 0xFFFF) / 65536.0f; }
static inline float frange(float lo, float hi) { return lo + (hi - lo) * frand(); }
static inline int irange(int lo, int hi) { return lo + (hi > lo ? rand() % (hi - lo + 1) : 0); }
typedef struct { uint32_t s; } rstream;
static inline rstream rs_make(int seed) { return (rstream){ (uint32_t)seed * 2654435761u + 12345u }; }
static inline float rs_frand(rstream *r)
{
    r->s = r->s * 196314165u + 907633515u;
    return (float)(r->s >> 8) / 16777216.0f;
}
static inline float rs_range(rstream *r, float lo, float hi) { return lo + (hi - lo) * rs_frand(r); }
static inline vec3 rs_unit(rstream *r)
{
    for (;;) {
        vec3 v = V(rs_range(r, -1, 1), rs_range(r, -1, 1), rs_range(r, -1, 1));
        float l = vdot(v, v);
        if (l > 0.01f && l <= 1) return vmul(v, 1 / sqrtf(l));
    }
}
static inline vec3 rand_unit(void)
{
    for (;;) {
        vec3 v = V(frange(-1, 1), frange(-1, 1), frange(-1, 1));
        float l = vdot(v, v);
        if (l > 0.01f && l <= 1) return vmul(v, 1 / sqrtf(l));
    }
}

// Colours, picked by eye (sRGB, as the Unreal version's FLinearColors were written)
static inline col3 C3(float r, float g, float b) { return (col3){ r, g, b }; }
static inline col3 cmul(col3 c, float s) { return C3(c.r * s, c.g * s, c.b * s); }
static inline col3 cmul3(col3 a, col3 b) { return C3(a.r * b.r, a.g * b.g, a.b * b.b); }
static inline col3 cadd(col3 a, col3 b) { return C3(a.r + b.r, a.g + b.g, a.b + b.b); }
static inline col3 clerp(col3 a, col3 b, float t) { return C3(lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t)); }
static inline uint8_t u8(float v) { return (uint8_t)clampf(v * 255.0f + 0.5f, 0, 255); }
#define WHITE C3(1, 1, 1)

// A transform in game space: where its own X, Y and Z axes go, and its origin
typedef struct { vec3 x, y, z, p; } xf_t;
static inline xf_t xf_ident(void) { return (xf_t){ V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), V(0, 0, 0) }; }
static inline vec3 xf_dir(const xf_t *a, vec3 d) { return vadd(vadd(vmul(a->x, d.x), vmul(a->y, d.y)), vmul(a->z, d.z)); }
static inline vec3 xf_point(const xf_t *a, vec3 p) { return vadd(a->p, xf_dir(a, p)); }
static inline xf_t xf_mul(xf_t pa, xf_t ch) { return (xf_t){ xf_dir(&pa, ch.x), xf_dir(&pa, ch.y), xf_dir(&pa, ch.z), xf_point(&pa, ch.p) }; }
// An FRotator (pitch nose up, yaw to the right, roll) at pos, scaled
xf_t xf_rot(vec3 pos, float pitch, float yaw, float roll);   // (draw.c)
static inline xf_t xf_scale(xf_t a, vec3 s) { a.x = vmul(a.x, s.x); a.y = vmul(a.y, s.y); a.z = vmul(a.z, s.z); return a; }
static inline xf_t xf_uscale(xf_t a, float s) { return xf_scale(a, V(s, s, s)); }
static inline xf_t xf_at(vec3 p) { xf_t x = xf_ident(); x.p = p; return x; }

// Formatted text into one of a few rotating buffers (dialog lines built on the fly)
const char *fmt(const char *f, ...) __attribute__((format(printf, 1, 2)));

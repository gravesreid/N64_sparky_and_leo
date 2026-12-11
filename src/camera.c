// The cameras: one behind Sparky, and in two-player mode one behind Leo, each on its own half of
// the screen. A camera follows from behind and above; when something comes between it and its
// character it tilts up over it, then pulls in, then swings round. It must never end up inside
// something, or lose sight of who it's following.

#include "game.h"

view_cam_t cams[2];

#define CAM_PITCH -24.0f
#define CAM_PAD 24.0f      // kept clear of walls: more than the near plane's corners reach
#define TOO_CLOSE 320.0f   // nearer than this is a poor view: look for a better way round
static const float zooms[3] = { 560, 820, 1200 };

void camera_init(void)
{
    memset(cams, 0, sizeof cams);
    for (int i = 0; i < 2; i++) cams[i] = (view_cam_t){ .pitch = CAM_PITCH, .pitch_used = CAM_PITCH, .zoom = 1, .dist = 800, .dist_used = 800 };
}

// how far above a character's middle the camera looks
static float look_up(int i) { return i ? 30 : 45; }

// Straight behind it at once (the start, a checkpoint, a wormhole)
void camera_place(int i, vec3 pos, float yaw)
{
    view_cam_t *k = &cams[i];
    k->yaw = k->yaw_target = yaw;
    k->pitch = k->pitch_used = CAM_PITCH;
    k->dist_used = k->dist;
    k->swing = 0;
    k->focus = k->look = vadd(pos, V(0, 0, look_up(i)));
    k->pos = vsub(k->focus, vmul(rot_vec(k->pitch, yaw), k->dist));
    k->live = true;
}

static void shake(view_cam_t *k, float dt)
{
    if (k->shake <= 0) return;
    k->pos = vmad(k->pos, rand_unit(), k->shake);
    k->shake = maxf(0, k->shake - dt * 30);
}

// how far the camera can see from A back along (pitch, yaw) from its focus: the distance it can
// keep, and whether that's all of it
static float clear_dist(const view_cam_t *k, vec3 A, float pitch, float yaw, bool *all)
{
    float t = w_ray(A, vsub(k->focus, vmul(rot_vec(pitch, yaw), k->dist)), CAM_PAD, true);
    *all = t >= 1;
    return t * k->dist;
}

static void follow(int i, const controls_t *c, const body_t *b, bool cling, float dt)
{
    view_cam_t *k = &cams[i];
    float up = look_up(i);
    vec3 target = vadd(b->pos, V(0, 0, up));
    if (!k->live || vdist(target, k->focus) > 900) camera_place(i, b->pos, k->live ? k->yaw : b->yaw);   // (it jumped: go with it)
    bool ground = !b->falling || cling;
    bool live = playing() && !player.cinematic;
    if (live) {
        if (c->cam_snap != 0) {
            k->yaw_target += c->cam_snap * 45;
            k->idle = 0;
        }
        if (c->recenter) {
            k->yaw_target = k->yaw + delta_angle(k->yaw, b->yaw);
            k->pitch = CAM_PITCH;
        }
        if (c->zoom) k->zoom = clampi(k->zoom + c->zoom, 0, 2);
        // lazily swing round behind while running on the ground (never mid-jump: the stick is
        // camera-relative, so a turning camera bends jumps) and not when running at the camera
        k->idle += dt;
        vec3 v = b->vel;
        if (k->idle > 1.2f && vlen2d(v) > 250 && ground && !cling) {
            float d = delta_angle(k->yaw_target, vec_yaw(v));
            if (fabsf(d) < 110) k->yaw_target += d * clampf(dt * 0.7f * vlen2d(v) / 720, 0, 1);
        }
    }
    k->yaw += delta_angle(k->yaw, k->yaw_target) * clampf(dt * 8, 0, 1);
    // (half a screen's shorter, so closer)
    k->dist = finterp(k->dist, zooms[k->zoom] * (coop_split() ? 0.8f : 1), dt, 5);

    // what it looks at: snappy sideways, a little lazy up and down while jumping, but never letting
    // the character get far above or below the middle of the screen
    k->focus.x = finterp(k->focus.x, target.x, dt, 14);
    k->focus.y = finterp(k->focus.y, target.y, dt, 14);
    k->focus.z = finterp(k->focus.z, target.z, dt, ground ? 8 : 3);
    float lag = coop_split() ? 80 : 140;   // (not so much room in half a screen)
    k->focus.z = clampf(k->focus.z, target.z - lag, target.z + minf(lag, 100));

    // Every line of sight starts at the character itself, which is never inside anything. (The focus
    // trails behind it: on a jump up onto something, it's inside that for a moment.)
    vec3 A = V(b->pos.x, b->pos.y, body_top(b) - CAM_PAD - 12);

    // Somewhere it can see the character from: if something's in the way, tilt up over it first (or
    // down, under a ceiling); only pull in as a last resort.
    static const float tilt[7] = { 0, -12, -24, -36, -48, 14, 28 };
    float want_pitch = k->pitch, want_dist = k->dist, best = -1;
    bool clear = false;
    for (int n = 0; n < 7 && !clear; n++) {
        float pt = clampf(k->pitch + tilt[n], -78, 10);
        float d = clear_dist(k, A, pt, k->yaw, &clear);
        // (nearly as good, but less of a tilt, is better)
        if (clear || d > best * 1.15f + 20) { best = d; want_pitch = pt; }
    }
    if (!clear) want_dist = maxf(best - 2, 50);
    if (clear || best > TOO_CLOSE * 1.3f) k->swing = 0;
    else if (best < TOO_CLOSE && live) {
        // backed into a corner: no tilt sees far enough, so swing round to the clearer side
        if (k->swing == 0) {
            // (whichever way round needs the least turning for a good view)
            float side = 0, top = best + 120;
            for (int n = 1; n <= 5; n++)
                for (int way = -1; way <= 1; way += 2)
                    for (int p = 0; p < 2; p++) {
                        bool all;
                        float d = minf(clear_dist(k, A, k->pitch + (p ? 14 : -12), k->yaw + way * n * 30, &all), 500) - n * 25;
                        if (d > top) { top = d; side = way; }
                    }
            k->swing = side;
        }
        // (the target only just ahead of it, so the turn stops when there's a view)
        if (k->swing) k->yaw_target = k->yaw + k->swing * 22;
    }
    // pulling in is instant, easing back out is slow, so the camera doesn't pump
    k->pitch_used = finterp(k->pitch_used, want_pitch, dt, want_pitch < k->pitch_used ? 9 : 2.5f);
    k->dist_used = want_dist < k->dist_used ? want_dist : finterp(k->dist_used, want_dist, dt, 3);
    vec3 pos;
    float t = 1;
    for (int n = 0; n < 2; n++) {
        // (pulled in, it's on the same line from the character that was found clear)
        vec3 C = vsub(k->focus, vmul(rot_vec(k->pitch_used, k->yaw), k->dist));
        pos = vlerp(A, C, minf(k->dist_used / k->dist, 1));
        t = w_ray(A, pos, CAM_PAD, true);
        if (t >= 1 || t * vdist(A, pos) > 240) break;
        // still easing round something that would leave it in the character's face: go straight there
        k->pitch_used = want_pitch;
        k->dist_used = want_dist;
    }
    if (t < 1) pos = vlerp(A, pos, t);   // never inside a wall
    k->pos = pos;
    // (close up, look right at it, not at where it was)
    k->look = vlerp(A, k->focus, clampf(vdist(A, pos) / 300, 0, 1));
#ifdef DEV_CAM
    {
        static const float cam[3] = { DEV_CAM };
        k->pos = vsub(k->focus, vmul(rot_vec(cam[1], cam[0]), cam[2]));
        k->look = k->focus;
    }
#endif
    shake(k, dt);
#ifdef DEV_CAMCHECK
    // dev: how often the view of the character is blocked, or too close to see it
    {
        static int frames[2], blocked[2], near[2];
        static float least[2] = { 1e9f, 1e9f }, sum[2];
        float d = vdist(A, k->pos);
        frames[i]++;
        blocked[i] += w_ray(k->pos, A, 0, true) < 0.99f || w_inside(k->pos, 2);
        near[i] += d < 150;
        static float said;
        if (d < 150 && game.real_time - said > 0.4f) {
            said = game.real_time;
            debugf("  cam %d CLOSE %.0f: body %.0f %.0f %.0f%s yaw %.0f pitch %.0f->%.0f best %.0f want %.0f used %.0f swing %.0f\n", i, d, b->pos.x, b->pos.y, b->pos.z, b->falling ? " air" : "", k->yaw, k->pitch_used, want_pitch, best, want_dist, k->dist_used, k->swing);
        }
        least[i] = minf(least[i], d);
        sum[i] += d;
        if (frames[i] >= 100) {
            debugf("  cam %d: blocked %d%% close %d%% nearest %.0f mean %.0f\n", i, blocked[i], near[i], least[i], sum[i] / frames[i]);
            frames[i] = blocked[i] = near[i] = 0;
            sum[i] = 0;
            least[i] = 1e9f;
        }
    }
#endif
}

// Each frame: c Sparky's controls (Leo's are coop.pad)
void cameras_update(const controls_t *c, float dt)
{
    view_cam_t *k = &cams[0];
    controls_t s = *c;
    if (coop_split()) s.recenter = s.r;   // (L takes him to Leo)
    c = &s;
    if (player.attract) {
        player.attract_angle += dt * 5;
        float a = DEG2RAD(player.attract_angle);
        k->pos = vadd(vadd(player.attract_center, vmul(V(cosf(a), sinf(a), 0), player.attract_radius)), V(0, 0, player.attract_radius * 0.35f));
        k->look = vadd(player.attract_center, V(0, 0, 250));
    } else if (player.cinematic && !vzero(player.cine_pos)) {
        k->pos = vinterp(k->pos, player.cine_pos, dt, 3);
        k->look = player.cine_look;
    } else if (riding()) {
        ride_camera(0, c, dt);
        shake(k, dt);
    } else {
        follow(0, c, &player.body, player.cling, dt);
    }
    if (coop_split()) {
        controls_t l = coop.pad;
        l.recenter = l.r;   // (L brings him to Sparky)
        if (leo_riding()) {
            ride_camera(1, &l, dt);
            shake(&cams[1], dt);
        } else follow(1, &l, &buddies[coop.buddy].body, false, dt);
    } else {
        cams[1].live = false;
    }
}

void camera_shake(int i, float amount) { cams[i].shake = maxf(cams[i].shake, amount); }

void shake_all(float amount)
{
    camera_shake(0, amount);
    camera_shake(1, amount);
}

void shake_near(vec3 at, float range, float amount)
{
    for (int i = 0; i < 2; i++) {
        body_t *b = i ? pawn_body(1) : &player.body;
        if (b) camera_shake(i, clampf(1 - vdist(b->pos, at) / range, 0, 1) * amount);
    }
}

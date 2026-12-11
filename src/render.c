// The frame, or both halves of it when there are two players on foot: the sky (a gradient by elevation, stars, moons), then the world, the props and the
// characters through Tiny3D, the glows over them, and a blob shadow under Sparky.

#include <libdragon.h>
#include <t3d/t3d.h>
#include "game.h"
#include "draw.h"
#include "mesh.h"

#define NEAR 16.0f   // (the camera keeps 20 cm off walls; nearer would only cost depth precision)
#define MAX_FOG 12000.0f    // the N64's draw distance: the fog closes in no further than this
#define FOV_H 65.0f         // the Unreal camera's (horizontal)
// a screen each: half as tall, so wider, and everything's drawn twice, so not so far
#define SPLIT_FOV_V 42.0f
#define SPLIT_FOG 7000.0f

static T3DViewport viewports[2];
static struct { int y, h; } view;   // the part of the screen being drawn (all of it across)
static rspq_block_t *shadow_disc;
static vec3 cam_pos, cam_f, cam_r, cam_u;
static float focal;

void render_init(void)
{
    for (int i = 0; i < 2; i++) viewports[i] = t3d_viewport_create_buffered(FB_COUNT);
    rmesh *m = rm_new(MODEL_PREC, 0);
    rm_set_light(m, LIGHT_FLAT, NULL, NULL);
    for (int i = 0; i < 10; i++) {
        float a0 = 2 * PI * i / 10, a1 = 2 * PI * (i + 1) / 10;
        rm_tri(m, V(0, 0, 0), V(cosf(a0) * 100, sinf(a0) * 100, 0), V(cosf(a1) * 100, sinf(a1) * 100, 0), V(0, 0, 1), WHITE);
    }
    rspq_block_begin();
    rm_draw(m);
    shadow_disc = rspq_block_end();
}

// ---------------------------------------------------------------- the sky

static bool project(vec3 d, float *x, float *y)
{
    float z = vdot(d, cam_f);
    if (z < 0.1f) return false;
    *x = 160 + vdot(d, cam_r) / z * focal;
    *y = view.y + view.h * 0.5f - vdot(d, cam_u) / z * focal;
    return true;
}

static col3 sky_color(vec3 d)
{
    float h = d.z;
    if (h > 0) return clerp(theme.sky_horizon, theme.sky_top, powf(h, 0.6f));
    return clerp(theme.sky_horizon, theme.sky_bottom, powf(-h, 0.5f));
}

static void sky(void)
{
    // rows of shaded triangles, the colour worked out at both ends of each row, dithered (the 16-bit
    // framebuffer bands a gradient otherwise)
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_SHADE);
    rdpq_mode_dithering(DITHER_SQUARE_SQUARE);
    const int rows = view.h > 120 ? 16 : 8;
    float prev[2][6], cur[2][6];
    for (int i = 0; i <= rows; i++) {
        float y = view.y + (float)i * view.h / rows;
        for (int e = 0; e < 2; e++) {
            float x = e ? 320 : 0;
            vec3 d = vnorm(vadd(vadd(cam_f, vmul(cam_u, (view.y + view.h * 0.5f - y) / focal)), vmul(cam_r, (x - 160) / focal)));
            col3 c = sky_color(d);
            float v[6] = { x, y, c.r, c.g, c.b, 1 };
            memcpy(cur[e], v, sizeof v);
        }
        if (i > 0) {
            rdpq_triangle(&TRIFMT_SHADE, prev[0], prev[1], cur[1]);
            rdpq_triangle(&TRIFMT_SHADE, prev[0], cur[1], cur[0]);
        }
        memcpy(prev, cur, sizeof cur);
    }
    // stars: on a big shell, brighter ones bigger (as the Unreal version's glowing diamonds)
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    if (theme.stars > 0) {
        // (worked out once a chapter)
        static struct { vec3 d; uint32_t c; int s; } stars[400];
        static int star_n, made_n = -1;
        static bool made_ground;
        bool ground = theme.kill_z > -5000;   // planets have ground below
        if (made_n != theme.stars || made_ground != ground) {
            made_n = theme.stars;
            made_ground = ground;
            star_n = 0;
            rstream R = rs_make(1234);
            int n = mini(theme.stars, 400);
            for (int i = 0; i < n; i++) {
                vec3 d = rs_unit(&R);
                float b = rs_range(&R, 0.4f, 1), tint = rs_frand(&R);
                if (d.z < -0.3f && ground) continue;
                col3 c = cmul(clerp(C3(0.7f, 0.8f, 1), C3(1, 0.85f, 0.7f), tint), b);
                stars[star_n].d = d;
                stars[star_n].c = color_to_packed32(RGBA32(u8(c.r), u8(c.g), u8(c.b), u8(0.5f + 0.5f * b)));
                stars[star_n++].s = b > 0.85f ? 2 : 1;
            }
        }
        for (int i = 0; i < star_n; i++) {
            float x, y;
            if (!project(stars[i].d, &x, &y) || x < 0 || y < view.y || x >= 319 || y >= view.y + view.h - 1) continue;
            rdpq_set_prim_color(color_from_packed32(stars[i].c));
            rdpq_fill_rectangle((int)x, (int)y, (int)x + stars[i].s, (int)y + stars[i].s);
        }
    }
    // moons and planets
    for (int i = 0; i < theme.body_count; i++) {
        float x, y;
        if (!project(theme.bodies[i].dir, &x, &y)) continue;
        float z = vdot(theme.bodies[i].dir, cam_f);
        float rx = theme.bodies[i].rx * focal / z, ry = theme.bodies[i].ry * focal / z;
        col3 c = theme.bodies[i].c;
        float k = maxf(c.r, maxf(c.g, c.b));
        rdpq_set_prim_color(RGBA32(u8(c.r / k), u8(c.g / k), u8(c.b / k), u8(minf(k, 1))));
        float px = x + rx, py = y;
        for (int s = 1; s <= 16; s++) {
            float a = 2 * PI * s / 16;
            float qx = x + cosf(a) * rx, qy = y + sinf(a) * ry;
            rdpq_triangle(&TRIFMT_FILL, (float[]){ x, y }, (float[]){ px, py }, (float[]){ qx, qy });
            px = qx;
            py = qy;
        }
    }
}

// ---------------------------------------------------------------- shadows

static void blob_shadow(vec3 pos, float feet, float r)
{
    float z;
    if (w_floor(pos, r * 0.3f, feet - 2500, feet + 5, &z) < 0) return;
    float h = feet - z;
    float k = clampf(1 - h / 1200, 0.3f, 1);
    draw_mode(DRAW_SHADOW);
    rdpq_set_prim_color(RGBA32(0, 0, 0, u8(0.45f * k)));
    xf_t x = xf_scale(xf_at(V(pos.x, pos.y, z + 1.5f)), V(r * k / 100, r * k / 100, 1));
    draw_block(shadow_disc, &x);
}

// ---------------------------------------------------------------- the frame

#ifdef DEV_CHAPTER
static float ms[4];
#define MARK(k) do { uint32_t t = TICKS_READ(); ms[k] += TICKS_DISTANCE(mark, t) * 1000.0f / TICKS_PER_SECOND; mark = t; } while (0)
#else
#define MARK(k) do { } while (0)
#endif

// What character pawn's camera sees (0 Sparky's, 1 Leo's), on screen v of n
static void render_view(int v, int n, int pawn)
{
    bool split = n > 1;
    // (a line's left between the two)
    view.y = v * 121;
    view.h = split ? 119 : 240;
    cam_pos = cams[pawn].pos;
    vec3 look = cams[pawn].look;
    cam_f = vnorm(vsub(look, cam_pos));
    if (vlen(cam_f) < 0.5f) cam_f = V(1, 0, 0);
    // right and up in game space (left-handed: X forward, Y right, Z up)
    cam_r = vnorm(vcross(V(0, 0, 1), cam_f));
    if (vlen(cam_r) < 0.5f) cam_r = V(0, 1, 0);
    cam_u = vcross(cam_f, cam_r);
    float vfov = split ? DEG2RAD(SPLIT_FOV_V) : 2 * atanf(tanf(DEG2RAD(FOV_H) / 2) * 0.75f);
    focal = view.h * 0.5f / tanf(vfov / 2);
    sound_listener(v, cam_pos, vec_yaw(cam_f));
    rig_set_eye(cam_pos, split ? 0.5f : 1);
    body_t *seen = pawn == 1 ? &buddies[coop.buddy].body : &player.body;
    actors_view(pawn, seen->pos);

    rdpq_set_scissor(0, view.y, 320, view.y + view.h);
    sky();

    // (the fog's start stays where the chapter put it, unless that's past half the way to its end)
    float fog_end = minf(theme.fog_end, split ? (ride.kind == RIDE_ROCKET ? 11000 : SPLIT_FOG) : MAX_FOG), fog_start = minf(theme.fog_start, fog_end * 0.5f), far = fog_end + 200;
    T3DViewport *vp = &viewports[v];
    t3d_viewport_set_area(vp, 0, view.y, 320, view.h);
    t3d_frame_start();
    // no antialiasing (Tiny3D turns it on): with fog it needs the RDP's 2-cycle mode and a read of
    // every pixel, which halves the fill rate on real hardware (Cheeto 64 found)
    rdpq_mode_antialias(AA_NONE);
    t3d_viewport_set_projection(vp, vfov, NEAR * LEVEL_SCALE, far * LEVEL_SCALE);
    T3DVec3 eye = {{ cam_pos.x * LEVEL_SCALE, cam_pos.z * LEVEL_SCALE, cam_pos.y * LEVEL_SCALE }};
    T3DVec3 target = {{ look.x * LEVEL_SCALE, look.z * LEVEL_SCALE, look.y * LEVEL_SCALE }};
    if (vdist(look, cam_pos) < 1) target.v[0] += 1;
    T3DVec3 up = {{ 0, 1, 0 }};
    t3d_viewport_look_at(vp, &eye, &target, &up);
    t3d_viewport_attach(vp);
    t3d_screen_clear_depth();   // (only this view's: it's scissored)
    rdpq_set_fog_color(RGBA32(u8(theme.fog.r), u8(theme.fog.g), u8(theme.fog.b), 255));
    t3d_fog_set_range(fog_start * LEVEL_SCALE, fog_end * LEVEL_SCALE);
    t3d_fog_set_enabled(true);
    draw_fog(true);

#ifdef DEV_CHAPTER
    uint32_t mark = TICKS_READ();
#endif
    w_detail_reach(split ? 0.65f : 1, split ? 0.5f : 1);
    w_draw(vp, cam_pos, far);
    MARK(0);
    actors_draw(vp, cam_pos, far);
    enemies_draw(vp, cam_pos, far);
    part2_draw(vp, cam_pos, far);
#ifdef DEV_LINEUP
    {
        // dev: the character models three at a time in front of the camera (DEV_LINEUP=1..6:
        // which three), the player and the HUD hidden
        static const creature_t all[18] = {
            CR_SPARKY, CR_LEO, CR_ALLEYCAT, CR_MEATBALL, CR_LOCAL, CR_ELDER,
            CR_VILLAGER, CR_PIRATEDOG, CR_CAPTAIN, CR_ROBOT, CR_WHISKERTRON, CR_FLUFF,
            CR_FLUFFBIG, CR_BOGBLOB, CR_BEING, CR_TURRET, CR_ORB, CR_ALLEYCAT,
        };
        static rig_t rigs[3];
        static bool built;
        const creature_t *pg = &all[((DEV_LINEUP - 1) % 6) * 3];
        if (!built) {
            for (int i = 0; i < 3; i++) rig_build(&rigs[i], pg[i], DEV_LINEUP == 6 && i == 2 ? 1 : 0);
            built = true;
        }
        draw_mode(DRAW_MODEL);
        vec3 f = vnorm(V(cam_f.x, cam_f.y, 0)), r = vnorm(V(cam_r.x, cam_r.y, 0));
        float feet = body_feet(&player.body);
        float tall = 0;
        for (int i = 0; i < 3; i++) tall = maxf(tall, rigs[i].height);
        for (int i = 0; i < 3; i++) {
            pose_t P = { 0 };
            rigs[i].base_z = -rigs[i].height * 0.5f;
            rig_animate(&rigs[i], 1 / 30.f, &P);
            vec3 at = vadd(vmad(cam_pos, f, 130 + tall * 1.2f), vmul(r, (i - 1) * maxf(70, tall * 0.75f)));
            at.z = feet + rigs[i].height * 0.5f;
            if (DEV_LINEUP > 6) rigs[i].lod = 0.01f;   // (7..12: their far models)
            rig_draw(&rigs[i], at, vec_yaw(f) + 180 - 35);
        }
    }
    player.rig.hidden = true;
#endif
    MARK(1);
    // (Sparky's left out of Leo's view when he's right up against its camera)
    bool in_way = pawn == 1 && !riding() && body_dist(&player.body, cam_pos) < 110;
    if (!player.attract && !in_way && (!player.rig.hidden || riding())) {
        draw_mode(DRAW_MODEL);
        player_draw();
    }
    if (!player.attract && playing()) blob_shadow(player.body.pos, body_feet(&player.body), player.body.radius * 1.3f);
    body_t *leo = pawn_body(1);   // co-op: the Leo somebody's playing gets one too
    if (leo && playing() && (leo_riding() || !buddies[coop.buddy].rig.hidden)) blob_shadow(leo->pos, body_feet(leo), leo->radius * 1.3f);
    MARK(2);
    w_draw_glow(vp, cam_pos, far);
    actors_draw_glow(vp, cam_pos, far);
    part2_draw_glow(vp, cam_pos, far);
    draw_mode_reset();
    rdpq_sync_pipe();
    MARK(3);
}

void render_frame(void)
{
    draw_frame_begin();
    w_drawn_tris = 0;
    if (coop_split()) {
        // player 1's on top, whoever they're playing
        sound_listeners(2);
        for (int v = 0; v < 2; v++) render_view(v, 2, v ^ coop_swapped());
        rdpq_set_scissor(0, 0, 320, 240);
        rdpq_set_mode_fill(RGBA32(0, 0, 0, 255));
        rdpq_fill_rectangle(0, 119, 320, 121);
    } else {
        sound_listeners(1);
        render_view(0, 1, 0);
    }
#ifdef DEV_CHAPTER
    static int n;
    if (++n == 30) {
        debugf("  render ms/frame: world %.1f things %.1f player %.1f glow %.1f\n", ms[0] / n, ms[1] / n, ms[2] / n, ms[3] / n);
        memset(ms, 0, sizeof ms);
        n = 0;
    }
#endif
}

#include <libdragon.h>
#include <t3d/t3d.h>
#include "game.h"
#include "draw.h"

int main(void)
{
    debug_init_isviewer();
    debug_init_usblog();
    display_init(RESOLUTION_320x240, DEPTH_16_BPP, FB_COUNT, GAMMA_NONE, FILTERS_RESAMPLE);
    rdpq_init();
    dfs_init(DFS_DEFAULT_LOCATION);
    input_init();
    t3d_init((T3DInitParams){});
    save_init();
    sound_init();
    music_enable(settings.music);
    srand(TICKS_READ());

#define MEM(tag) do { heap_stats_t h; sys_get_heap_stats(&h); debugf("mem %s: used %d KB of %d KB\n", tag, h.used / 1024, h.total / 1024); } while (0)
    MEM("start");
    tex_init();
    draw_init();
    render_init();
    hud_init();
    MEM("init");
    game_init();
    MEM("level");

    uint32_t last = TICKS_READ();
    for (;;) {
        uint32_t now = TICKS_READ();
        float dt = (float)TICKS_DISTANCE(last, now) / TICKS_PER_SECOND;
        last = now;
        float real_dt = dt;
        (void)real_dt;
        if (dt > 1.0f / 15) dt = 1.0f / 15;   // no huge steps after a hitch (chapter loads)

        controls_t c, c2;
        input_poll();
        input_read_port(&c, 0, dt);
        input_read_port(&c2, 1, dt);   // player 2: Leo, in co-op
#ifdef DEV_PRESS
        // dev: press A every so often (through the menus, the story pages and the dialog)
        if (fmodf(game.real_time, 1.2f) < dt) c.confirm = c.jump = true;
#endif
        uint32_t t0 = TICKS_READ();
        game_update(&c, &c2, dt);
        uint32_t t1 = TICKS_READ();

        surface_t *fb = display_get();
        uint32_t t2 = TICKS_READ();
        rdpq_attach(fb, display_get_zbuf());
        render_frame();
#ifndef DEV_LINEUP
        hud_draw();
#endif
#ifdef DEV_SHOTS
        {
            // dev: screenshots at the given seconds, out through the ISViewer log as base64
            // (tools/shots.py turns them back into PNGs)
            static const float at[] = { DEV_SHOTS };
            static int next;
            if (next < (int)(sizeof at / sizeof at[0]) && game.real_time >= at[next]) {
                rdpq_detach_wait();
                static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
                const uint8_t *px = fb->buffer;
                int n = fb->stride * fb->height;
                debugf("SHOTBEGIN %d %d %d %d\n", next, fb->width, fb->height, fb->stride);
                char line[100];
                int k = 0;
                for (int i = 0; i < n; i += 3) {
                    uint32_t v = (px[i] << 16) | ((i + 1 < n ? px[i + 1] : 0) << 8) | (i + 2 < n ? px[i + 2] : 0);
                    line[k++] = b64[(v >> 18) & 63];
                    line[k++] = b64[(v >> 12) & 63];
                    line[k++] = b64[(v >> 6) & 63];
                    line[k++] = b64[v & 63];
                    if (k >= 96 || i + 3 >= n) {
                        line[k] = 0;
                        debugf("SHOT %s\n", line);
                        k = 0;
                    }
                }
                debugf("SHOTEND\n");
                next++;
                display_show(fb);
            } else rdpq_detach_show();
        }
#else
        rdpq_detach_show();
#endif
        uint32_t t3 = TICKS_READ();
        sound_update();
#if defined(DEV_CHAPTER)
        static int frames;
        static float fps_t, ms_update, ms_wait, ms_render;
        frames++;
        fps_t += real_dt;   // (the time it really took, however slow)
        ms_update += TICKS_DISTANCE(t0, t1) * 1000.0f / TICKS_PER_SECOND;
        ms_wait += TICKS_DISTANCE(t1, t2) * 1000.0f / TICKS_PER_SECOND;
        ms_render += TICKS_DISTANCE(t2, t3) * 1000.0f / TICKS_PER_SECOND;
        if (fps_t > 2) {
            extern int w_drawn_tris;
            debugf("fps %.1f state %d ms/frame: update %.1f wait %.1f render %.1f; world tris %d; pos %.0f %.0f %.0f\n",
                   frames / fps_t, game.state, ms_update / frames, ms_wait / frames, ms_render / frames, w_drawn_tris,
                   player.body.pos.x, player.body.pos.y, player.body.pos.z);
            if (game.boss >= 0) debugf("  boss hp %d form %d%s\n", enemies[game.boss].hp, enemies[game.boss].form, enemies[game.boss].shielded ? " (shielded)" : "");
            if (coop_driving()) {
                body_t *l = &buddies[coop.buddy].body;
                debugf("  leo: pos %.0f %.0f %.0f health %d%s, sparky health %d, catnip %d\n", l->pos.x, l->pos.y, l->pos.z,
                       coop.health, coop.down ? " (down)" : "", player.health, game.catnip);
            }
            frames = 0;
            fps_t = ms_update = ms_wait = ms_render = 0;
        }
#else
        (void)t0; (void)t1; (void)t2; (void)t3;
#endif
    }
}

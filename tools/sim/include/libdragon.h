// The parts of libdragon the game touches, doing nothing: so that its own logic (moving, levels,
// enemies, scripts) runs on a PC, with a bot playing it (tools/sim/sim.c). Nothing's drawn or heard.
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define debugf(...) do { if (sim_verbose) printf(__VA_ARGS__); } while (0)
extern int sim_verbose;
#define assertf(c, ...) do { if (!(c)) { printf("ASSERT: " __VA_ARGS__); printf("\n"); abort(); } } while (0)

typedef struct { int dummy; } rspq_block_t;
static inline void rspq_block_begin(void) {}
static inline rspq_block_t *rspq_block_end(void) { static rspq_block_t b; return &b; }
static inline void rspq_block_free(rspq_block_t *b) { (void)b; }
static inline void rspq_block_run(rspq_block_t *b) { (void)b; }
static inline void rspq_wait(void) {}
extern long sim_vert_bytes;   // what the level's vertices would take
static inline void *malloc_uncached(size_t n) { sim_vert_bytes += n; return malloc(n); }
static inline void free_uncached(void *p) { free(p); }

typedef struct { int total, used; } heap_stats_t;
#define sys_get_heap_stats(h) ((void)(h))
typedef struct { uint8_t r, g, b, a; } color_t;
static inline uint16_t color_to_packed16(color_t c) { (void)c; return 0; }
static inline uint32_t color_to_packed32(color_t c) { return ((uint32_t)c.r << 24) | (c.g << 16) | (c.b << 8) | c.a; }
static inline color_t color_from_packed32(uint32_t v) { return (color_t){ v >> 24, v >> 16, v >> 8, v }; }
#define RGBA32(r, g, b, a) ((color_t){ (uint8_t)(r), (uint8_t)(g), (uint8_t)(b), (uint8_t)(a) })
typedef struct { void *buffer; int stride, width, height; } surface_t;
typedef struct { int width, height; } sprite_t;
enum { FMT_I4, FMT_RGBA16, FMT_IA4, FMT_IA8, FMT_I8, FMT_RGBA32 };
enum { TILE0 };
enum { REPEAT_INFINITE = 1 };
enum { FILTER_POINT, FILTER_BILINEAR };
enum { DITHER_SQUARE_SQUARE, DITHER_NONE_NONE, DITHER_SQUARE_INVSQUARE, DITHER_BAYER_BAYER, DITHER_NOISE_NOISE };
enum { AA_NONE, AA_STANDARD, AA_REDUCED };
static inline surface_t surface_alloc(int f, int w, int h) { (void)f; return (surface_t){ calloc(w * h * 4, 1), w * 2, w, h }; }
static inline sprite_t *sprite_load(const char *p) { static sprite_t s; (void)p; return &s; }
typedef struct { struct { int repeats; } s, t; } rdpq_texparms_t;
typedef struct { float scale_x, scale_y; int width, height, s0, t0; } rdpq_blitparms_t;
typedef struct { int x; } rdpq_trifmt_t;
#define SIM_NOP(...) ((void)0)
#define rdpq_sprite_upload(...) SIM_NOP()
#define rdpq_tex_upload(...) SIM_NOP()
#define rdpq_tex_blit(...) SIM_NOP()
#define rdpq_set_mode_standard() SIM_NOP()
#define rdpq_set_mode_fill(...) SIM_NOP()
#define rdpq_mode_combiner(...) SIM_NOP()
#define rdpq_mode_blender(...) SIM_NOP()
#define rdpq_mode_filter(...) SIM_NOP()
#define rdpq_mode_alphacompare(...) SIM_NOP()
#define rdpq_mode_zbuf(...) SIM_NOP()
#define rdpq_mode_fog(...) SIM_NOP()
#define rdpq_mode_begin() SIM_NOP()
#define rdpq_mode_end() SIM_NOP()
#define rdpq_mode_dithering(...) SIM_NOP()
#define rdpq_mode_antialias(...) SIM_NOP()
#define rdpq_mode_persp(...) SIM_NOP()
#define rdpq_set_prim_color(...) SIM_NOP()
#define rdpq_set_env_color(...) SIM_NOP()
#define rdpq_set_fog_color(...) SIM_NOP()
#define rdpq_set_scissor(...) SIM_NOP()
#define rdpq_fill_rectangle(...) SIM_NOP()
#define rdpq_texture_rectangle_scaled(...) SIM_NOP()
#define rdpq_triangle(...) SIM_NOP()
#define rdpq_sync_pipe() SIM_NOP()
#define TICKS_READ() 0u
#define TICKS_DISTANCE(a, b) 0
#define TICKS_PER_SECOND 93750000

typedef struct { int dummy; } wav64_t;
static inline wav64_t *wav64_load(const char *p, void *o) { static wav64_t w; (void)p; (void)o; return &w; }
#define wav64_play(...) SIM_NOP()
#define wav64_close(...) SIM_NOP()
#define wav64_set_loop(...) SIM_NOP()
#define audio_init(...) SIM_NOP()
#define mixer_init(...) SIM_NOP()
#define mixer_ch_set_limits(...) SIM_NOP()
#define mixer_ch_playing(c) (0)
#define mixer_ch_set_vol(...) SIM_NOP()
#define mixer_ch_set_freq(...) SIM_NOP()
#define mixer_ch_stop(...) SIM_NOP()
#define mixer_try_play() SIM_NOP()

typedef enum { JOYPAD_PORT_1, JOYPAD_PORT_2 } joypad_port_t;
typedef struct { unsigned a, b, z, start, l, r, c_up, c_down, c_left, c_right, d_up, d_down, d_left, d_right; } joypad_buttons_t;
typedef struct { joypad_buttons_t btn; int stick_x, stick_y; } joypad_inputs_t;
static inline bool joypad_is_connected(joypad_port_t p) { return p == JOYPAD_PORT_1; }
static inline joypad_inputs_t joypad_get_inputs(joypad_port_t p) { (void)p; return (joypad_inputs_t){ 0 }; }
static inline joypad_buttons_t joypad_get_buttons_pressed(joypad_port_t p) { (void)p; return (joypad_buttons_t){ 0 }; }
#define joypad_init() SIM_NOP()
#define joypad_poll() SIM_NOP()
#define joypad_set_rumble_active(...) SIM_NOP()
#define joypad_get_rumble_supported(p) (false)

enum { EEPROM_NONE, EEPROM_4K, EEPROM_16K };
#define eeprom_present() EEPROM_NONE
#define eeprom_read_bytes(...) SIM_NOP()
#define eeprom_write_bytes(...) SIM_NOP()

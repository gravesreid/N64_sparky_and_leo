// The parts of Tiny3D the game touches, doing nothing (tools/sim/sim.c)
#pragma once
#include <libdragon.h>
#define T3D_VERTEX_CACHE_SIZE 70
typedef struct { float v[3]; } T3DVec3;
typedef struct { float m[4][4]; } T3DMat4;
typedef struct { int dummy; } T3DMat4FP;
typedef struct { int16_t posA[3]; uint16_t normA; uint32_t rgbaA; int16_t stA[2]; int16_t posB[3]; uint16_t normB; uint32_t rgbaB; int16_t stB[2]; } T3DVertPacked;
typedef struct { float p[6][4]; } T3DFrustum;
typedef struct { T3DFrustum viewFrustum; } T3DViewport;
enum { T3D_FLAG_SHADED = 1, T3D_FLAG_DEPTH = 2, T3D_FLAG_CULL_BACK = 4, T3D_FLAG_NO_LIGHT = 8, T3D_FLAG_TEXTURED = 16 };
#define t3d_frustum_vs_sphere(a, b, c) ((void)(a), (void)(b), true)
#define t3d_frustum_vs_aabb(a, b, c) ((void)(a), (void)(b), (void)(c), true)
#define t3d_viewport_create_buffered(n) ((T3DViewport){ 0 })
#define t3d_viewport_set_projection(...) ((void)0)
#define t3d_viewport_set_area(...) ((void)0)
#define t3d_viewport_look_at(...) ((void)0)
#define t3d_viewport_attach(...) ((void)0)
#define t3d_vert_load(...) ((void)0)
#define t3d_tri_draw(...) ((void)0)
#define t3d_tri_sync() ((void)0)
#define t3d_quad_draw_unindexed(...) ((void)0)
#define t3d_tri_draw_unindexed(...) ((void)0)
#define t3d_tri_draw_strip_and_sync(...) ((void)0)
#define t3d_indexbuffer_convert(...) ((void)0)
#define t3d_matrix_push(...) ((void)0)
#define t3d_matrix_pop(...) ((void)0)
#define t3d_mat4_to_fixed(...) ((void)0)
#define t3d_state_set_drawflags(...) ((void)0)
#define t3d_fog_set_range(...) ((void)0)
#define t3d_fog_set_enabled(...) ((void)0)
#define t3d_frame_start() ((void)0)
#define t3d_screen_clear_depth() ((void)0)

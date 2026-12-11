// Courses: runs of platforms to jump along, laid out in tables (levels.c, levels2.c). Sparky
// jumps about 2 m up and 5 m across; with his somersault, 3.7 m up and 9 m across.

#include "game.h"

void course(const plat_t *p, int n, tex_id stone, tex_id odd, tex_id check)
{
    for (int i = 0; i < n; i++, p++) {
        vec3 half = V(p->h, p->h, 15), c = V(p->x, p->y, p->z - 15);
        float T = p->period > 0 ? p->period : 4;
        switch (p->k) {
        case 's':
        case 'K':
        case 'W':
            w_block(V(p->x, p->y, p->z - 35), V(p->h, p->h, 35), stone, WHITE, 256, 0, true, 0);
            if (p->k == 'K') spawn_checkpoint(V(p->x, p->y, p->z), p->a, check);
            if (p->k == 'W') {
                floorpad_t *f = spawn_pad(V(p->x, p->y, p->z + 10), SWITCH_PAD + (int)p->a);
                if (f) f->time = T;
            }
            break;
        case 'c': spawn_mover(c, half, odd, C3(0.85f, 0.75f, 0.7f), MV_CRUMBLE, V(0, 0, 0), p->period > 0 ? p->period : 3, 0, false); break;
        case 'b': spawn_mover(c, half, odd, WHITE, MV_BLINK, V(0, 0, 0), T * 1.35f, p->phase, true); break;
        case 'B': spawn_mover(c, half, odd, WHITE, MV_BLINK, V(0, 0, 0), T * 1.35f, 0.5f + p->phase, true); break;
        case 'm': spawn_mover(c, half, odd, WHITE, MV_LINEAR, V(p->a, p->b, p->c), T, p->phase, true); break;
        case 'o': spawn_mover(c, half, odd, WHITE, MV_CIRCLE, V(p->a, p->b, p->c), T, p->phase, true); break;
        case 't': spawn_mover(c, half, odd, WHITE, MV_SWITCHED, V(p->a, 0, 0), T, 0, true); break;
        default: break;
        }
    }
}

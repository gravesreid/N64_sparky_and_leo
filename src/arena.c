// Ambushes. Come near one and a ring of light shuts round whoever's there, till everything that
// comes is beaten, wave after wave. Lose a life and it lets go, and waits to be tried again.

#include "p2draw.h"

static ambush_t ambushes[MAX_AMBUSHES];

void arena_clear(void) { memset(ambushes, 0, sizeof ambushes); }

ambush_t *ambush_add(const char *id, vec3 c, float r, const char *waves, bool armed)
{
    for (int i = 0; i < MAX_AMBUSHES; i++)
        if (!ambushes[i].alive) {
            ambush_t *a = &ambushes[i];
            *a = (ambush_t){ .alive = true, .armed = armed, .c = c, .r = r, .waves = waves, .waves_n = 1 };
            strncpy(a->id, id, sizeof a->id - 1);
            for (const char *w = waves; *w; w++) a->waves_n += *w == '|';
            return a;
        }
    return NULL;
}

static ambush_t *find(const char *id)
{
    for (int i = 0; i < MAX_AMBUSHES; i++)
        if (ambushes[i].alive && !strcmp(ambushes[i].id, id)) return &ambushes[i];
    return NULL;
}

void ambush_arm(const char *id) { ambush_t *a = find(id); if (a) a->armed = true; }
bool ambush_beaten(const char *id) { ambush_t *a = find(id); return !a || a->state == 2; }

static ambush_t *current(void)
{
    for (int i = 0; i < MAX_AMBUSHES; i++)
        if (ambushes[i].alive && ambushes[i].state == 1) return &ambushes[i];
    return NULL;
}

static int foes_of(int tag)
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) n += enemies[i].alive && !enemies[i].dead && enemies[i].ambush == tag;
    return n;
}

const char *ambush_status(void)
{
    ambush_t *a = current();
    if (!a) return "";
    if (a->waves_n == 1) return fmt("FIGHT! %d LEFT", foes_of(a - ambushes + 1));
    return fmt("FIGHT! WAVE %d/%d: %d LEFT", mini(a->wave + 1, a->waves_n), a->waves_n, foes_of(a - ambushes + 1));
}

// ---------------------------------------------------------------- who comes

int ambush_spawn(const char *letters, vec3 c, float r, float face)
{
    int n = 0, made = 0;
    while (letters[n] && letters[n] != '|') n++;
    for (int i = 0; i < n; i++) {
        // spread round the far side of it
        float a = face + (n > 1 ? -110 + 220.f * i / (n - 1) : 0);
        vec3 at = vmad(c, yaw_vec(a), r * 0.62f);
        float z;
        if (w_floor(at, 20, c.z - 250, c.z + 350, &z) >= 0) at.z = z;
        else at = vadd(c, V(frange(-60, 60), frange(-60, 60), 0));
        enemy_kind k = EN_BOGBLOB;
        int var = i;
        switch (letters[i]) {
        case 's': k = EN_SPIKER; break;
        case 'c': k = EN_ALLEYCAT; break;
        case 'd': k = EN_PIRATEDOG; break;
        case 'g': k = EN_GUNNER; var = BRUTE_PIRATE; break;
        case 'r': k = EN_ROBOT; break;
        case 'h': k = EN_GUNNER; var = BRUTE_ROBOT; break;
        case 'w': k = EN_WRAITH; break;
        case 'o': k = EN_DRONE; at.z += 260; break;
        case 'B': k = EN_BRUTE; var = BRUTE_BLOB; break;
        case 'C': k = EN_BRUTE; var = BRUTE_CAT; break;
        case 'D': k = EN_BRUTE; var = BRUTE_PIRATE; break;
        case 'R': k = EN_BRUTE; var = BRUTE_ROBOT; break;
        case 'W': k = EN_BRUTE; var = BRUTE_WRAITH; break;
        default: break;
        }
        enemy_t *e = spawn_enemy(k, at, a + 180, var);
        if (!e) continue;
        e->aggro = 5000;
        e->leash = 0;
        e->cooldown = frange(0.3f, 1.2f);   // (not all at once)
        e->body.walk_off_ledges = false;
        fx_spawn(FX_POOF, vadd(at, V(0, 0, 50)), C3(0.9f, 0.7f, 0.9f), 1.6f);
        made++;
    }
    return made;
}

static void wave(ambush_t *a)
{
    const char *w = a->waves;
    for (int i = 0; i < a->wave && w; i++) { w = strchr(w, '|'); if (w) w++; }
    if (!w) return;
    bool before[MAX_ENEMIES];
    for (int i = 0; i < MAX_ENEMIES; i++) before[i] = enemies[i].alive;
    ambush_spawn(w, a->c, a->r, vec_yaw(vsub(a->c, player.body.pos)));
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].alive && !before[i]) enemies[i].ambush = a - ambushes + 1;
    a->t = 0;
    sfx(SFX_PORTAL, 0.7f);
}

// ---------------------------------------------------------------- each frame

void arena_hold(body_t *b, vec3 c, float r)
{
    vec3 d = V(b->pos.x - c.x, b->pos.y - c.y, 0);
    float l = vlen(d), lim = r - b->radius;
    if (l <= lim || l > r + 500) return;
    vec3 n = vmul(d, 1 / l);
    b->pos.x = c.x + n.x * lim;
    b->pos.y = c.y + n.y * lim;
    float out = b->vel.x * n.x + b->vel.y * n.y;
    if (out > 0) { b->vel.x -= n.x * out; b->vel.y -= n.y * out; }
}

void arena_update(float dt)
{
    if (!playing()) return;
    for (int i = 0; i < MAX_AMBUSHES; i++) {
        ambush_t *a = &ambushes[i];
        if (!a->alive || !a->armed || a->state == 2) continue;
        float d = vdist2d(player.body.pos, a->c);
        if (a->state == 0) {
            if (player.down || riding() || current() || d > a->r * 0.72f || fabsf(player_feet().z - a->c.z) > 220) continue;
            a->state = 1;
            a->wave = 0;
            message("AMBUSH!", C3(1, 0.4f, 0.3f));
            sfx(SFX_ALARM, 0.6f);
            if (coop_driving() && !coop.down && vdist2d(buddies[coop.buddy].body.pos, a->c) > a->r) buddy_poof_to_sparky(&buddies[coop.buddy]);
            wave(a);
            continue;
        }
        // thrown out of it (a lost life): it'll be there to try again
        if (player.down || d > a->r + 500 || player_feet().z < a->c.z - 700) {
            if (player.down && game.down_timer > 0.3f) continue;
            for (int k = 0; k < MAX_ENEMIES; k++)
                if (enemies[k].alive && enemies[k].ambush == i + 1) enemies[k].alive = false;
            a->state = 0;
            continue;
        }
        arena_hold(&player.body, a->c, a->r);
        body_t *l = pawn_body(1);
        if (l) arena_hold(l, a->c, a->r);
        for (int k = 0; k < MAX_ENEMIES; k++)
            if (enemies[k].alive && !enemies[k].dead && enemies[k].ambush == i + 1) arena_hold(&enemies[k].body, a->c, a->r - 20);
        if (foes_of(i + 1) > 0) continue;
        a->t += dt;
        if (a->t < 1.3f) continue;
        if (++a->wave < a->waves_n) { wave(a); continue; }
        a->state = 2;
        message("AMBUSH BEATEN!", C3(0.5f, 1, 0.6f));
        sfx(SFX_OBJECTIVE, 1);
        spawn_pickup(PK_FISH, vadd(a->c, V(0, 0, 60)), true);
        on_ambush_beaten(a->id);
    }
}

void arena_draw_glow(void)
{
    ambush_t *a = current();
    if (!a) return;
    float T = game.real_time;
    const int N = 28;
    vec3 prev = vadd(a->c, V(a->r, 0, 0));
    for (int i = 1; i <= N; i++) {
        float ang = 2 * PI * i / N;
        vec3 p = vadd(a->c, V(cosf(ang) * a->r, sinf(ang) * a->r, 0));
        if (part2_visible(p, 300)) {
            float k = 0.5f + 0.3f * sinf(T * 5 + i);
            p2_glow_bar(vadd(prev, V(0, 0, 60)), vadd(p, V(0, 0, 60)), 4, C3(1, 0.35f, 0.3f), k);
            p2_glow_bar(vadd(prev, V(0, 0, 150)), vadd(p, V(0, 0, 150)), 4, C3(1, 0.35f, 0.3f), k * 0.7f);
            p2_glow_bar(p, vadd(p, V(0, 0, 190)), 5, C3(1, 0.5f, 0.3f), k);
        }
        prev = p;
    }
}

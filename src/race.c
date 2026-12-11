// Kart races: a track laid down from waypoints (road, kerbs, a chequered line, boost pads, item
// boxes), rival karts driven by the computer, laps and places. Sparky has to win.

#include "p2draw.h"

#define MAX_TRACK 48
#define MAX_RIVALS 5
#define MAX_PADS2 12
#define MAX_ITEMS 12

static vec3 tp[MAX_TRACK];
static float tw[MAX_TRACK];
static int tn;
static bool floating;
// A ground track stands this proud of the ground: a road flush with it would fight the ground
// for every pixel (the depth buffer can't tell two surfaces at one height apart)
#define ROAD_LIFT 8.0f
static float road_lift;

typedef struct {
    body_t body;
    kstate_t k;
    rig_t rig;
    col3 paint;
    int seg, lap, place;
    float t, progress, lane, skill, fire_cd, gone;
    bool finished;
} racer_t;

static racer_t rivals[MAX_RIVALS];
static int nrivals;
// the people in it: Sparky, and Leo when player 2's in a kart of his own
static struct { int seg, lap; float t, progress, off; bool finished; int place; } me[2];
static body_t *human(int i)
{
    if (i == 0) return &player.body;
    return leo_riding() && rides[1].kind == RIDE_KART ? &buddies[coop.buddy].body : NULL;
}
static int laps, finished_place, finish_count;
static float countdown, race_t_clock, last_beep;
static float ease;   // (each race lost, the rivals are a touch slower in the next)
static bool active, running;
static struct { vec3 p; float yaw; } boosts[MAX_PADS2];
static int nboosts;
static struct { vec3 p; float wait; } items[MAX_ITEMS];
static int nitems;
static rspq_block_t *m_chevron, *m_itembox;

bool race_active(void) { return active; }
bool race_running(void) { return running; }
float race_countdown(void) { return active && !running && countdown > 0 ? countdown : 0; }
int race_lap(int who) { return clampi(me[who].lap, 1, laps); }
int race_laps(void) { return laps; }
int race_place(int who) { return me[who].place; }
int race_finished_place(void) { return finished_place; }
float race_clock(void) { return race_t_clock; }

// ---------------------------------------------------------------- the track

void track_begin(void)
{
    tn = 0;
    nboosts = 0;
    nitems = 0;
}

void track_add(vec3 p, float width)
{
    if (tn >= MAX_TRACK) return;
    tp[tn] = p;
    tw[tn] = width;
    tn++;
}

void race_boost_pad(vec3 p, float yaw)
{
    if (nboosts < MAX_PADS2) boosts[nboosts++] = (typeof(boosts[0])){ p, yaw };
}

void race_item(vec3 p)
{
    if (nitems >= MAX_ITEMS) return;
    items[nitems++] = (typeof(items[0])){ p, 0 };
    spawn_pickup(PK_AMMO, vadd(p, V(0, 0, 60)), true);
}

static vec3 seg_dir(int i) { return vsub(tp[(i + 1) % tn], tp[i]); }

// The road's surface: one strip mitred at the bends. (The segments' slabs are rectangles that
// overlap on the inside of every bend; their tops, in one plane with their textures at different
// angles, fought for every pixel.) Ramps keep their own slopes: the strip lies on the flat stretches,
// its ends square where a ramp begins.
static bool seg_flat(int i) { return fabsf(tp[(i + 1) % tn].z - tp[i].z) < 5; }
static void road_surface(tex_id road)
{
    vec3 Lp[MAX_TRACK], Rp[MAX_TRACK];   // each waypoint's left and right, mitred
    for (int i = 0; i < tn; i++) {
        vec3 din = vsub(tp[i], tp[(i + tn - 1) % tn]), dout = seg_dir(i);
        din.z = dout.z = 0;
        din = vnorm(din);
        dout = vnorm(dout);
        vec3 nin = V(-din.y, din.x, 0), nout = V(-dout.y, dout.x, 0);
        vec3 m = vnorm(vadd(nin, nout));
        float half = tw[i] * 0.5f / maxf(vdot(m, nout), 0.5f);
        Lp[i] = vmad(tp[i], m, -half);
        Rp[i] = vmad(tp[i], m, half);
    }
    float along = 0;
    for (int i = 0; i < tn; i++) {
        int j = (i + 1) % tn;
        vec3 a = tp[i], b = tp[j], d = vsub(b, a);
        float len = vlen2d(d);
        if (!seg_flat(i)) { along += len; continue; }
        // square ends where a ramp meets it
        vec3 dn = vnorm(V(d.x, d.y, 0)), n = V(-dn.y, dn.x, 0);
        vec3 la = Lp[i], ra = Rp[i], lb = Lp[j], rb = Rp[j];
        if (!seg_flat((i + tn - 1) % tn)) { la = vmad(a, n, -tw[i] * 0.5f); ra = vmad(a, n, tw[i] * 0.5f); }
        if (!seg_flat(j)) { lb = vmad(b, n, -tw[j] * 0.5f); rb = vmad(b, n, tw[j] * 0.5f); }
        la.z = ra.z = a.z;
        lb.z = rb.z = b.z;
        int slices = maxi(1, (int)ceilf(len / 450));
        for (int k = 0; k < slices; k++) {
            float t0 = (float)k / slices, t1 = (float)(k + 1) / slices;
            vec3 l0 = vlerp(la, lb, t0), r0 = vlerp(ra, rb, t0), l1 = vlerp(la, lb, t1), r1 = vlerp(ra, rb, t1);
            // (texture: along the road, and across it from the middle line)
            float u0 = (along + len * t0) / 384, u1 = (along + len * t1) / 384;
            vec3 c0 = vlerp(a, b, t0), c1 = vlerp(a, b, t1);
            float vl0 = vdot(vsub(l0, c0), n) / 384, vr0 = vdot(vsub(r0, c0), n) / 384;
            float vl1 = vdot(vsub(l1, c1), n) / 384, vr1 = vdot(vsub(r1, c1), n) / 384;
            rmesh *m = w_deco(road, vlerp(c0, c1, 0.5f));
            rm_quad_uv(m, l0, r0, r1, l1, V(0, 0, 1), WHITE, u0, vl0 + 8, u0, vr0 + 8, u1, vr1 + 8, u1, vl1 + 8);
        }
        // where the mitre reaches past the slab's end (the outside of a bend), a wall under its edge
        float drop = floating ? 60 : a.z > 150 ? 40 : a.z + 1;
        for (int sd = -1; sd <= 1; sd += 2)
            for (int e = 0; e < 2; e++) {
                vec3 c = vmad(e ? b : a, n, sd * tw[e ? j : i] * 0.5f), q = sd < 0 ? (e ? lb : la) : (e ? rb : ra);
                float past = vdot(vsub(q, c), dn) * (e ? 1 : -1);
                if (past < 1) continue;
                float z = e ? b.z : a.z;
                vec3 wd = vsub(q, c), out = vnorm(V(wd.y, -wd.x, 0));
                if (vdot(out, n) * sd < 0) out = vmul(out, -1);
                rm_quad_uv(w_deco(road, q), V(c.x, c.y, z), V(q.x, q.y, z), V(q.x, q.y, z - drop), V(c.x, c.y, z - drop), out, WHITE,
                           0, 0, past / 384, 0, past / 384, drop / 384, 0, drop / 384);
            }
        along += len;
    }
}

void track_build(tex_id road, bool floats)
{
    floating = floats;
    float thick = floats ? 60 : 6;
    road_lift = floats ? 0 : ROAD_LIFT;
    for (int i = 0; i < tn; i++) tp[i].z += road_lift;
    col3 W = WHITE;
    for (int i = 0; i < tn; i++) {
        vec3 a = tp[i], b = tp[(i + 1) % tn], d = vsub(b, a);
        float len = vlen2d(d), yaw = vec_yaw(d), w = (tw[i] + tw[(i + 1) % tn]) * 0.5f;
        vec3 mid = vmul(vadd(a, b), 0.5f);
        // (on the ground, a raised stretch is a bridge: a deck, with room under it)
        bool high = !floats && a.z > 150;
        if (fabsf(b.z - a.z) < 5) {
            // (no top: road_surface draws it; and neighbours' undersides at different depths, so
            // they don't fight where they overlap)
            float bottom = floats ? a.z - thick - (i % 2) * 5 : high ? a.z - 40 - (i % 2) * 5 : minf(-2, a.z - thick);
            w_block(V(mid.x, mid.y, (a.z + bottom) * 0.5f), V(len * 0.5f, w * 0.5f, (a.z - bottom) * 0.5f), road, W, 384, yaw, true, 16);
        } else {
            vec3 lo = a.z < b.z ? a : b;
            float ryaw = a.z < b.z ? yaw : yaw + 180;
            w_ramp(V(mid.x, mid.y, lo.z), len * 0.5f, w * 0.5f, fabsf(b.z - a.z), road, ryaw, W);
            if (!floats && lo.z > 5) w_block(V(mid.x, mid.y, lo.z * 0.5f), V(len * 0.5f, w * 0.5f, lo.z * 0.5f), road, W, 384, yaw, true, 16);
            else if (floats) w_block(V(mid.x, mid.y, lo.z - thick * 0.5f - (i % 2) * 2.5f), V(len * 0.5f, w * 0.5f, thick * 0.5f + (i % 2) * 2.5f), road, W, 384, yaw, true, 16);
        }
        // the corner: a round slab joins the two (its top just under the road's; where a slope
        // meets it, under the slope too, or it would stand up through the climbing road)
        vec3 pa = tp[(i + tn - 1) % tn];
        float slope = maxf(fabsf(a.z - pa.z) / maxf(vdist2d(a, pa), 1), fabsf(b.z - a.z) / maxf(len, 1));
        float jt = a.z - 3 - slope * tw[i] * 0.5f;
        float jb = floats ? jt - thick : high ? jt - 40 : minf(-2, jt - thick);
        w_cyl(V(a.x, a.y, jb), tw[i] * 0.5f, jt - jb, 12, road, W, true, -1);
        // kerbs along both edges (decoration: they don't stop anything)
        vec3 R = yaw_vec(yaw + 90);
        float tz = maxf(a.z, b.z);
        if (fabsf(b.z - a.z) < 5)
            for (int s = -1; s <= 1; s += 2)
            {
                // (on the ground: from the ground up, 3 cm over the road; on a deck: 8 cm deep)
                // (neighbours overlap on the inside of a bend: their tops 3 cm apart)
                int alt = (tn % 2 && i == tn - 1) ? 2 : i % 2;
                float k0 = high || floats ? tz - 5 : -1, k1 = tz + 3 + alt * 3;
                w_block(vadd(vmad(mid, R, s * (w * 0.5f + 18)), V(0, 0, (k0 + k1) * 0.5f - mid.z)), V(len * 0.5f - tw[i] * 0.3f, 18, (k1 - k0) * 0.5f), T_CURB, W, 128, yaw, false, 0);
            }
    }
    road_surface(road);
    // the chequered line across waypoint 0, and a gantry over it
    vec3 d0 = seg_dir(0), R0 = yaw_vec(vec_yaw(d0) + 90);
    float yaw0 = vec_yaw(d0), w0 = tw[0];
    w_block(vadd(tp[0], V(0, 0, 0)), V(60, w0 * 0.5f - 4, 4), T_CHECKER, WHITE, 120, yaw0, false, 0);
    for (int s = -1; s <= 1; s += 2) w_block(vadd(vmad(tp[0], R0, s * (w0 * 0.5f + 60)), V(0, 0, 300 - road_lift)), V(30, 30, 300), T_CHROME, WHITE, 256, yaw0, true, 0);
    w_block(vadd(tp[0], V(0, 0, 640)), V(35, w0 * 0.5f + 90, 40), T_CHECKER, WHITE, 120, yaw0, false, 0);
    for (int i = 0; i < 4; i++) rm_box_rot(w_glow(tp[0]), vadd(vmad(tp[0], R0, (i - 1.5f) * w0 * 0.25f), V(0, 0, 590)), V(10, 30, 10), 0, yaw0, 0, i % 2 ? C3(1, 0.2f, 0.2f) : C3(0.2f, 1, 0.3f));
}

// how far p is off the road: 0 on it, 1 well off it
static float seg_dist2d(vec3 p, int i, float *t)
{
    vec3 a = tp[i], d = seg_dir(i);
    float l2 = d.x * d.x + d.y * d.y;
    float k = l2 > 0 ? ((p.x - a.x) * d.x + (p.y - a.y) * d.y) / l2 : 0;
    if (t) *t = k;
    k = clampf(k, 0, 1);
    return vdist2d(p, vmad(a, d, k));
}

float track_offroad(vec3 p)
{
    if (!active || floating || tn < 2) return 0;
    float best = 1e9f;
    int bi = 0;
    for (int i = 0; i < tn; i++) {
        float d = seg_dist2d(p, i, NULL);
        if (d < best) { best = d; bi = i; }
    }
    return clampf((best - tw[bi] * 0.5f - 20) / 200, 0, 1);
}

static int nearest_seg(vec3 p)
{
    float best = 1e9f;
    int bi = 0;
    for (int i = 0; i < tn; i++) {
        float t, d = seg_dist2d(p, i, &t);
        d += fabsf(p.z - lerpf(tp[i].z, tp[(i + 1) % tn].z, clampf(t, 0, 1))) * 2;
        if (d < best) { best = d; bi = i; }
    }
    return bi;
}

void track_respawn(vec3 p, vec3 *at, float *yaw)
{
    // (Sparky: the stretch he was on, not one that happens to pass under it)
    int i = nearest_seg(p);
    for (int h = 0; h < 2; h++)
        if (human(h) && running && vdist2d(p, human(h)->pos) < 1) i = me[h].seg;
    float t;
    seg_dist2d(p, i, &t);
    t = clampf(t, 0.05f, 0.95f);
    vec3 a = tp[i], d = seg_dir(i);
    *at = vadd(vmad(a, d, t), V(0, 0, 80));
    *yaw = vec_yaw(d);
}

// ---------------------------------------------------------------- racers

void race_setup(int nlaps, int n, const creature_t *riders, const int *variants, const col3 *paints, float skill)
{
    if (!m_chevron) {
        rmesh *g = p2_mesh(true);
        for (int k = 0; k < 3; k++) {
            float x = -60 + k * 55;
            rm_box_rot(g, V(x, 30, 2), V(28, 6, 1), 0, -40, 0, WHITE);
            rm_box_rot(g, V(x, -30, 2), V(28, 6, 1), 0, 40, 0, WHITE);
        }
        m_chevron = p2_block(g);
        g = p2_mesh(true);
        rm_box(g, V(0, 0, 0), V(30, 30, 30), WHITE, 0);
        rm_diamond(g, V(0, 0, 0), 18, WHITE, 1.4f);
        m_itembox = p2_block(g);
    }
    active = true;
    ease = 0;
    laps = nlaps;
    nrivals = mini(n, MAX_RIVALS);
    for (int i = 0; i < nrivals; i++) {
        racer_t *r = &rivals[i];
        *r = (racer_t){ .paint = paints[i], .skill = skill + (i % 3) * 0.025f, .lane = (i % 2 ? 1 : -1) * (0.15f + 0.12f * (i / 2)) };
        body_init(&r->body, V(0, 0, 0), 62, 45);
        r->body.max_speed = 1e5f;
        r->body.max_accel = r->body.braking = r->body.friction = r->body.air_control = 0;
        r->body.orient_to_move = false;
        r->body.step = 34;
        r->body.gravity = theme.gravity;
        rig_build(&r->rig, riders[i], variants ? variants[i] : i);
        r->rig.base_z = -r->rig.height * 0.4f;
    }
}

void race_clear(void)
{
    active = running = false;
    nrivals = 0;
    tn = 0;
    nboosts = nitems = 0;
    finished_place = 0;
}

void race_ease(void) { ease = minf(ease + 0.025f, 0.1f); }

void race_begin(void)
{
    // the grid: behind the line, two by two
    vec3 d = vnorm2d(seg_dir(tn - 1)), R = yaw_vec(vec_yaw(d) + 90);
    float yaw = vec_yaw(d);
    vec3 line = tp[0];
    for (int i = 0; i <= nrivals; i++) {
        int row = i / 2, col = i % 2;
        vec3 at = vadd(vmad(vmad(line, d, -350 - row * 320.f), R, (col ? 1 : -1) * tw[0] * 0.22f), V(0, 0, 70));
        if (i == nrivals) {
            player_place(at, yaw);
            player_set_checkpoint(at, yaw);
            ride_placed(0);
        } else {
            racer_t *r = &rivals[i];
            body_teleport(&r->body, at);
            r->body.yaw = yaw;
            r->k = (kstate_t){ 0 };
            r->seg = tn - 1;
            r->lap = 0;
            r->finished = false;
            r->gone = 0;
        }
    }
    for (int h = 0; h < 2; h++) me[h] = (typeof(me[0])){ .seg = tn - 1 };
    running = false;
    race_join();
    cams[1].live = false;
    finished_place = 0;
    finish_count = 0;
    countdown = 3.6f;
    last_beep = 4;
    race_t_clock = 0;
    running = false;
    cams[0].yaw = cams[0].yaw_target = yaw;
}

// along the track: segment, lap, how far along it
static void advance(vec3 p, int *seg, int *lap, float *t, float *progress)
{
    for (int k = 0; k < 3; k++) {
        float tt;
        seg_dist2d(p, *seg, &tt);
        int next = (*seg + 1) % tn, prev = (*seg + tn - 1) % tn;
        if (tt > 1) {
            *seg = next;
            if (next == 0) (*lap)++;
        } else if (tt < 0) {
            // (backwards: only if it really is nearer the one before)
            float tp2;
            if (seg_dist2d(p, prev, &tp2) < seg_dist2d(p, *seg, NULL) - 50) {
                if (*seg == 0) (*lap)--;
                *seg = prev;
            } else break;
        } else {
            *t = tt;
            break;
        }
    }
    *progress = *lap * tn + *seg + clampf(*t, 0, 1);
}

// a point dist further along the track from segment s at t (shifted sideways by lane)
static vec3 ahead_point(int s, float t, float dist, float lane)
{
    for (int k = 0; k < tn; k++) {
        vec3 d = seg_dir(s);
        float len = vlen2d(d), left = len * (1 - t);
        if (dist <= left) {
            vec3 p = vmad(tp[s], d, t + dist / len);
            return vmad(p, yaw_vec(vec_yaw(d) + 90), lane * tw[s] * 0.5f);
        }
        dist -= left;
        s = (s + 1) % tn;
        t = 0;
    }
    return tp[s];
}

#if defined(DEV_AUTO) || defined(DEV_COOP) || defined(DEV_SIM)
// dev: where the computer drives Sparky (round the track)
vec3 race_autopilot_target(int who) { return ahead_point(me[who].seg, clampf(me[who].t, 0, 1), 450 + fabsf(rides[who].k.speed) * 0.25f, who * 0.25f); }
#endif

static void place_all(void)
{
    // finished first (in the order they finished), then whoever's furthest along
    float mine[2];
    for (int h = 0; h < 2; h++) mine[h] = !human(h) ? -1e6f : me[h].finished ? 1e6f - me[h].place : me[h].progress;
    for (int h = 0; h < 2; h++) {
        if (me[h].finished) continue;
        me[h].place = 1 + (mine[!h] > mine[h]);
        for (int i = 0; i < nrivals; i++) {
            racer_t *r = &rivals[i];
            float theirs = r->finished ? 1e6f - r->place : r->progress;
            if (theirs > mine[h]) me[h].place++;
        }
    }
}

// the one of them that's doing best
static int leader(void) { return human(1) && me[1].progress > me[0].progress; }

// Leo's kart: on the grid beside Sparky's, or (joining in later) with him on the track
void race_join(void)
{
    body_t *b = human(1);
    if (!b) return;
    if (!running) {
        body_teleport(b, vadd(vmad(player.body.pos, yaw_vec(player.body.yaw + 90), tw[0] * 0.44f), V(0, 0, 10)));
        b->yaw = player.body.yaw;
        me[1] = (typeof(me[0])){ .seg = tn - 1 };
        ride_placed(1);
    } else {
        me[1] = me[0];
        race_fell(1);
    }
}

void race_fell(int who)
{
    body_t *b = human(who);
    if (!b) return;
    vec3 at;
    float yaw;
    track_respawn(b->pos, &at, &yaw);
    fx_spawn(FX_POOF, at, C3(0.8f, 0.8f, 1), 1.5f);
    if (who == 0) {
        player_place(at, yaw);
        player.invuln = 1;
    } else {
        body_teleport(b, at);
        b->yaw = yaw;
        ride_placed(1);
        camera_place(1, at, yaw);
        coop.invuln = 1;
    }
    sfx(SFX_POOF, 1);
    message("BACK ON TRACK", C3(0.5f, 0.9f, 1));
}

static void rival_update(racer_t *r, float dt)
{
    body_t *b = &r->body;
    drive_t in = { 0 };
    if (running || r->finished) {
        vec3 target = ahead_point(r->seg, clampf(r->t, 0, 1), 450 + fabsf(r->k.speed) * 0.25f, r->lane);
        float want = vec_yaw(vsub(target, b->pos));
        float dy = delta_angle(b->yaw, want);
        in.steer = clampf(dy / 25, -1, 1);
        in.gas = r->finished ? 0.4f : 1;
        if (fabsf(dy) > 55 && r->k.speed > 900) { in.gas = 0; in.brake = 0.5f; }
        // a pinch of rubber band: the leaders ease off, the stragglers find a little more
        float gap = me[leader()].progress - r->progress;
        ktune_t t = tune_kart;
        t.max_speed *= (r->skill - ease) * clampf(1 + gap * 0.05f, 0.94f, 1.14f);
        kart_drive(b, &r->k, in, &t, track_offroad(b->pos), dt);
        // now and then a shot at Sparky, if he's just ahead
        r->fire_cd -= dt;
        body_t *mark = human(1) && frand() < 0.5f ? human(1) : &player.body;
        vec3 to = vsub(mark->pos, b->pos);
        if (running && r->fire_cd <= 0 && vlen(to) < 1600 && vlen(to) > 300 && vdot(vnorm(to), yaw_vec(b->yaw)) > 0.94f) {
            r->fire_cd = frange(6, 10) / maxf(r->skill, 0.5f);
            // (one of them at a time, and they're not crack shots)
            for (int k = 0; k < nrivals; k++) rivals[k].fire_cd = maxf(rivals[k].fire_cd, 3);
            vec3 from = vadd(vmad(b->pos, yaw_vec(b->yaw), 90), V(0, 0, 40));
            vec3 aim = vadd(mark->pos, vmul(yaw_vec(b->yaw + 90), frange(-260, 260)));
            shot_fire(SHOT_ELASER, from, vnorm(vsub(aim, from)), maxf(0, r->k.speed));
            sfx_at(SFX_ZAP, from, 0.6f);
        }
    } else {
        kart_drive(b, &r->k, in, &tune_kart, 0, dt);
    }
    // fell off: back on the track
    if (b->pos.z < theme.kill_z || (floating && b->pos.z < tp[r->seg].z - 500)) {
        vec3 at;
        float yaw;
        track_respawn(tp[r->seg], &at, &yaw);
        body_teleport(b, at);
        b->yaw = yaw;
        r->k = (kstate_t){ 0 };
    }
    float t = r->t;
    advance(b->pos, &r->seg, &r->lap, &t, &r->progress);
    r->t = t;
    if (!r->finished && r->lap > laps) {
        r->finished = true;
        r->place = ++finish_count;
    }
    pose_t p = { .crouch = 0.5f };
    rig_animate(&r->rig, dt, &p);
}

void race_bump_player(void)
{
    if (human(1)) body_separate(&player.body, human(1), true, true);
    for (int i = 0; i < nrivals; i++) {
        for (int h = 0; h < 2; h++)
            if (human(h)) body_separate(human(h), &rivals[i].body, true, true);
        for (int k = i + 1; k < nrivals; k++) body_separate(&rivals[i].body, &rivals[k].body, true, true);
    }
}

void race_update(float dt)
{
    if (!active) return;
    if (!playing()) return;
    if (!running && countdown > 0) {
        countdown -= dt;
        int n = (int)ceilf(countdown - 0.6f);
        if (n < last_beep && n >= 1 && n <= 3) { sfx(SFX_BEEP, 1); last_beep = n; }
        if (countdown <= 0.6f) {
            running = true;
            sfx(SFX_GO, 1);
            message("GO!", C3(0.4f, 1, 0.4f));
        }
    }
    if (running && !finished_place) race_t_clock += dt;
    for (int i = 0; i < nrivals; i++) rival_update(&rivals[i], dt);
    race_bump_player();
    // where each of them is on the track. It takes only one of them to win it (and once one of them's
    // over the line, it's settled)
    for (int h = 0; h < 2; h++) {
        body_t *b = human(h);
        if (!b) continue;
        int lap0 = me[h].lap;
        float t = me[h].t;
        advance(b->pos, &me[h].seg, &me[h].lap, &t, &me[h].progress);
        me[h].t = t;
        if (running && me[h].lap > lap0 && !me[h].finished) {
            bool first = !human(1) || me[h].lap > me[!h].lap;   // (say so once)
            if (me[h].lap > laps) {
                me[h].finished = true;
                me[h].place = ++finish_count;
                if (!finished_place) finished_place = me[h].place;
                sfx(SFX_CHAPTERCOMPLETE, 0.8f);
            } else if (me[h].lap == laps && first) {
                message("FINAL LAP!", C3(1, 0.85f, 0.3f));
                sfx(SFX_OBJECTIVE, 1);
            } else if (me[h].lap > 1 && first) {
                message(fmt("LAP %d / %d", me[h].lap, laps), C3(1, 0.85f, 0.3f));
                sfx(SFX_CHECKPOINT, 0.8f);
            }
        }
        // off the side of a bridge: lifted back onto it (it's a long drive round otherwise)
        float road = lerpf(tp[me[h].seg].z, tp[(me[h].seg + 1) % tn].z, clampf(me[h].t, 0, 1));
        me[h].off = !floating && running && !b->falling && road - body_feet(b) > 120 ? me[h].off + dt : 0;
        if (me[h].off > 1.5f) { me[h].off = 0; race_fell(h); }
    }
    place_all();
    // boost pads and item boxes
    for (int i = 0; i < nboosts; i++) {
        for (int h = 0; h < 2; h++) {
            body_t *b = human(h);
            if (!b || vdist2d(b->pos, boosts[i].p) > 130 || b->falling || fabsf(body_feet(b) - boosts[i].p.z) > 40) continue;
            if (rides[h].k.boost < 0.5f) { sfx_at(SFX_BOOST, b->pos, 1); input_rumble_port(h, 0.1f); }
            rides[h].k.boost = 1.3f;
        }
        for (int k = 0; k < nrivals; k++)
            if (vdist2d(rivals[k].body.pos, boosts[i].p) < 130 && !rivals[k].body.falling) rivals[k].k.boost = 1.3f;
    }
    for (int i = 0; i < nitems; i++) {
        bool there = false;
        for (int k = 0; k < MAX_PICKUPS; k++)
            if (pickups[k].alive && pickups[k].type == PK_AMMO && vdist2d(pickups[k].home, items[i].p) < 10) there = true;
        if (there) continue;
        items[i].wait += dt;
        if (items[i].wait > 6) {
            items[i].wait = 0;
            spawn_pickup(PK_AMMO, vadd(items[i].p, V(0, 0, 60)), true);
        }
    }
}

bool race_shot(vec3 a, vec3 b)
{
    for (int i = 0; i < nrivals; i++) {
        racer_t *r = &rivals[i];
        if (seg_dist(r->body.pos, a, b) < r->body.radius + 25) {
            kart_spin(&r->k, 1.4f);
            sfx_at(SFX_HISS, r->body.pos, 0.8f);
            fx_spawn(FX_STARS, vadd(r->body.pos, V(0, 0, 80)), C3(1, 0.9f, 0.3f), 1.5f);
            return true;
        }
    }
    return false;
}

bool race_target(vec3 from, vec3 dir, float cone, float range, vec3 *out)
{
    float best = 1e9f, cosc = cosf(DEG2RAD(cone));
    bool found = false;
    for (int i = 0; i < nrivals; i++) {
        vec3 d = vsub(rivals[i].body.pos, from);
        float dist = vlen(d);
        if (dist > range || dist < 1 || vdot(d, dir) / dist < cosc) continue;
        if (dist < best) { best = dist; *out = rivals[i].body.pos; found = true; }
    }
    return found;
}

void race_draw(void)
{
    if (!active) return;
    for (int i = 0; i < nrivals; i++) {
        racer_t *r = &rivals[i];
        if (!part2_visible(r->body.pos, 150)) continue;
        kart_draw(V(r->body.pos.x, r->body.pos.y, body_feet(&r->body)), r->body.yaw, &r->k, r->paint, &r->rig, 1);
    }
    // boost pads, item boxes
    float T = game.real_time;
    for (int i = 0; i < nboosts; i++)
        if (part2_visible(boosts[i].p, 150)) p2_glow(m_chevron, xf_rot(vadd(boosts[i].p, V(0, 0, road_lift + 4)), 0, boosts[i].yaw, 0), C3(1, 0.55f + 0.3f * sinf(T * 8 + i), 0.15f), 1);
    (void)m_itembox;
}

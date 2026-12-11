// Part two's scripts (chapters 11-24): the races, the rescues against the clock, the junk
// moon's arena, the harbour's cannons, the flights, the armada, the Professor's station, the
// Mega Sniffer, and the Null. The worlds are in levels2.c.

#include "game.h"

#define LN(a) (int)(sizeof(a) / sizeof(a[0]))
static const col3 Gold = { 1, 0.85f, 0.3f }, Cyan = { 0.5f, 0.9f, 1 }, Red = { 1, 0.4f, 0.3f };

static void set_boss(enemy_t *e, const char *name)
{
    game.boss = e ? (int)(e - enemies) : -1;
    strncpy(game.boss_name, name, sizeof game.boss_name - 1);
}

void part2_reset(void)
{
    game.p2_phase = game.p2_count = game.p2_count2 = game.p2_goal = 0;
    game.p2_timer = -1;
    game.p2_t = 0;
    game.p2_flag = false;
}

// ---------------------------------------------------------------- shared

// Out of time (or the like): one of the nine lives, and a little more time to try again
void lose_life(const char *why, float more_time)
{
    if (player.down) return;
    message(why, Red);
    player.health = 0;
    player.down = true;
    player.down_time = 0;
    sfx(SFX_DEATH, 1);
    on_player_down();
    if (more_time > 0) game.p2_timer = more_time;
}

// Meteors falling round whoever's about (every so often)
static void meteor_storm(float dt, float every)
{
    game.p2_t -= dt;
    if (game.p2_t > 0) return;
    game.p2_t = frange(every * 0.6f, every * 1.4f);
    body_t *who = pawn_any();
    vec3 aim = vadd(vmad(who->pos, who->vel, 1.6f), V(frange(-500, 500), frange(-500, 500), 0));
    float z;
    if (w_floor(aim, 1, aim.z - 1500, aim.z + 600, &z) >= 0) spawn_hazard(HZ_METEOR, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
}

static int alive_of(enemy_kind t)
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) n += enemies[i].alive && !enemies[i].dead && enemies[i].type == t;
    return n;
}

// a citizen (or colonist) by their beacon: id "C1".. -> npc and goal
static void rescue_npc(const char *id)
{
    int i = find_npc(id);
    if (i < 0) return;
    fx_spawn(FX_BURST, npcs[i].pos, C3(0.4f, 1, 0.8f), 2);
    sfx_at(SFX_PORTAL, npcs[i].pos, 1);
    npcs[i].alive = false;
    shape_t *s = w_dynamic(npcs[i].shape);
    if (s) s->flags |= SF_OFF;
}

// ---------------------------------------------------------------- the races (11, 17, 21)

static void race_won(void) { chapter_won(); }

static void race_tick(float dt)
{
    int place = race_finished_place();
    if (!place) return;
    game.p2_t += dt;
    if (place == 1) {
        if (game.p2_flag) return;
        game.p2_flag = true;
        sound_engine(0, 1);
        if (game.chapter == 11) {
            static const line_t l[] = {
                { WHO_CROWD, "AND THE WINNER OF THE PURRSIA GRAND PRIX... A NEWCOMER! A CAT FROM NOWHERE! AND A MAN IN A SIDECAR!" },
                { WHO_LEO, "We won! Sparky, we WON! I threw soup at people!" },
            };
            converse(l, LN(l), race_won);
        } else if (game.chapter == 17) {
            static const line_t l[] = {
                { WHO_CROWD, "THE COMET CUP GOES TO... SPARKY! FOR THE SECOND TIME THIS SEASON!" },
                { WHO_RACER, "Twice! TWICE! I'm getting a bigger engine." },
            };
            converse(l, LN(l), race_won);
        } else {
            static const line_t l[] = {
                { WHO_PROFESSOR, "The stabilizer is charged! Sparky, it's glowing like a star!" },
                { WHO_SPARKY, "Then let's go and give the singularity a piece of one." },
            };
            converse(l, LN(l), race_won);
        }
        return;
    }
    // anything but first: round again
    if (!game.p2_flag) {
        game.p2_flag = true;
        message(fmt("FINISHED %d%s - ONLY A WIN WILL DO!", place, place == 2 ? "ND" : place == 3 ? "RD" : "TH"), Red);
        radio(WHO_LEO, "So close! Let's go again, Sparky. I'll throw the soup harder.");
        game.p2_t = 0;
    } else if (game.p2_t > 3.5f) {
        game.p2_flag = false;
        race_ease();
        race_begin();
    }
}

// ---------------------------------------------------------------- beginnings

static void start_timer_12(void) { game.p2_timer = 600; message("RESCUE THE COLONISTS!", Gold); }
#define JUNK_ALL 20
static void start_timer_13(void) { game.p2_timer = 210; message("CRUSH 20 JUNKERS!", Gold); }
static void start_timer_15(void) { game.p2_timer = 20; message("FLY THROUGH THE RINGS!", Gold); }
static void start_timer_18(void) { game.p2_goal = 12; game.p2_timer = 420; message("BRING THE CITIZENS TO THE EVAC ROCKET!", Gold); }
static void start_timer_23(void) { game.p2_timer = 22; message("FOLLOW THE RINGS DOWN!", Gold); }

static void ch19_wave(int n)
{
    game.p2_phase = n;
    vec3 P = player.body.pos, F = yaw_vec(player.body.yaw);
    int count = n == 1 ? 5 : n == 2 ? 7 : 4;
    for (int i = 0; i < count; i++)
        spawn_flyer(FLY_FIGHTER, vadd(vmad(P, F, 4500 + i * 400.f), V(frange(-2500, 2500), frange(-2500, 2500), frange(-800, 800))));
    if (n == 3) {
        spawn_flyer(FLY_FLAGSHIP, vadd(vmad(P, F, 6000), V(0, 0, 800)));
        radio(WHO_CAPTAIN, "Arrr-ROOO! The flagship herself! Ye'll not get past THIS, cat!");
    } else {
        message(n == 1 ? "FIGHTERS INCOMING!" : "MORE FIGHTERS!", Red);
    }
}
static void ch19_go(void) { ch19_wave(1); }

// the Mega Sniffer's shield generators: while they stand, nothing hurts it
static void mech_shield(int n)
{
    enemy_t *b = game.boss >= 0 ? &enemies[game.boss] : NULL;
    if (b) b->shielded = true;
    for (int i = 0; i < n; i++) {
        vec3 at = vmul(yaw_vec(i * 360.f / n + (n == 2 ? 0 : 45)), 3700);
        enemy_t *t = spawn_enemy(EN_TURRET, at, 0, 0);
        if (t) { t->max_hp = t->hp = 4; fx_spawn(FX_BURST, t->body.pos, C3(0.5f, 0.7f, 1), 3); }
    }
    sfx(SFX_FORCEFIELD, 1);
    message("SMASH THE SHIELD GENERATORS!", Cyan);
}

static void mech_in(void)
{
    enemy_t *b = spawn_enemy(EN_MECH, V(0, 2500, 0), -90, 0);
    set_boss(b, "MEGA SNIFFER");
    if (b) fx_spawn(FX_BURST, b->body.pos, C3(1, 0.6f, 0.2f), 5);
    shake_all(14);
    mech_shield(3);
}

static void null_in(void)
{
    enemy_t *b = spawn_enemy(EN_NULL, V(0, 900, 0), -90, 0);
    set_boss(b, "THE NULL");
    if (b) {
        b->shielded = true;
        fx_spawn(FX_BURST, b->body.pos, C3(0.7f, 0.3f, 1), 6);
    }
    sfx(SFX_PORTAL, 1);
    message("SHOOT THE ORBS: THEY SHIELD IT!", C3(0.8f, 0.6f, 1));
}

static void ch13_crusher_in(void)
{
    enemy_t *b = spawn_enemy(EN_CRUSHER, V(0, 2600, 0), -90, 0);
    set_boss(b, "THE CRUSHER");
    if (b) fx_spawn(FX_POOF, b->body.pos, C3(0.8f, 0.6f, 0.4f), 5);
    shake_all(12);
    music_play(MUS_WHISKERTRON);
}

#define DEFEND_WAVES 4
#define PARTS_ALL 6
static void prime_in(void)
{
    enemy_t *b = spawn_enemy(EN_CRUSHER, V(0, -650, 0), 90, 0);
    set_boss(b, "GUARD UNIT PRIME");
    if (b) { b->rig.scale = 2.6f; b->rig.tint = C3(0.75f, 0.7f, 1.2f); fx_spawn(FX_BURST, b->body.pos, C3(0.8f, 0.6f, 1), 5); }
    spawn_pickup(PK_AMMO, V(-700, 700, 60), true);
    spawn_pickup(PK_AMMO, V(700, 700, 60), true);
    shake_all(14);
    music_play(MUS_WHISKERTRON);
}
static void ch20_defend(int wave)
{
    if (wave == DEFEND_WAVES) {
        static const line_t l[] = {
            { WHO_PROFESSOR, "That's no guard unit. That's GUARD UNIT PRIME. I built him to lift the station." },
            { WHO_LEO, "You built him to lift the WHAT?" },
        };
        converse(l, LN(l), prime_in);
        return;
    }
    static const char *waves[DEFEND_WAVES - 1] = { "rrrr", "rhrhr", "ooRr" };
    ambush_spawn(waves[wave - 1], V(0, 0, 0), 1250, wave * 60);
    spawn_pickup(PK_AMMO, V(frange(-500, 500), -500, 60), true);
    spawn_pickup(PK_AMMO, V(frange(-500, 500), 100, 60), true);
    message(wave == 1 ? "DEFEND THE PROFESSOR!" : fmt("MORE OF THEM! (%d / %d)", wave, DEFEND_WAVES), Red);
}

void part2_begin(void)
{
#ifdef DEV_KEYS
    // dev: straight to the boss (or the last part)
    switch (game.chapter) {
    case 13: game.p2_phase = 1; ch13_crusher_in(); return;
    case 19: game.p2_phase = 3; ch19_wave(3); return;
    case 20: game.p2_phase = 2; game.p2_count = PARTS_ALL; memset(enemies, 0, sizeof enemies); return;
    case 24:
        null_in();
        for (int i = 0; i < MAX_ENEMIES; i++)
            if (enemies[i].alive && enemies[i].type == EN_ORB) enemy_take_hit(&enemies[i], 99, enemies[i].body.pos, false);
        return;
    }
#endif
    switch (game.chapter) {
    case 11: {
        static const line_t l[] = {
            { WHO_CROWD, "WELCOME TO THE PURRSIA GRAND PRIX! FIVE LAPS! FIRST PRIZE: ONE QUANTUM DRIVE CORE!" },
            { WHO_RACER, "Turbo Tabby's the name, and nobody beats me on Purrsia. Nice sidecar. Is the man in it for luck?" },
            { WHO_LEO, "I'm for soup. I've got six cans." },
            { WHO_SPARKY, "A: gas. B: brake. And the boxes on the track hold rockets, Leo: Z fires them." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 12: {
        static const line_t l[] = {
            { WHO_COMMANDER, "Kibble Colony, the shuttle's on its pad north of the hub. Get the colonists to their beacons, they'll be beamed aboard." },
            { WHO_COLONIST, "Help! Anyone! The rocks keep falling!" },
            { WHO_SPARKY, "Leo, watch the sky. Where you see a burning ring on the ground, don't stand in it." },
        };
        converse(l, LN(l), start_timer_12);
        break;
    }
    case 13: {
        static const line_t l[] = {
            { WHO_CRUSHER, "CHALLENGER. CRUSH TWENTY OF MY JUNKERS BEFORE THE CLOCK RUNS OUT, AND YOU MAY FACE ME." },
            { WHO_LEO, "Crush them? With the truck? On purpose?" },
            { WHO_SPARKY, "Full speed, Leo. Over them, through them. And mind his robots." },
        };
        converse(l, LN(l), start_timer_13);
        break;
    }
    case 14: {
        static const line_t l[] = {
            { WHO_CAPTAIN, "Cannons, lads! Nine of 'em, round the harbour and up on the roofs, and three more guarding me flagship's engines! Nobody steals from Crotch Sniffer!" },
            { WHO_SPARKY, "The arms locker's at the west end of the quay. Bazooka first, Leo. Then the cannons. Then his engines." },
            { WHO_LEO, "I've always wanted to say this... LOCK AND LOAD. Is that right?" },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 15: {
        static const line_t l[] = {
            { WHO_SPARKY, "Stick to fly, A to boost, B for the lasers. Each ring buys us a few more seconds of scanner lock." },
            { WHO_LEO, "And Z? What does Z do?" },
            { WHO_SPARKY, "Missiles. If you find any." },
        };
        converse(l, LN(l), start_timer_15);
        break;
    }
    case 16: {
        static const line_t l[] = {
            { WHO_SPARKY, "Five cores, five ways: west, east, the two wrecks to the south, and north. North is closest to the singularity. Its pull will drag at us there." },
            { WHO_LEO, "And Fluffernutter?" },
            { WHO_FLUFF, "*chirp!* (he looks brave)" },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 17: {
        static const line_t l[] = {
            { WHO_CROWD, "THE COMET CUP! FOUR LAPS ON THE ICE! WATCH THE BRIDGE, RACERS, IT'S A LONG WAY DOWN!" },
            { WHO_MEATBALL, "No hard feelings, Sparky. But I am going to win." },
            { WHO_SPARKY, "Brake early on the ice, Leo. Gently does it." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 18: {
        static const line_t l[] = {
            { WHO_COMMANDER, "Twelve citizens out there, Sparky. Three fit in the back of that truck. Drive to their beacons, bring them here to the rocket." },
            { WHO_LEO, "Everybody in! Mind your heads! There's a can of soup each!" },
        };
        converse(l, LN(l), start_timer_18);
        break;
    }
    case 19: {
        static const line_t l[] = {
            { WHO_CAPTAIN, "Fighters! Bring me that rocket! And bring me the cat inside it!" },
            { WHO_SPARKY, "B for the lasers, Leo's on the turret. Z for missiles: grab the crates floating about." },
        };
        converse(l, LN(l), ch19_go);
        break;
    }
    case 20: {
        static const line_t l[] = {
            { WHO_PROFESSOR, "Six parts. North, south, east and west; one more past the north room, over the hole in the floor; and one past the west. My poor robots guard them all." },
            { WHO_SPARKY, "Bazooka first. Then the parts. Then we bring them back here." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 21: {
        static const line_t l[] = {
            { WHO_CROWD, "THE SINGULARITY SPEEDWAY! THE FIRST RACE IN A HUNDRED YEARS! FOUR LAPS ROUND A NEUTRON STAR!" },
            { WHO_CAPTAIN, "First one to fall off gets laughed at forever! ARRR-ROOO!" },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 22: {
        static const line_t l[] = {
            { WHO_CAPTAIN, "Forty tons, cat! Forty tons of pirate! Come and get squished!" },
            { WHO_SPARKY, "He's shielded, Leo: those generators round the edge. Ram them, or rocket them. Then ram HIM." },
        };
        converse(l, LN(l), mech_in);
        break;
    }
    case 23: {
        static const line_t l[] = {
            { WHO_PROFESSOR, "The pull will drag you toward the centre. Fight it. Stay on the rings, or the gravity will tear the rocket apart." },
            { WHO_LEO, "Okay. Okay. Okay okay okay." },
        };
        converse(l, LN(l), start_timer_23);
        break;
    }
    case 24: {
        static const line_t l[] = {
            { WHO_SPARKY, "It's at the end of this, whatever it is. Mind where you step, Leo. It's all coming apart." },
            { WHO_LEO, "The steps are coming apart, or everything's coming apart?" },
            { WHO_SPARKY, "Yes." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    }
}

// ---------------------------------------------------------------- ticking

static void ch12_shuttle_on(void)
{
    activate_goal("Shuttle");
    radio(WHO_COMMANDER, "Pad's clear! Get aboard!");
}


static void ch20_defend_1(void)
{
    game.p2_phase = 2;
    // (whatever's still standing about in the other rooms: never mind it)
    for (int i = 0; i < MAX_ENEMIES; i++) enemies[i].alive = false;
}

// a rescue beacon left off for now: back on once the truck's driven away
static void rearm_goals(void)
{
    for (int i = 0; i < MAX_GOALS; i++) {
        goal_t *g = &goals[i];
        if (!g->alive || g->active) continue;
        bool citizen = g->id[0] == 'C' && find_npc(g->id) >= 0;
        bool evac = !strcmp(g->id, "Evac");
        if ((citizen || evac) && vdist2d(player.body.pos, g->pos) > g->radius + 250) g->active = true;
    }
}

static void ammo_crates(float dt, int want, float every)
{
    int n = 0;
    for (int i = 0; i < MAX_PICKUPS; i++) n += pickups[i].alive && pickups[i].type == PK_AMMO;
    if (n >= want) return;
    game.p2_t -= dt;
    if (game.p2_t > 0) return;
    game.p2_t = every;
    float a = frange(0, 360), r = frange(1200, 2600);
    vec3 p = vadd(vmul(yaw_vec(a), r), V(0, 0, 400));
    float z;
    if (w_floor(p, 10, -500, 1000, &z) >= 0) {
        pickup_t *pk = spawn_pickup(PK_AMMO, V(p.x, p.y, z + 60), true);
        if (pk) fx_spawn(FX_BURST, pk->pos, C3(1, 0.85f, 0.3f), 1);
    }
}

void part2_tick(float dt)
{
    if (!playing()) return;
    // the clock
    if (game.p2_timer > 0 && !rings_locked()) {
        game.p2_timer -= dt;
        if (game.p2_timer <= 0) {
            game.p2_timer = 0;
            switch (game.chapter) {
            case 12: lose_life("OUT OF TIME!", 120); break;
            case 14: lose_life("THE HARBOUR BLEW UP!", 50); break;
            case 24: lose_life("TOO SLOW!", 75); break;
            case 13: lose_life("OUT OF TIME!", 120); break;
            case 15: lose_life("SCANNER LOCK LOST!", 22); break;
            case 18: lose_life("OUT OF TIME!", 150); break;
            case 23: lose_life("THE GRAVITY'S TOO STRONG!", 25); break;
            }
        }
    }
    switch (game.chapter) {
    case 11: case 17: case 21: race_tick(dt); break;
    case 12:
        if (game.p2_timer > 0) meteor_storm(dt, 1.7f);
        break;
    case 13:
        if (game.p2_phase == 0 && junk_crushed() >= JUNK_ALL) {
            game.p2_phase = 1;
            game.p2_timer = -1;
            static const line_t l[] = {
                { WHO_CRUSHER, "TWENTY. IMPRESSIVE. FOR A SMALL ORGANIC IN A LARGE TRUCK." },
                { WHO_CRUSHER, "NOW. FACE. THE. CRUSHER." },
                { WHO_SPARKY, "Ram him while he's moving, Leo! Land on him if you can!" },
            };
            converse(l, LN(l), ch13_crusher_in);
        }
        break;
    case 15:
    case 23: {
        if (rings_passed() > game.p2_count) {
            game.p2_timer = minf(40, game.p2_timer + (rings_passed() - game.p2_count) * (game.chapter == 15 ? 1.9f : 2.2f));
            game.p2_count = rings_passed();
        }
        // somebody in the way: no more rings till they're shot down
        {
            static const int at15[3] = { 14, 30, 46 }, at23[3] = { 14, 30, 45 };
            const int *at = game.chapter == 15 ? at15 : at23;
            const int stops = 3;
            if (!rings_locked() && game.p2_phase < stops && game.p2_count >= at[game.p2_phase]) {
                game.p2_phase++;
                rings_lock(true);
                vec3 P = player.body.pos, F = yaw_vec(player.body.yaw);
                for (int i = 0; i < 2 + game.p2_phase; i++) spawn_flyer(FLY_FIGHTER, vadd(vmad(P, F, 4200 + i * 350.f), V(frange(-2000, 2000), frange(-2000, 2000), frange(-600, 600))));
                message("FIGHTERS! SHOOT THEM DOWN!", Red);
                sfx(SFX_ALARM, 1);
                if (game.p2_phase == 1) radio(WHO_LEO, game.chapter == 15 ? "Pirates! They've jammed the rings! Get them, get them, get them!" : "What ARE those? They look like the pirates it swallowed!");
            } else if (rings_locked() && flyers_left() == 0) {
                rings_lock(false);
                message("THE RINGS ARE BACK!", Gold);
                sfx(SFX_OBJECTIVE, 1);
            }
        }
        if (ring_next() < 0 && !game.p2_flag) {
            game.p2_flag = true;
            game.p2_timer = -1;
            if (game.chapter == 15) {
                static const line_t l[] = {
                    { WHO_SPARKY, "We're through! The scanner's locked on. Look at that, Leo..." },
                    { WHO_LEO, "I'm looking. I wish I wasn't." },
                };
                converse(l, LN(l), chapter_won);
            } else {
                static const line_t l[] = { { WHO_PROFESSOR, "Sparky? Sparky, I've lost your signal! Sparky!" } };
                converse(l, LN(l), chapter_won);
            }
        }
        break;
    }
    case 18:
        if (game.p2_timer > 0) meteor_storm(dt, 1.9f);
        rearm_goals();
        break;
    case 19:
        if (game.p2_phase >= 1 && game.p2_phase < 3 && flyers_left() == 0) {
            game.p2_phase++;
            ch19_wave(game.p2_phase);
        } else if (game.p2_phase == 3 && game.p2_count2 == 0 && flagship_health() >= 0 && flagship_health() < 0.5f) {
            game.p2_count2 = 1;
            vec3 P = player.body.pos;
            for (int i = 0; i < 4; i++) spawn_flyer(FLY_FIGHTER, vadd(P, vmul(rand_unit(), 4500)));
            radio(WHO_CAPTAIN, "She's holed! All hands! All fighters! EVERYTHING! Get that cat!");
        } else if (game.p2_phase == 3 && flyers_left() == 0 && !game.p2_flag) {
            game.p2_flag = true;
            static const line_t l[] = {
                { WHO_CAPTAIN, "Me flagship! Me beautiful flagship! RETREAT! Everybody RETREAT!" },
                { WHO_LEO, "We did it! I hit something! I think I hit everything!" },
            };
            converse(l, LN(l), chapter_won);
        }
        break;
    case 20:
        if (game.p2_phase >= 2 && foes_left() == 0) {
            // (p2_phase: the next wave, and one)
            if (game.p2_phase - 1 <= DEFEND_WAVES) ch20_defend(game.p2_phase++ - 1);
            else if (!game.p2_flag) {
                game.p2_flag = true;
                static const line_t l[] = {
                    { WHO_PROFESSOR, "The last of them. Thank you, Sparky. Leo. Little one." },
                    { WHO_PROFESSOR, "There. The stabilizer. My finest work, and the only work of mine I've ever been proud of." },
                };
                converse(l, LN(l), chapter_won);
            }
        }
        break;
    case 14:
        // rockets keep turning up along the quay and the piers (the guns on the roofs can't be had without)
        game.p2_t -= dt;
        if (game.p2_phase >= 1 && game.p2_phase < 3 && game.p2_t <= 0) {
            game.p2_t = 5;
            static const vec3 spots[8] = { { -2600, -1900, 60 }, { -1000, -1900, 60 }, { 600, -1900, 60 }, { 2200, -1900, 60 }, { 3900, -1900, 60 }, { -2500, 1950, 60 }, { 0, 1950, 60 }, { 2500, 1950, 60 } };
            int n = 0;
            for (int i = 0; i < MAX_PICKUPS; i++) n += pickups[i].alive && pickups[i].type == PK_AMMO;
            vec3 at = spots[irange(0, 7)];
            if (n < 3 && vdist(at, player.body.pos) > 400) spawn_pickup(PK_AMMO, at, true);
        }
        // the harbour's powder stores are going up
        if (game.p2_phase == 3 && game.p2_timer > 0) meteor_storm(dt, 0.9f);
        break;
    case 22: {
        ammo_crates(dt, 3, 8);
        // (all that shoving mustn't put anybody through the wall)
        arena_hold(&player.body, V(0, 0, 0), 4560);
        for (int i = 0; i < MAX_ENEMIES; i++) if (enemies[i].alive && !enemies[i].dead) arena_hold(&enemies[i].body, V(0, 0, 0), 4560);
        enemy_t *b = game.boss >= 0 ? &enemies[game.boss] : NULL;
        if (b && b->alive && !b->dead && b->shielded && alive_of(EN_TURRET) == 0) {
            b->shielded = false;
            sfx(SFX_FORCEFIELD, 1);
            message("ITS SHIELD IS DOWN! RAM IT!", Gold);
        }
        break;
    }
    case 24: {
        if (game.p2_phase == 0) {
            // over the edge, onto its island: there it is
            if (vlen2d(player.body.pos) > 2150 || player_feet().z < -20) break;
            game.p2_phase = 1;
            music_play(MUS_FINALE);
            static const line_t l[] = {
                { WHO_NULL, "come, then. little warm things. fall into me." },
                { WHO_SPARKY, "Not today. Leo, Fluffernutter, together!" },
            };
            converse(l, LN(l), null_in);
            break;
        }
        if (game.p2_phase == 3 && game.p2_timer > 0) {
            // it's all coming down: light, and not much time
            game.laser_timer -= dt;
            if (game.laser_timer <= 0) {
                game.laser_timer = frange(1.1f, 2);
                body_t *who = pawn_any();
                vec3 aim = vadd(vmad(who->pos, who->vel, 1.0f), V(frange(-200, 200), frange(-200, 200), 0));
                float z;
                if (w_floor(aim, 1, aim.z - 600, aim.z + 400, &z) >= 0) spawn_hazard(HZ_LASER, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
            }
        }
        ammo_crates(dt, 4, 6);
        enemy_t *b = game.boss >= 0 ? &enemies[game.boss] : NULL;
        if (b && b->alive && !b->dead && b->shielded && alive_of(EN_ORB) == 0) {
            b->shielded = false;
            sfx(SFX_FORCEFIELD, 1);
            message("ITS SHIELD IS DOWN!", Gold);
            radio(WHO_SPARKY, "Now, Leo! Rockets, pounces, anything!");
        }
        // its last shape: the void rains down light
        if (b && b->alive && !b->dead && b->form >= 1) {
            game.laser_timer -= dt;
            if (game.laser_timer <= 0) {
                game.laser_timer = b->form == 1 ? frange(2.2f, 3.6f) : frange(1.2f, 2.2f);
                body_t *who = pawn_any();
                vec3 aim = vadd(vmad(who->pos, who->vel, 1.0f), V(frange(-150, 150), frange(-150, 150), 0));
                float z;
                if (w_floor(aim, 1, aim.z - 1500, aim.z + 600, &z) >= 0) spawn_hazard(HZ_LASER, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
            }
        }
        break;
    }
    }
}

// ---------------------------------------------------------------- events

void part2_pickup(pickup_t *p)
{
    bool leo = coop.picker == 1;
    switch (p->type) {
    case PK_BAZOOKA:
        sfx(SFX_PICKUP, 1);
        if (leo) coop.ammo = mini(coop.ammo + 10, 30);
        else player.ammo = mini(player.ammo + 10, 30);
        message(leo ? "LEO GOT A BAZOOKA! B FIRES" : "GOT THE BAZOOKA! B FIRES", Gold);
        if (game.chapter == 14 && game.p2_phase == 0) {
            game.p2_phase = 1;
            radio(WHO_SPARKY, "Now the cannons. Nine of them, round the harbour and on the roofs. Then the three guarding the flagship's engines.");
        }
        if (game.chapter == 20 && game.p2_phase == 0) game.p2_phase = 1;
        break;
    case PK_AMMO:
        sfx(SFX_PICKUP, 0.8f);
        if (race_active()) {
            int *am = leo ? &coop.ammo : &player.ammo;
            *am = mini(*am + 1, 3);
            message(leo ? "LEO'S GOT A ROCKET! Z FIRES" : "ROCKET! Z FIRES", Gold);
        } else if (riding()) {
            int *am = leo ? &coop.ammo : &player.ammo;
            *am = mini(*am + 3, 12);
            message(fmt(leo ? "LEO'S ROCKETS x%d (Z)" : "ROCKETS x%d (Z)", *am), Gold);
        } else if (leo) {
            coop.ammo = mini(coop.ammo + 5, 30);
        } else {
            player.ammo = mini(player.ammo + 5, 30);
        }
        break;
    case PK_CORE:
        game.p2_count++;
        sfx(SFX_OBJECTIVE, 1);
        message(fmt("STABILIZER CORE %d / 5", game.p2_count), Gold);
        if (game.p2_count >= 5) {
            activate_goal("Rocket");
            radio(WHO_SPARKY, "All five! Back to the rocket, before the pull gets any stronger.");
        }
        break;
    case PK_PART:
        game.p2_count++;
        sfx(SFX_OBJECTIVE, 1);
        message(fmt("STABILIZER PART %d / %d", game.p2_count, PARTS_ALL), Gold);
        if (game.p2_count >= PARTS_ALL) radio(WHO_PROFESSOR, "That's all six! Bring them to me, in the laboratory!");
        break;
    default:
        sfx(SFX_PICKUP, 1);
        break;
    }
}

void part2_talk(npc_t *n)
{
    line_t one = { WHO_NONE, "" };
    const char *id = n->id;
    if (id[0] == 'C' && (game.chapter == 12 || game.chapter == 18)) {
        one = (line_t){ WHO_COLONIST, game.chapter == 12 ? "Oh thank goodness! Stand by the beacon with me!" : "Please! Get us out of here!" };
        converse(&one, 1, NULL);
        return;
    }
    if (game.chapter == 20 && !strcmp(id, "Prof")) {
        if (game.p2_count >= PARTS_ALL && game.p2_phase < 2) {
            static const line_t l[] = {
                { WHO_PROFESSOR, "All six! Give them here. This will take a minute or two..." },
                { WHO_ROBOT, "INTRUDERS AT THE LABORATORY. CONVERGE. CONVERGE." },
                { WHO_PROFESSOR, "Oh dear. Sparky, keep them off me while I work!" },
            };
            converse(l, LN(l), ch20_defend_1);
            return;
        }
        one = (line_t){ WHO_PROFESSOR, game.p2_phase == 0 ? "The bazooka is on the racks along the east corridor. Please do be careful with it."
                                                           : fmt("Parts so far: %d of %d. North, south, east and west, and one past the north and the west.", game.p2_count, PARTS_ALL) };
        converse(&one, 1, NULL);
    }
}

// chapter 18: the city's construction robot, gone wrong, between the rocket and the sky
static void crane_in(void)
{
    game.p2_phase = 1;
    enemy_t *b = spawn_enemy(EN_CRUSHER, V(-3600, 0, 0), 0, 0);
    set_boss(b, "ROGUE CRANE");
    if (b) { b->max_hp = b->hp = 18; b->rig.tint = C3(1.2f, 1, 0.4f); fx_spawn(FX_POOF, b->body.pos, C3(0.8f, 0.6f, 0.4f), 5); }
    shake_all(14);
    music_play(MUS_WHISKERTRON);
    message("RAM THE CRANE!", Red);
}

// chapter 24: the stabilizer's four anchors
static void anchors_on(void)
{
    static const char *ids[4] = { "A0", "A1", "A2", "A3" };
    for (int i = 0; i < 4; i++) activate_goal(ids[i]);
    game.p2_count = 0;
    game.p2_timer = 90;
    sfx(SFX_ALARM, 1);
    message("SET THE FOUR ANCHORS!", Gold);
}

void part2_goal(goal_t *g)
{
    const char *id = g->id;
    switch (game.chapter) {
    case 12:
        if (id[0] == 'C') {
            rescue_npc(id);
            game.p2_count++;
            message(fmt("COLONIST RESCUED! %d / 8", game.p2_count), Cyan);
            static const char *thanks[] = { "Thank you! Thank you!", "I owe you my life, cat!", "Bless that soup man!", "Beam me up! Quickly!" };
            radio(WHO_COLONIST, thanks[game.p2_count % 4]);
            if (game.p2_count >= 8) {
                ambush_arm("Queen");
                radio(WHO_COMMANDER, "That's all eight! Now get to the shuttle pad, north of the hub... which has just been overrun with mites. Sorry.");
            }
        } else if (!strcmp(id, "Shuttle")) {
            static const line_t l[] = { { WHO_COMMANDER, "Everyone's aboard! Lifting off!" } };
            converse(l, 1, chapter_won);
        }
        break;
    case 14:
        if (!strcmp(id, "Fighter")) {
            static const line_t l[] = {
                { WHO_LEO, "It's so... pointy. And red. Is it ours now?" },
                { WHO_SPARKY, "Borrowed. Get in." },
            };
            converse(l, LN(l), chapter_won);
        }
        break;
    case 16:
        if (!strcmp(id, "Rocket")) {
            static const line_t l[] = { { WHO_SPARKY, "Everybody in! Away from the edge!" } };
            converse(l, 1, chapter_won);
        }
        break;
    case 18:
        if (id[0] == 'C') {
            if (ride.aboard >= 3) {
                message("THE TRUCK'S FULL! TO THE EVAC ROCKET!", Red);
                return;   // (rearm_goals puts the beacon back once the truck's driven off)
            }
            rescue_npc(id);
            g->alive = false;
            ride.aboard++;
            message(fmt("CITIZEN ABOARD! %d / 3", ride.aboard), Cyan);
            sfx(SFX_CHEER, 0.5f);
        } else if (!strcmp(id, "Evac") && ride.aboard > 0) {
            game.p2_count += ride.aboard;
            ride.aboard = 0;
            sfx(SFX_CHEER, 1);
            message(fmt("CITIZENS SAFE: %d / 12", game.p2_count), Cyan);
            if (game.p2_count >= 12) {
                game.p2_timer = -1;
                static const line_t l[] = {
                    { WHO_COMMANDER, "That's everyone! All twelve! Evac rocket, you are clear to... what in the stars is THAT?" },
                    { WHO_LEO, "It's a crane! It's a crane with LEGS! It's walking over here!" },
                    { WHO_SPARKY, "The singularity's scrambled it. Hold the launch, Commander. Leo, hold your soup." },
                };
                converse(l, LN(l), crane_in);
            }
        }
        break;
    case 24:
        if (id[0] == 'A') {
            game.p2_count++;
            sfx(SFX_OBJECTIVE, 1);
            fx_spawn(FX_BURST, vadd(g->pos, V(0, 0, 100)), C3(0.6f, 1, 0.8f), 4);
            if (game.p2_count < 4) message(fmt("ANCHOR %d / 4", game.p2_count), Gold);
            else {
                activate_goal("Heart");
                message("NOW: INTO THE HEART!", Gold);
                radio(WHO_SPARKY, "That's all four holding! The middle, Leo! Run!");
            }
        } else if (!strcmp(id, "Heart")) {
            game.p2_timer = -1;
            static const line_t l[] = {
                { WHO_NONE, "Sparky set the stabilizer into the heart of the singularity. It glowed like a candle in the dark... then brighter... then brighter still." },
                { WHO_NULL, "...what is this. this feeling." },
                { WHO_LEO, "I think it's called being full. Like after soup." },
            };
            converse(l, LN(l), chapter_won);
        }
        break;
    }
}

void part2_enemy_killed(enemy_t *e)
{
    switch (game.chapter) {
    case 13:
        if (e->type == EN_CRUSHER) {
            static const line_t l[] = { { WHO_CRUSHER, "THE GRAVITON LENS... IS YOURS... CHAMPION." } };
            converse(l, 1, chapter_won);
        }
        break;
    case 14:
        if (e->type == EN_TURRET) {
            if (e->home.y > 3500) {
                game.p2_count2++;
                message(fmt("ENGINE DOWN! %d / 3", game.p2_count2), Gold);
            } else {
                game.p2_count++;
                message(fmt("CANNON DOWN! %d / 9", game.p2_count), Gold);
            }
            if (game.p2_count >= 9 && game.p2_count2 >= 3 && game.p2_phase < 2) {
                game.p2_phase = 2;
                ambush_arm("Bosun");
                static const line_t l[] = {
                    { WHO_CAPTAIN, "Me engines! Me CANNONS! Ye scurvy, flea-bitten, overgrown... Bosun! BOSUN! Get this cat off me deck!" },
                    { WHO_SPARKY, "His starfighter's keys are on that deck, Leo. Aboard the flagship!" },
                };
                converse(l, LN(l), NULL);
            }
        }
        break;
    case 18:
        if (e->type == EN_CRUSHER) {
            static const line_t l[] = {
                { WHO_COMMANDER, "It's down! Evac rocket: LAUNCH!" },
                { WHO_LEO, "Bye everybody! Remember: soup!" },
            };
            converse(l, LN(l), chapter_won);
        }
        break;
    case 20:
        if (e->type == EN_CRUSHER) {
            for (int i = 0; i < MAX_ENEMIES; i++)
                if (enemies[i].alive && !enemies[i].dead) enemy_take_hit(&enemies[i], 99, enemies[i].body.pos, false);
        }
        break;
    case 22:
        if (e->type == EN_MECH) {
            static const line_t l[] = { { WHO_CAPTAIN, "Me Mega Sniffer! Me beautiful forty tons!" } };
            converse(l, 1, chapter_won);
        }
        break;
    case 24:
        if (e->type == EN_NULL) {
            game.p2_phase = 3;
            for (int i = 0; i < MAX_ENEMIES; i++)
                if (enemies[i].alive && !enemies[i].dead) { enemies[i].guard = 0; enemy_take_hit(&enemies[i], 99, enemies[i].body.pos, false); }
            static const line_t l[] = {
                { WHO_NULL, "...enough. i am so tired. i have been hungry for so long." },
                { WHO_SPARKY, "Then let us help you. Leo! The stabilizer, into the heart!" },
            };
            converse(l, LN(l), anchors_on);
        }
        break;
    }
}

void part2_fell(void)
{
    if (race_active()) {
        race_fell(0);
        return;
    }
    player_fell_out();
}

void on_mech_shift(int form)
{
    mech_shield(2);
    if (form == 1) radio(WHO_CAPTAIN, "Ye've dented me paint! ROCKETS! Fire all the rockets!");
    else radio(WHO_CAPTAIN, "That's it! The JUMP JETS! Squish him from ABOVE!");
}

void on_null_shift(int form)
{
    if (form == 1) {
        radio(WHO_NULL, "you hurt. i did not know i could hurt. i will not let you again.");
        enemy_t *b = game.boss >= 0 ? &enemies[game.boss] : NULL;
        if (b) b->shielded = true;
        for (int i = 0; i < 4; i++) {
            float a = i * 90.f + 45;
            enemy_t *o = spawn_enemy(EN_ORB, vadd(vmul(yaw_vec(a), 3400), V(0, 0, 450)), 0, 0);
            if (o) fx_spawn(FX_BURST, o->body.pos, C3(0.7f, 0.3f, 1), 2);
        }
        message("NEW ORBS! SHOOT THEM DOWN!", C3(0.8f, 0.6f, 1));
    } else {
        radio(WHO_NULL, "the dark is coming down. all of it. all at once.");
        game.laser_timer = 2;
        enemy_t *b = game.boss >= 0 ? &enemies[game.boss] : NULL;
        if (b) b->shielded = true;
        for (int i = 0; i < 3; i++) {
            enemy_t *o = spawn_enemy(EN_ORB, vadd(vmul(yaw_vec(i * 120.f + 90), 2300), V(0, 0, 260)), 0, 0);
            if (o) fx_spawn(FX_BURST, o->body.pos, C3(0.7f, 0.3f, 1), 2);
        }
        ambush_spawn("ww", V(0, 0, 0), 2200, 90);
        message("MORE ORBS! AND SHADOWS!", C3(0.8f, 0.6f, 1));
    }
}

const char *part2_objective(void)
{
    switch (game.chapter) {
    case 11: case 17: case 21:
        if (race_countdown() > 0) return "GET READY...";
        if (race_finished_place() > 1) return "ONLY A WIN WILL DO!";
        return game.chapter == 21 ? "WIN TO CHARGE THE STABILIZER" : "WIN THE RACE";
    case 12: return game.p2_count < 8 ? fmt("RESCUE THE COLONISTS: %d / 8", game.p2_count) : "GET TO THE SHUTTLE (NORTH)";
    case 13: return game.p2_phase == 0 ? fmt("CRUSH THE JUNKERS: %d / %d", junk_crushed(), JUNK_ALL) : "DEFEAT THE CRUSHER";
    case 14:
        if (game.p2_phase == 0) return "GET THE BAZOOKA (WEST END)";
        if (game.p2_phase == 1) return fmt("CANNONS %d/9  ENGINES %d/3", game.p2_count, game.p2_count2);
        if (game.p2_phase == 2) return "GET THE KEYS (FLAGSHIP DECK)";
        return "TO THE STARFIGHTER (EAST END)";
    case 15: return rings_locked() ? fmt("SHOOT THEM DOWN: %d LEFT", flyers_left()) : ring_next() >= 0 ? "FLY THROUGH THE RINGS" : "";
    case 16: return game.p2_count < 5 ? fmt("STABILIZER CORES: %d / 5", game.p2_count) : "BACK TO THE ROCKET";
    case 18: return game.p2_phase ? "STOP THE ROGUE CRANE" : fmt("CITIZENS SAFE: %d / 12", game.p2_count);
    case 19:
        if (game.p2_phase < 3) return fmt("SHOOT DOWN THE FIGHTERS: %d LEFT", flyers_left());
        return "DESTROY THE PIRATE FLAGSHIP";
    case 20:
        if (game.p2_phase == 0) return "GET THE BAZOOKA (EAST CORRIDOR)";
        if (game.p2_phase == 1) return game.p2_count < PARTS_ALL ? fmt("STABILIZER PARTS: %d / %d", game.p2_count, PARTS_ALL) : "TAKE THE PARTS TO THE PROFESSOR";
        return "DEFEND THE PROFESSOR";
    case 22: return game.boss >= 0 && enemies[game.boss].shielded ? fmt("SHIELD GENERATORS: %d LEFT", alive_of(EN_TURRET)) : "DEFEAT THE MEGA SNIFFER";
    case 23: return rings_locked() ? fmt("SHOOT THEM DOWN: %d LEFT", flyers_left()) : "DOWN THROUGH THE RINGS";
    case 24:
        if (game.p2_phase == 0) return "FIND THE NULL";
        if (game.p2_phase == 3) return game.p2_count < 4 ? fmt("SET THE ANCHORS: %d / 4", game.p2_count) : "PLANT THE STABILIZER!";
        if (game.boss >= 0 && enemies[game.boss].shielded) return fmt("SHOOT DOWN THE ORBS: %d LEFT", alive_of(EN_ORB));
        return "DEFEAT THE NULL";
    default: return "";
    }
}

void part2_ambush_beaten(const char *id)
{
    switch (game.chapter) {
    case 12:
        if (id[0] == 'M') {
            char cid[4] = { 'C', id[1], 0 };
            activate_goal(cid);
            message("THE BEACON'S CLEAR! GET THEM TO IT", Cyan);
        } else ch12_shuttle_on();
        break;
    case 14: {
        game.p2_phase = 3;
        game.p2_timer = 50;
        activate_goal("Fighter");
        static const line_t l[] = {
            { WHO_LEO, "Keys! I've got the keys! And, Sparky, I think I left the stove on. In the gunpowder room." },
            { WHO_SPARKY, "...Leo. The starfighter. East end of the quay. RUN." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 16: spawn_pickup(PK_CORE, V(-5680, -2600, 520), true); break;
    case 20: spawn_pickup(PK_PART, id[0] == 'N' ? V(0, 7700, 90) : V(-7700, 0, 90), true); break;
    }
}

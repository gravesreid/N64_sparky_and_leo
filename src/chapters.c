// Chapters 5-10: Fluffer-Nutter, Fluffernutter's Revenge, The Labyrinth of Time, Riddles of the
// Ancients, Another Dimension (as the Unreal version's SparkyGameModeChapters.cpp), and the N64's
// own chapter 10, The Laser Trap. The worlds are in levels.c; this is what happens in them.

#include "game.h"

#define LN(a) (int)(sizeof(a) / sizeof(a[0]))

typedef struct { const char *question; const char *options[3]; int answer; } riddle_t;

static const riddle_t terminal_riddles[6] = {
    { "A riddle in the language of the cosmos: Sparky walks on four legs, Leo on two, Fluffernutter on four. How many legs walk the Labyrinth?",
      { "EIGHT", "TEN", "TWELVE" }, 1 },
    { "What grows bigger the more you take away from it?", { "A PIRATE'S APPETITE", "A STYROFOAM HAT", "A HOLE" }, 2 },
    { "I am the beginning of eternity, the end of time and space, the start of every end. What am I?",
      { "THE LETTER E", "A BLACK HOLE", "TUESDAY" }, 0 },
    // (each stone's second)
    { "The more of them you take, the more of them you leave behind. What are they?", { "CAT TREATS", "FOOTSTEPS", "REGRETS" }, 1 },
    { "A cat has nine lives. On Monday he loses two. On Tuesday he finds one. On Wednesday he loses half of what's left. How many has he now?", { "THREE", "FIVE", "FOUR" }, 2 },
    { "Two fathers and two sons sit down to three cans of soup, and each of them eats a whole can. How can that be?",
      { "ONE OF THEM IS A CAT", "SOMEBODY CHEATED", "THERE ARE ONLY THREE OF THEM" }, 2 },
};

// the scientist's tiles: a 3x3 grid, index = row * 3 + column
static void flip(bool *lit, int i)
{
    int r = i / 3, c = i % 3;
    lit[i] = !lit[i];
    if (r > 0) lit[i - 3] = !lit[i - 3];
    if (r < 2) lit[i + 3] = !lit[i + 3];
    if (c > 0) lit[i - 1] = !lit[i - 1];
    if (c < 2) lit[i + 1] = !lit[i + 1];
}

void late_reset(void)
{
    part2_reset();
    game.ch5_phase = 0;
    game.berries = 0;
    game.trust = 0;
    game.trials = 0;
    game.fluff_spot = 0;
    game.ch6_wave = 0;
    game.shards = 0;
    game.keys = 0;
    game.pads_solved = false;
    game.princess_wave = 0;
    game.riddles = 0;
    game.guardian_up = false;
    game.motes = 0;
    game.sprites = 0;
    game.cards = 0;
    game.ch10_phase = 0;
    game.guards_down = 0;
    game.consoles = 0;
    game.cell_open = false;
    game.prof_up = false;
    game.alarm_t = 0;
    game.boss_name[0] = 0;
}

static void set_boss(enemy_t *e, const char *name)
{
    game.boss = e ? (int)(e - enemies) : -1;
    strncpy(game.boss_name, name, sizeof game.boss_name - 1);
}

// ---------------------------------------------------------------- chapter 6

static void ch6_start_wave(int n);
static void captain_in(void)
{
    enemy_t *b = spawn_enemy(EN_CAPTAIN, vadd(spot_ch6_captain, V(0, 0, 10)), 180, 0);
    set_boss(b, "CAPT. CROTCH SNIFFER");
    if (b) fx_spawn(FX_POOF, b->body.pos, C3(1, 0.6f, 0.5f), 3);
    message("THE CAPTAIN IS IN THE ENGINE ROOM!", C3(1, 0.85f, 0.3f));
}

static void ch6_start_wave(int n)
{
    game.ch6_wave = n;
    if (n == 6) {
        static const line_t l[] = {
            { WHO_CAPTAIN, "Useless! The lot of you! Fine. If ye want something done right..." },
            { WHO_CAPTAIN, "...ye sniff it out yerself. Come here, ye overgrown hamster!" },
        };
        converse(l, 2, captain_in);
        return;
    }
    // where, and who (as an ambush's waves: arena.c)
    static const vec3 Cargo = { 1250, 0, 0 }, Corridor = { 3000, 0, 0 }, Engine = { 4450, 0, 0 };
    switch (n) {
    case 1: ambush_spawn("ddddd", Cargo, 1000, 0); break;
    case 2:
        radio(WHO_LEO, "More of them, in the corridor and the engine room! Go, Fluffernutter!");
        ambush_spawn("dd", Corridor, 600, 0);
        ambush_spawn("dddgg", Engine, 900, 0);
        break;
    case 3:
        radio(WHO_SPARKY, "They're coming through the breach again! The big ones! Back to the cargo bay!");
        ambush_spawn("DdD", Cargo, 1000, 180);
        break;
    case 4:
        radio(WHO_CAPTAIN, "Blasters, lads! Fill that overgrown hamster full of holes!");
        ambush_spawn("ggdgg", Cargo, 1200, 180);
        ambush_spawn("ddg", Engine, 900, 0);
        break;
    case 5:
        radio(WHO_LEO, "It's the whole rest of the crew! They're all in the engine room!");
        ambush_spawn("DgdgD", Engine, 900, 0);
        ambush_spawn("dd", Corridor, 600, 0);
        break;
    }
    if (n > 1) { spawn_pickup(PK_FISH, vadd(Cargo, V(0, 300, 60)), true); if (n > 3) spawn_pickup(PK_FISH, vadd(Corridor, V(0, 0, 60)), true); }
    message(fmt("WAVE %d OF 5", n), C3(1, 0.85f, 0.3f));
}

static void fluff_transforms(void)
{
    int s = find_npc("FluffSmall");
    if (s >= 0) {
        npcs[s].alive = false;
        shape_t *sh = w_dynamic(npcs[s].shape);
        if (sh) sh->flags |= SF_OFF;
    }
    player.model_hidden = false;
    player_set_form(true);
    fx_spawn(FX_BURST, player.body.pos, C3(1, 1, 0.5f), 4);
    fx_spawn(FX_POOF, player.body.pos, C3(1, 0.9f, 0.7f), 4);
    shake_all(15);
    input_rumble(0.6f);
    sfx(SFX_ROAR, 1);
    message("YOU ARE FLUFFERNUTTER!", C3(1, 0.9f, 0.4f));
    radio(WHO_CAPTAIN, "W-what is THAT?! Get it! GET IT!");
#ifdef DEV_WAVE
    ch6_start_wave(clampi(DEV_WAVE, 1, 6));
#else
    ch6_start_wave(1);
#endif
}

// ---------------------------------------------------------------- chapter 8

static void guardian_in(void)
{
    enemy_t *b = spawn_enemy(EN_GUARDIAN, vadd(spot_ch8_hub, V(400, 0, 20)), 180, 0);
    set_boss(b, "THE GUARDIAN");
    if (b) fx_spawn(FX_POOF, b->body.pos, C3(1, 0.85f, 0.4f), 4);
    sfx(SFX_PORTAL, 1);
}

void ch8_reset_pads(void) { on_pad_step(NULL); }

void on_pad_step(floorpad_t *pad)
{
    if (game.chapter != 8 || game.pads_solved) return;
    floorpad_t *by[9] = { 0 };
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i].alive && pads[i].index >= 0 && pads[i].index < 9) by[pads[i].index] = &pads[i];
    bool lit[9];
    for (int i = 0; i < 9; i++) lit[i] = true;
    if (!pad) {
        // reset: everything lit, then scrambled by five presses (so five presses solve it)
        static const int presses[5] = { 0, 1, 3, 5, 8 };
        for (int i = 0; i < 5; i++) flip(lit, presses[i]);
    } else {
        for (int i = 0; i < 9; i++) lit[i] = by[i] && by[i]->lit;
        flip(lit, pad->index);
        sfx_at(SFX_ZAP, pad->pos, 0.5f);
    }
    bool all = true;
    for (int i = 0; i < 9; i++) {
        if (by[i]) by[i]->lit = lit[i];
        all &= lit[i];
    }
    if (all && pad) {
        game.pads_solved = true;
        for (int i = 0; i < 9; i++) if (by[i]) by[i]->locked = true;
        sfx(SFX_CORRECT, 1);
        spawn_pickup(PK_KEY, vadd(spot_ch8_lab, V(0, 600, 120)), true);
        static const line_t l[] = { { WHO_SCIENTIST, "The loop... is broken. After so long. Take this key, little genius, and my research with it." } };
        converse(l, 1, NULL);
    }
}

#define PRINCESS_WAVES 4
static void ch8_princess_wave(int n)
{
    game.princess_wave = n;
    static const char *waves[PRINCESS_WAVES] = { "www", "wwwww", "wwwoo", "WwwW" };
    ambush_spawn(waves[clampi(n - 1, 0, PRINCESS_WAVES - 1)], spot_ch8_arena, 1000, n * 90);
    if (n == 3) spawn_pickup(PK_FISH, vadd(spot_ch8_arena, V(0, 0, 60)), true);
    sfx(SFX_PORTAL, 1);
}
static void princess_wave_1(void) { ch8_princess_wave(1); }

static void ch8_key_found(void)
{
    game.keys++;
    sfx(SFX_PICKUP, 1);
    message(fmt("ANCIENT KEY %d / %d", game.keys, KEYS_ALL), C3(1, 0.85f, 0.4f));
    if (game.keys >= KEYS_ALL) {
        sfx(SFX_OBJECTIVE, 1);
        radio(WHO_SPARKY, "All four keys. Something is stirring back in the hub...");
    }
}

static int riddle_index;
static void riddle_answered(int choice)
{
    int i = riddle_index;
    if (choice == terminal_riddles[i].answer) {
        game.riddles |= 1 << i;
        sfx(SFX_CORRECT, 1);
        message("CORRECT!", C3(0.5f, 1, 0.6f));
        static const char *ids[3] = { "Riddle0", "Riddle1", "Riddle2" };
        int n = find_npc(ids[i % 3]);
        if (i < 3) radio(WHO_BEING, "(The stone hums a second question...)");
        else if (n >= 0) npcs[n].rig.tint = C3(0.6f, 1.2f, 0.6f);
        if (game.riddles == 63) {
            spawn_pickup(PK_KEY, vadd(spot_ch8_riddles, V(0, 0, 120)), true);
            radio(WHO_SPARKY, "All three stones answered. And there's the key.");
        }
    } else {
        sfx(SFX_WRONG, 1);
        message("WRONG! THE STONE CRACKLES", C3(1, 0.4f, 0.3f));
        player_hurt(2, player.body.pos);
    }
}

static void ch8_riddle(int index)
{
    riddle_index = clampi(index, 0, 5);
    const riddle_t *r = &terminal_riddles[riddle_index];
    ask(WHO_BEING, r->question, r->options, 3, riddle_answered);
}

// The Guardian's riddles between its shapes (a wrong answer heals it)
static const riddle_t guardian_riddles[3] = {
    { "", { "" }, 0 },
    { "I can be cracked, made, told, and played. What am I?", { "AN EGG", "A JOKE", "A SECRET CODE" }, 1 },
    { "Why do you do what you do? What is it all for?", { "CAT FOOD. MOSTLY CAT FOOD.", "DISCOVERY - AND THE FRIENDS YOU SHARE IT WITH", "NOTHING AT ALL" }, 1 },
};
static const char *guardian_taunts[3] = { "", "You are quick. But are you clever? Answer, or we grow stronger.", "One last question, the oldest one. Answer truly." };
static int shift_form;
static who_t shift_who;
static const riddle_t *shift_riddles;

static void shift_answered(int choice)
{
    if (choice == shift_riddles[shift_form].answer) {
        sfx(SFX_CORRECT, 1);
        message(shift_who == WHO_GUARDIAN ? "THE GUARDIAN IS IMPRESSED" : "THE PROFESSOR IS SHAKEN", C3(0.5f, 1, 0.6f));
    } else {
        sfx(SFX_WRONG, 1);
        message(shift_who == WHO_GUARDIAN ? "WRONG! THE GUARDIAN GROWS STRONGER" : "WRONG! THE PROFESSOR GLOATS", C3(1, 0.4f, 0.3f));
        if (game.boss >= 0) enemy_heal(&enemies[game.boss], 3);
    }
}

static void shift_ask(void)
{
    const riddle_t *r = &shift_riddles[shift_form];
    ask(shift_who, r->question, r->options, 3, shift_answered);
}

static line_t shift_line;

void on_guardian_shift(int form)
{
    if (form < 1 || form > 2) return;
    shift_form = form;
    shift_who = WHO_GUARDIAN;
    shift_riddles = guardian_riddles;
    shift_line = (line_t){ WHO_GUARDIAN, guardian_taunts[form] };
    converse(&shift_line, 1, shift_ask);
}

// ---------------------------------------------------------------- chapter 10: the Laser Trap

// The professor's "battle of wits": a question between his shapes (a wrong answer heals him)
static const riddle_t professor_riddles[3] = {
    { "", { "" }, 0 },
    { "Pop quiz, my old pupil. What makes a scientist great?", { "BEING THE SMARTEST IN THE ROOM", "ASKING WHAT NOBODY ELSE WILL", "A VERY LARGE LASER" }, 1 },
    { "Then answer me this: what is knowledge for?", { "POWER", "SHARING", "TRAPPING PASSING CATS" }, 1 },
};
static const char *professor_taunts[3] = {
    "",
    "You were always my brightest student, Sparky. Let's see if you still listen in class.",
    "Guards! Fire the lasers! ...And one more question, since you're so clever.",
};

void on_professor_shift(int form)
{
    if (form < 1 || form > 2) return;
    shift_form = form;
    shift_who = WHO_PROFESSOR;
    shift_riddles = professor_riddles;
    if (form == 1) {
        // he calls in two guards
        for (int s = -1; s <= 1; s += 2) {
            vec3 at = vadd(spot_ch10_bridge, V(s * 600.f, 300, 300));
            enemy_t *r = spawn_enemy(s > 0 ? EN_GUNNER : EN_ROBOT, at, -90, BRUTE_ROBOT);
            if (r) { r->aggro = 4000; r->leash = 0; }
            fx_spawn(FX_POOF, at, C3(0.8f, 0.6f, 1), 2);
        }
        sfx(SFX_ALARM, 1);
    }
    else ambush_spawn("oo", vadd(spot_ch10_bridge, V(0, 0, 300)), 900, 90);
    shift_line = (line_t){ WHO_PROFESSOR, professor_taunts[form] };
    converse(&shift_line, 1, shift_ask);
}

static void prof_in(void)
{
    enemy_t *b = spawn_enemy(EN_PROFESSOR, vadd(spot_ch10_prof, V(0, 0, 300)), -90, 0);
    set_boss(b, "PROF. WHISKERTRON");
    if (b) fx_spawn(FX_BURST, b->body.pos, C3(0.85f, 0.55f, 1), 4);
    music_play(MUS_WHISKERTRON);
    sfx(SFX_FORCEFIELD, 1);
}

static void cell_opens(void)
{
    game.cell_open = true;
    game.ch10_phase = 1;
    door_open("Cell");
    shake_all(12);
    input_rumble(0.5f);
    // the friends join: Leo and Fluffernutter follow from here
    int l = find_npc("Leo"), f = find_npc("Fluff");
    vec3 lp = V(170, 1050, 100), fp = V(120, 880, 60);
    if (l >= 0) { lp = npcs[l].pos; npcs[l].alive = false; shape_t *s = w_dynamic(npcs[l].shape); if (s) s->flags |= SF_OFF; }
    if (f >= 0) { fp = npcs[f].pos; npcs[f].alive = false; shape_t *s = w_dynamic(npcs[f].shape); if (s) s->flags |= SF_OFF; }
    spawn_buddy(CR_LEO, vadd(lp, V(0, 0, 50)), -170);
    spawn_buddy(CR_FLUFF, vadd(fp, V(0, 0, 30)), 170);
    message("FIND THE ACCESS CARDS!", C3(1, 0.85f, 0.3f));
    radio(WHO_SPARKY, "Four access cards will open the bridge. One of the guards dropped one by the crates at the end of the hall.");
}

static const line_t lock_done[] = {
    { WHO_SPARKY, "There. The lock's rerouted... but the field generator's still running. It needs a firmer touch." },
    { WHO_LEO, "Hey! You! Guard! I'd like to complain about the soup in this place. There isn't any!" },
    { WHO_ROBOT, "COMPLAINT NOT RECOGNISED. PLEASE STAND STILL. DO NOT SAY SOUP." },
    { WHO_FLUFF, "*...grrr... grrRRRRR...*" },
    { WHO_NONE, "While Leo kept the guard busy, Fluffernutter swelled to monstrous size and put one enormous fist straight through the field generator." },
    { WHO_FLUFF, "*a tiny, satisfied chirp*" },
};

void ch10_repaired(repair_t *r)
{
    if (game.chapter != 10) return;
    sfx(SFX_OBJECTIVE, 1);
    if (!strcmp(r->id, "Lock")) {
        converse(lock_done, LN(lock_done), cell_opens);
    }
}

// ---------------------------------------------------------------- beginning

static const line_t ch5_begin[] = { { WHO_SPARKY, "" } };

void late_begin(void)
{
    if (game.chapter >= 11) { part2_begin(); return; }
    switch (game.chapter) {
    case 5:
#ifdef DEV_BERRIES
        // dev: straight to sneaking up on Fluffernutter
        game.berries = DEV_BERRIES;
        if (game.berries >= 3) {
            game.ch5_phase = 2;
            int f = find_npc("Fluff");
            if (f >= 0) npc_set_pos(&npcs[f], spot_ch5_fluff[0]);
        }
#endif
        radio(WHO_SPARKY, "A lush, green planet teeming with life. A primitive society: simple tools, basic agriculture. Fascinating.");
        radio(WHO_LEO, "Look at all the trees, Sparky! Let's go see the forest!");
        (void)ch5_begin;
        break;
    case 6: {
        sfx(SFX_ALARM, 1);
        player.model_hidden = true;   // little Fluffernutter stands where the monster will be
        static const line_t l[] = {
            { WHO_CAPTAIN, "You thought you could escape me, eh? You were wrong. Prepare to meet your doom!" },
            { WHO_SPARKY, "(They followed us through hyperspace. Boarded, outnumbered, outgunned... I'm sorry, Leo.)" },
            { WHO_LEO, "Fluffernutter! Run, buddy! Hide!" },
            { WHO_FLUFF, "*...grrr... grrRRRRR...*" },
            { WHO_NONE, "But just when all seemed lost, an unexpected hero emerged. With a sudden, startling transformation, Fluffernutter's body expanded, his muscles bulging, his eyes glowing with an otherworldly light." },
        };
        converse(l, LN(l), fluff_transforms);
        break;
    }
    case 7: {
        static const line_t l[] = {
            { WHO_SPARKY, "The Labyrinth of Time. Gravitational distortions, wormholes, temporal rifts... echoes of the past and the future." },
            { WHO_LEO, "Is 'fascinating' the word you're looking for? Because I was going to go with 'terrifying'." },
            { WHO_SPARKY, "Six time shards hold the way into the heart of the Labyrinth. West, east and south; high over the heart itself; and through the wormholes. Stay close." },
            { WHO_FLUFF, "*brave chirp!*" },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 8: {
        ch8_reset_pads();   // scramble the scientist's tiles
#ifdef DEV_KEYS
        game.keys = DEV_KEYS;
#endif
        static const line_t l[] = {
            { WHO_SPARKY, "The Riddles of the Ancients. Challenges left by a long-lost civilization, to test the worthiness of those who seek the Labyrinth's secrets." },
            { WHO_LEO, "Sparky, do you think we can solve these?" },
            { WHO_SPARKY, "We have to. Four trials, four keys: the lost scientist, the warrior princess, the riddle stones, and the leap. Each portal leads to one." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 9: {
        static const line_t l[] = {
            { WHO_SPARKY, "Floating islands... a sea of glowing energy... It's a living dimension, Leo. A conscious universe, responding to our thoughts and emotions." },
            { WHO_LEO, "Hi, universe. I'm Leo. Big fan." },
            { WHO_SPARKY, "The temple is sealed by light. We'll need five motes of it: one beyond the spire, one where the shadows are, and three the luminous beings can tell us of." },
        };
        converse(l, LN(l), NULL);
        break;
    }
    case 10: {
        player.welder = true;   // (Sparky's paws know their way round a circuit board)
#ifdef DEV_KEYS
        // dev: out of the cell with both cards (DEV_KEYS=2): straight on to the bridge
        game.cards = DEV_KEYS;
        cell_opens();
        if (game.cards >= CARDS_ALL) door_open("Bridge");
        return;
#endif
        static const line_t l[] = {
            { WHO_PROFESSOR, "Comfortable, Sparky? Do forgive the bars. You always did wander off when you got curious." },
            { WHO_SPARKY, "Professor Whiskertron?! What are you doing here? Why have you trapped us?" },
            { WHO_PROFESSOR, "You always were too curious for your own good. You've been to the unknown dimension. Now you'll tell me everything you learned there." },
            { WHO_PROFESSOR, "My guards will see you're comfortable until you're ready to talk. Do try the gruel." },
            { WHO_LEO, "...Is he a friend of yours?" },
            { WHO_SPARKY, "He was my teacher, Leo. He taught me everything about the stars. (The cell's lock: a panel on the wall. Hold B to rewire it.)" },
        };
        converse(l, LN(l), NULL);
        break;
    }
    default:
        break;
    }
}

// ---------------------------------------------------------------- ticking

static const line_t fluff_trusts[] = {
    { WHO_FLUFF, "*sniff sniff... chirp?*" },
    { WHO_SPARKY, "(Easy, little one. Easy. I brought you moonberries.)" },
    { WHO_FLUFF, "*nom nom nom... happy chirrup!*" },
    { WHO_LEO, "He likes you! See, Sparky? Not prey. Friend." },
    { WHO_SPARKY, "...Fine. He can come. Back to the ship, both of you." },
};

static void fluff_joins(void)
{
    int f = find_npc("Fluff");
    vec3 at = f >= 0 ? npcs[f].pos : player.body.pos;
    if (f >= 0) {
        npcs[f].alive = false;
        shape_t *s = w_dynamic(npcs[f].shape);
        if (s) s->flags |= SF_OFF;
    }
    spawn_buddy(CR_FLUFF, vadd(at, V(0, 0, 20)), 160);
    ambush_arm("Scouts");
    radio(WHO_LEO, "Sparky? Is that a pirate boat by our ship? That's a pirate boat by our ship.");
    sfx(SFX_CHIRP, 1);
    message("FLUFFERNUTTER JOINS THE CREW!", C3(1, 0.85f, 0.5f));
}

static void ch5_tick(float dt)
{
    if (game.ch5_phase != 2 || !playing()) return;
    int f = find_npc("Fluff");
    if (f < 0) return;
    npc_t *F = &npcs[f];
    float d = vdist2d(player.body.pos, F->pos), speed = body_speed2d(&player.body);
    if (d > 550) return;
    if (player.sneaking || speed < 100) {
        game.trust = minf(1, game.trust + dt / 3.5f * (d < 300 ? 1.5f : 1));
    } else if (speed > (game.trials ? 260 : 330) && d < 480) {   // (he's jumpier each time)
        // too fast: he bolts to another hiding place
        fx_spawn(FX_POOF, F->pos, C3(1, 0.9f, 0.8f), 1);
        game.fluff_spot = (game.fluff_spot + 1) % 3;
        npc_set_pos(F, spot_ch5_fluff[game.fluff_spot]);
        game.trust = maxf(0, game.trust - 0.35f);
        sfx_at(SFX_CHIRP, F->pos, 1);
        message("TOO FAST! HOLD Z TO SNEAK", C3(1, 0.6f, 0.4f));
        return;
    }
    if (game.trust >= 1 && ++game.trials < 3) {
        // one berry eaten; he scampers off with it
        game.trust = 0;
        game.fluff_spot = (game.fluff_spot + 1) % 3;
        fx_spawn(FX_POOF, F->pos, C3(1, 0.9f, 0.8f), 1);
        npc_set_pos(F, spot_ch5_fluff[game.fluff_spot]);
        sfx(SFX_CHIRP, 1);
        message(game.trials == 1 ? "HE TOOK ONE! AND OFF HE GOES" : "AND ANOTHER! ONCE MORE", C3(1, 0.85f, 0.5f));
        // the spore-puffs want some too
        for (int i = 0; i < 2; i++) {
            vec3 at = vadd(spot_ch5_fluff[game.fluff_spot], vmul(yaw_vec(i * 180.f + 60), 500));
            enemy_t *e = spawn_enemy(i ? EN_SPIKER : EN_BOGBLOB, at, 0, 1);
            if (e) { e->leash = 700; fx_spawn(FX_POOF, at, C3(0.8f, 0.9f, 0.7f), 1.5f); }
        }
        return;
    }
    if (game.trust >= 1) {
        game.ch5_phase = 3;
        converse(fluff_trusts, LN(fluff_trusts), fluff_joins);
    }
}

static void ch10_tick(float dt)
{
    if (!playing()) return;
    // the bridge: two cards open it; inside, the professor waits
    if (game.cards >= CARDS_ALL && !game.prof_up && vdist2d(player.body.pos, spot_ch10_bridge) < 1150 && player_feet().z > 200) {
        game.prof_up = true;
        game.ch10_phase = 2;
        static const line_t l[] = {
            { WHO_PROFESSOR, "Out of your cell, through my guards, across my core... I'd be proud, if I weren't so annoyed." },
            { WHO_SPARKY, "Why, Professor? You taught me that knowledge is for everyone." },
            { WHO_PROFESSOR, "And the unknown dimension taught ME that power is for whoever takes it. Its secrets will be mine, starting with yours!" },
            { WHO_LEO, "Sparky, I don't think he's going to give us a good grade." },
        };
        converse(l, LN(l), prof_in);
    }
    if (game.ch10_phase == 4) {
        game.p2_timer -= dt;
        game.laser_timer -= dt;
        if (game.laser_timer <= 0) {
            game.laser_timer = frange(0.6f, 1.3f);
            body_t *who = pawn_any();
            vec3 aim = vadd(vmad(who->pos, who->vel, 1.0f), V(frange(-250, 250), frange(-250, 250), 0));
            float z;
            if (w_floor(aim, 1, aim.z - 600, aim.z + 300, &z) >= 0) spawn_hazard(HZ_METEOR, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
            shake_all(3);
        }
        if (game.p2_timer <= 0) {
            extern void lose_life(const char *why, float more_time);
            lose_life("TOO LATE!", 45);
        }
        return;
    }
    // his last shape: the station's lasers rain down round Sparky
    if (game.boss >= 0 && enemies[game.boss].type == EN_PROFESSOR && enemies[game.boss].form == 2) {
        game.laser_timer -= dt;
        if (game.laser_timer <= 0) {
            game.laser_timer = frange(1.8f, 3);
            body_t *who = pawn_any();   // (in co-op: either of them)
            vec3 aim = vadd(vmad(who->pos, who->vel, 1.0f), V(frange(-150, 150), frange(-150, 150), 0));
            float z;
            if (w_floor(aim, 1, aim.z - 1500, aim.z + 600, &z) >= 0) spawn_hazard(HZ_LASER, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
        }
    }
}

void late_tick(float dt)
{
    if (game.chapter >= 11) { part2_tick(dt); return; }
    if (game.chapter == 5) ch5_tick(dt);
    else if (game.chapter == 10) ch10_tick(dt);
    else if (game.chapter == 8 && game.keys >= KEYS_ALL && !game.guardian_up) {
        // the Guardian waits for Sparky back in the hub
        if (vdist2d(player.body.pos, spot_ch8_hub) < 1100 && playing()) {
            game.guardian_up = true;
            static const line_t l[] = {
                { WHO_GUARDIAN, "Seekers. We have watched you free the scientist, honour the princess, and answer the stones." },
                { WHO_GUARDIAN, "Now face the Guardian of the Labyrinth: a battle of wits, and of will. In all of our shapes." },
                { WHO_SPARKY, "Leo, Fluffernutter, stand back. This one's mine." },
            };
            converse(l, LN(l), guardian_in);
        }
    }
}

// ---------------------------------------------------------------- pickups

static void bridge_opens(void)
{
    door_open("Bridge");
    message("THE BRIDGE IS OPEN!", C3(0.8f, 0.6f, 1));
    radio(WHO_SPARKY, "All four. The bridge is through the core, up the stepping stones. North.");
}

void late_pickup(pickup_t *p)
{
    if (game.chapter >= 11) { part2_pickup(p); return; }
    switch (p->type) {
    case PK_BERRY:
        game.berries++;
        sfx(SFX_PICKUP, 1);
        message(fmt("MOONBERRY %d / %d", game.berries, BERRIES_ALL), C3(0.6f, 0.6f, 1));
        if (game.berries >= BERRIES_ALL && game.ch5_phase == 1) {
            game.ch5_phase = 2;
            radio(WHO_SPARKY, "Five moonberries. Now... slowly. Gently. Hold Z to sneak up on him in the village. No pouncing.");
            radio(WHO_LEO, "He's hiding by the gardens, I think!");
        }
        break;
    case PK_SHARD:
        game.shards++;
        sfx(SFX_PICKUP, 1);
        message(fmt("TIME SHARD %d / %d", game.shards, SHARDS_ALL), C3(0.5f, 1, 1));
        if (game.shards >= SHARDS_ALL) {
            activate_goal("Core");
            radio(WHO_SPARKY, "All six shards! The way to the heart of the Labyrinth is open. Back to the central platform.");
        }
        break;
    case PK_KEY:
        ch8_key_found();
        break;
    case PK_MOTE:
        game.motes++;
        sfx(SFX_PICKUP, 1);
        message(fmt("MOTE OF LIGHT %d / %d", game.motes, MOTES_ALL), C3(1, 0.95f, 0.6f));
        if (game.motes >= MOTES_ALL) {
            if (ambush_beaten("Temple")) activate_goal("Temple");
            sfx(SFX_OBJECTIVE, 1);
            radio(WHO_SPARKY, "Five motes of light. The temple is opening - south, in the crystal cavern! Something's guarding it...");
        }
        break;
    case PK_SPRITE:
        game.sprites++;
        sfx(SFX_CHIRP, 1);
        message(fmt("ENERGY SPRITE %d / %d", game.sprites, SPRITES_ALL), C3(1, 0.6f, 0.95f));
        if (game.sprites == SPRITES_ALL) {
            spawn_pickup(PK_MOTE, vadd(spot_ch9_sprite_mote, V(0, 0, 80)), true);
            fx_spawn(FX_BURST, vadd(spot_ch9_sprite_mote, V(0, 0, 80)), C3(1, 0.9f, 0.6f), 3);
            radio(WHO_BEING, "(The playful ones chime with delight. Where they gathered, a mote of light glows.)");
        }
        break;
    case PK_KEYCARD:
        game.cards++;
        sfx(SFX_BEEP, 1);
        message(fmt("ACCESS CARD %d / %d", game.cards, CARDS_ALL), C3(0.8f, 0.6f, 1));
        if (game.cards == 1) radio(WHO_LEO, "One card! The others are all out round the core, Sparky: the south ledge, the far side, and up above that.");
        if (game.cards >= CARDS_ALL) bridge_opens();
        break;
    default:
        sfx(SFX_PICKUP, 1);
        break;
    }
}

// ---------------------------------------------------------------- talking

void late_talk(npc_t *n)
{
    if (game.chapter >= 11) { part2_talk(n); return; }
    const char *id = n->id;
    line_t one = { WHO_NONE, "" };
    switch (game.chapter) {
    case 5:
        if (!strcmp(id, "Chief")) {
            if (game.ch5_phase == 0) {
                static const line_t l[] = {
                    { WHO_CHIEF, "Welcome, sky-travellers! We are simple people. Stone tools, our crops, our songs. Our home is your home." },
                    { WHO_CHIEF, "The forest to the north is full of wonders. Go, look! Only mind the spore-puffs. They sting." },
                };
                converse(l, 2, NULL);
            } else {
                static const line_t l[] = {
                    { WHO_CHIEF, "The little furry ones? They are shy, but they love moonberries more than anything." },
                    { WHO_CHIEF, "Moonberries grow at the top of the great tree, and on the tall rock beyond it, over the leaves. By the falls. On the rock in the lagoon. And on the spore-puffs' isle, north over the logs." },
                    { WHO_CHIEF, "And when you approach one: go slowly. Crouch low (Z). Quick paws frighten them." },
                };
                converse(l, 3, NULL);
            }
        } else if (!strncmp(id, "Villager", 8)) {
            static const char *lines[4] = {
                "You came down from the sky in a shiny seed! Can you go back up? Can I come?",
                "This is my best digging stick. I made it myself. Do you have a digging stick?",
                "The harvest was good this year. Have a turnip! ...Oh. You're a cat.",
                "The forest is that way. Past the big trees. You can't miss it. Well, you might. It's a forest.",
            };
            one = (line_t){ WHO_CHIEF, lines[(id[8] - '0') & 3] };
            converse(&one, 1, NULL);
        }
        break;
    case 6:
        if (!strcmp(id, "Leo")) one = (line_t){ WHO_LEO, "Go get 'em, Fluffernutter! Who's a good monster? You are! YES YOU ARE!" };
        else if (!strcmp(id, "Sparky")) one = (line_t){ WHO_SPARKY, "(I owe that little creature an apology. And possibly my life.)" };
        if (one.text[0]) converse(&one, 1, NULL);
        break;
    case 7:
        if (!strcmp(id, "EchoSparky")) {
            static const line_t l[] = {
                { WHO_ECHO, "I am you, Sparky. A Sparky who went west first, in another timeline. You made the right call... probably." },
                { WHO_ECHO, "The rifts drift back and forth. Watch them, count, then go. And don't stop on the narrow parts." },
            };
            converse(l, 2, NULL);
        } else if (!strcmp(id, "EchoLeo")) {
            static const line_t l[] = {
                { WHO_ECHO, "Hey. I'm Leo. From, like, a Tuesday that hasn't happened yet. The purple bubble makes you float!" },
                { WHO_ECHO, "Jump inside it and you'll drift right across the gap. Future me says it's fun. Future me is never wrong. Mostly." },
            };
            converse(l, 2, NULL);
        } else if (!strcmp(id, "EchoFluff")) {
            one = (line_t){ WHO_ECHO, "*a ghostly chirp that sounds like it came from a thousand years away... it points at the wormhole*" };
            converse(&one, 1, NULL);
        }
        break;
    case 8:
        if (!strcmp(id, "Scientist")) {
            if (game.pads_solved) {
                one = (line_t){ WHO_SCIENTIST, "Free at last. My research is yours, little genius. Use it well." };
                converse(&one, 1, NULL);
            } else {
                static const line_t l[] = {
                    { WHO_SCIENTIST, "Trapped... in the loop of my final moments. Help me, and my research is yours." },
                    { WHO_SCIENTIST, "A puzzle of quantum states: step onto a tile and it flips - and so do its neighbours. Light every tile to break the loop." },
                    { WHO_SCIENTIST, "(The tiles reset to how they began.)" },
                };
                converse(l, 3, ch8_reset_pads);
            }
        } else if (!strcmp(id, "Princess")) {
            if (game.princess_wave == 0) {
                static const line_t l[] = {
                    { WHO_PRINCESS, "I am frozen in a moment of triumph and defeat. A thousand years I have stood my last stand." },
                    { WHO_PRINCESS, "Show me your courage, small one, and I will show you the hidden arsenal of my people. Face the wraiths of my final battle!" },
                };
                converse(l, 2, princess_wave_1);
            } else {
                one = (line_t){ WHO_PRINCESS, game.princess_wave > PRINCESS_WAVES ? "Your bravery honours my memory. Go now, with my key, and my thanks." : "Fight! They will not wait for you!" };
                converse(&one, 1, NULL);
            }
        } else if (!strncmp(id, "Riddle", 6)) {
            int i = id[6] - '0';
            if (game.riddles & (1 << i)) i += 3;   // (its second)
            if (game.riddles & (1 << i)) {
                one = (line_t){ WHO_BEING, "(The stone hums contentedly. It has been answered.)" };
                converse(&one, 1, NULL);
            } else {
                ch8_riddle(i);
            }
        }
        break;
    case 9: {
        static const char *hints[4] = {
            "(The being pulses pink and blue. Small, playful lights dart round the island behind it. They want to be chased.)",
            "(It glows a slow upward gold: something waits at the top of the crystal spire. The moving crystals will carry you.)",
            "(It shimmers like a beam of light rising. Step into the beams to the west and ride them up to the island in the sky.)",
            "(It turns the colour of warm stone and points south: the temple in the crystal cavern, sealed until five motes return. East past the spire, and south-west, where it is dark, are the hardest.)",
        };
        if (!strncmp(id, "Being", 5)) {
            one = (line_t){ WHO_BEING, hints[(id[5] - '0') & 3] };
            converse(&one, 1, NULL);
        }
        break;
    }
    case 10:
        if (!strcmp(id, "Leo")) one = (line_t){ WHO_LEO, "We'll find a way out of this, Sparky. We always do. ...Is that panel supposed to be sparking?" };
        else if (!strcmp(id, "Fluff")) one = (line_t){ WHO_FLUFF, "*an unusually low, rumbling chirp. He is staring at the force field.*" };
        if (one.text[0]) converse(&one, 1, NULL);
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------- goals

static void fluff_runs(void)
{
    int f = find_npc("Fluff");
    if (f >= 0) {
        fx_spawn(FX_POOF, npcs[f].pos, C3(1, 0.9f, 0.8f), 1);
        npc_set_pos(&npcs[f], spot_ch5_fluff[0]);
    }
    message("FIND 5 MOONBERRIES - ASK THE CHIEF", C3(1, 0.85f, 0.3f));
}

static const line_t ch10_end[] = {
    { WHO_NONE, "Sparky's paws flew across the console. The giant laser shuddered, flickered through every colour of the spectrum... and went dark." },
    { WHO_LEO, "What about him?" },
    { WHO_SPARKY, "Let him keep his station, Leo. He has a great deal to think about. So do I." },
    { WHO_PROFESSOR, "Ah. Sparky? About switching that off. The laser was also... holding the station together. You may wish to run." },
};

// and the way out, with the whole place falling down
static void ch10_escape(void)
{
    game.ch10_phase = 4;
    game.p2_timer = 70;
    activate_goal("Dock");
    music_play(MUS_EMERGENCY);
    sfx(SFX_ALARM, 1);
    shake_all(16);
    message("RUN! BACK TO THE SHIP!", C3(1, 0.4f, 0.3f));
    for (int i = 0; i < 3; i++) {
        enemy_t *e = spawn_enemy(i == 1 ? EN_GUNNER : EN_ROBOT, V(400 + i * 700.f, i % 2 ? 300 : -200, 0), 0, BRUTE_ROBOT);
        if (e) { e->aggro = 1500; e->leash = 0; }
    }
}

void late_goal(goal_t *g)
{
    if (game.chapter >= 11) { part2_goal(g); return; }
    const char *id = g->id;
    if (game.chapter == 5 && !strcmp(id, "Forest")) {
        game.ch5_phase = 1;
        static const line_t l[] = {
            { WHO_LEO, "Look at this little guy, Sparky! Isn't he adorable?" },
            { WHO_SPARKY, "(Small. Furry. Moving. Every instinct I have says: stalk it, play with it... then eat it.)" },
            { WHO_SPARKY, "Leo, put that thing down. It's prey, not a pet." },
            { WHO_LEO, "Prey?! You're not thinking of... you wouldn't EAT him, would you?" },
            { WHO_SPARKY, "It's my nature, Leo. I can't help it." },
            { WHO_LEO, "Well, I'm calling him Fluffernutter. And he's coming with us." },
            { WHO_FLUFF, "*EEEEEP!*" },
            { WHO_LEO, "You scared him! He ran off toward the village... Sparky, please. Find something he likes, and be gentle." },
        };
        converse(l, LN(l), fluff_runs);
    } else if (game.chapter == 5 && !strcmp(id, "Ship")) {
        static const line_t l[] = {
            { WHO_SPARKY, "All right. A compromise. He can stay, as long as he's kept away from the sensitive areas of the ship." },
            { WHO_LEO, "I'll watch over him, I promise. He won't get in your way." },
            { WHO_FLUFF, "*chirp!*" },
            { WHO_SPARKY, "...And no chewing the wiring." },
        };
        converse(l, LN(l), chapter_won);
    } else if (game.chapter == 7 && !strcmp(id, "Core")) {
        static const line_t l[] = {
            { WHO_NONE, "The three shards rose and spun together, and the heart of the Labyrinth opened like an eye." },
            { WHO_NONE, "Inside: a chamber suspended in a timeless void, and at its centre a holographic interface projecting ancient symbols and cryptic riddles." },
            { WHO_SPARKY, "Leo... I think the Labyrinth wants to test us." },
        };
        converse(l, LN(l), chapter_won);
    } else if (game.chapter == 9 && !strcmp(id, "Temple")) {
        static const line_t l[] = {
            { WHO_ENTITY, "Travellers. You are part of the cosmic dance, and your journey has brought you here to learn and grow." },
            { WHO_ENTITY, "Every living thing is connected: the cat, the human, the small furry one, the stars. Embrace the unknown, and you will find your true selves." },
            { WHO_SPARKY, "Thank you. I... think I understand. Or I'm starting to." },
            { WHO_LEO, "I understood about half. Which, for me, is a personal best." },
            { WHO_FLUFF, "*a chirp of pure, uncomplicated joy*" },
        };
        converse(l, LN(l), chapter_won);
    } else if (game.chapter == 10 && !strcmp(id, "Console")) {
        converse(ch10_end, LN(ch10_end), ch10_escape);
    } else if (game.chapter == 10 && !strcmp(id, "Dock")) {
        game.p2_timer = -1;
        static const line_t l[] = {
            { WHO_LEO, "Go go go go GO! Is everyone in? Fluffernutter? SPARKY, WHY ARE YOU GOING BACK FOR A FISH?" },
            { WHO_SPARKY, "It was a good fish." },
        };
        converse(l, LN(l), chapter_won);
    }
}

// ---------------------------------------------------------------- fights

static const line_t ch6_after[] = {
    { WHO_LEO, "Let's get out of here, Sparky!" },
    { WHO_SPARKY, "You don't have to tell me twice!" },
    { WHO_SPARKY, "You saved us, little buddy. I guess you're not just prey after all." },
    { WHO_FLUFF, "*happy chirp, snuggling against Leo*" },
    { WHO_LEO, "You're a hero, Fluffernutter. A true friend." },
};
static void ch6_shrinks(void)
{
    fx_spawn(FX_POOF, player.body.pos, C3(1, 0.95f, 0.8f), 3);
    converse(ch6_after, LN(ch6_after), chapter_won);
}

void late_ambush_beaten(const char *id)
{
    if (game.chapter >= 11) { part2_ambush_beaten(id); return; }
    if (!strcmp(id, "Isle")) spawn_pickup(PK_BERRY, V(1500, 4850, 90), true);
    else if (!strcmp(id, "Scouts")) {
        activate_goal("Ship");
        radio(WHO_LEO, "And stay off our planet! ...It's not our planet. Stay off THEIR planet!");
    } else if (!strcmp(id, "Echoes")) spawn_pickup(PK_SHARD, V(6000, 6050, 90), true);
    else if (!strcmp(id, "Shadows")) spawn_pickup(PK_MOTE, V(-2950, -2350, 110), true);
    else if (!strcmp(id, "Temple")) {
        if (game.motes >= MOTES_ALL) activate_goal("Temple");
        else radio(WHO_SPARKY, "The temple's clear. But it's still sealed, till we've all five motes.");
    } else if (!strcmp(id, "Hall")) radio(WHO_LEO, "I hit one! With the soup! Sparky, did you see?");

}

static void princess_key(void) {}

static void console_on(void)
{
    activate_goal("Console");
    music_play(MUS_STATION);
    message("DISABLE THE LASER TRAP!", C3(0.8f, 0.6f, 1));
}

void late_enemy_killed(enemy_t *e)
{
    if (game.chapter >= 11) { part2_enemy_killed(e); return; }
    if (game.chapter == 6) {
        if (foes_left() > 0) return;
        if (game.ch6_wave < 6) {
            sfx(SFX_ROAR, 0.7f);
            ch6_start_wave(game.ch6_wave + 1);
            return;
        }
        static const line_t l[] = {
            { WHO_CAPTAIN, "This isn't over! I'll be back, you overgrown dust bunny! ARRR-ROOOOO!" },
            { WHO_NONE, "The pirate leader's once-mighty crew was a whimpering, cowering handful, their ship a smoking ruin. With a triumphant roar, Fluffernutter returned to his normal form." },
        };
        converse(l, 2, ch6_shrinks);
        return;
    }
    if (game.chapter == 8) {
        if (e->type == EN_GUARDIAN) {
            static const line_t l[] = {
                { WHO_GUARDIAN, "Enough. We have not seen your like in eons." },
                { WHO_GUARDIAN, "You have proven yourselves worthy of the Labyrinth's secrets. Go forth with our blessing." },
                { WHO_NONE, "Ahead of them, at the very heart of the Labyrinth, a shimmering wormhole opened. Its surface rippled with colours beyond the visible spectrum." },
            };
            converse(l, 3, chapter_won);
            return;
        }
        if (game.princess_wave >= 1 && game.princess_wave <= PRINCESS_WAVES) {
            if (foes_left() == 0) {
                if (game.princess_wave < PRINCESS_WAVES) {
                    message("THE WRAITHS RETURN!", C3(1, 0.85f, 0.3f));
                    ch8_princess_wave(game.princess_wave + 1);
                } else {
                    game.princess_wave = PRINCESS_WAVES + 1;
                    sfx(SFX_OBJECTIVE, 1);
                    spawn_pickup(PK_KEY, vadd(spot_ch8_arena, V(0, 0, 100)), true);
                    static const line_t l[] = { { WHO_PRINCESS, "Well fought! The arsenal of my people opens to you - and with it, my key." } };
                    converse(l, 1, princess_key);
                }
            }
        }
    }
    if (game.chapter == 10) {
        if (e->type == EN_PROFESSOR) {
            game.ch10_phase = 3;
            // his guards power down with him
            for (int i = 0; i < MAX_ENEMIES; i++)
                if (enemies[i].alive && !enemies[i].dead && enemies[i].type == EN_ROBOT) enemy_take_hit(&enemies[i], 99, enemies[i].body.pos, false);
            static const line_t l[] = {
                { WHO_PROFESSOR, "Impossible... beaten by my own student. And a man holding soup." },
                { WHO_SPARKY, "You taught me to ask questions, Professor. You just stopped listening to the answers." },
                { WHO_PROFESSOR, "...Perhaps I did. Go, then. The console. Before I change my mind." },
            };
            converse(l, 3, console_on);
        } else if (e->type == EN_ROBOT) {
            game.guards_down++;
        }
    }
}

// ---------------------------------------------------------------- objectives

const char *late_objective(void)
{
    if (game.chapter >= 11) return part2_objective();
    switch (game.chapter) {
    case 5:
        switch (game.ch5_phase) {
        case 0: return "EXPLORE THE FOREST TO THE NORTH";
        case 1: return fmt("FIND MOONBERRIES: %d / %d", game.berries, BERRIES_ALL);
        case 2: return game.trials ? fmt("SNEAK UP AGAIN (HOLD Z): %d / 3", game.trials) : "SNEAK UP ON FLUFFERNUTTER (HOLD Z)";
        default: return ambush_beaten("Scouts") ? "BACK TO THE SHIP" : "CLEAR THE WAY TO THE SHIP";
        }
    case 6:
        if (game.ch6_wave == 0) return "";
        if (game.ch6_wave < 6) return fmt("SMASH THE PIRATES: %d LEFT", foes_left());
        return "DEFEAT CAPTAIN CROTCH SNIFFER";
    case 7:
        return game.shards < SHARDS_ALL ? fmt("FIND THE TIME SHARDS: %d / %d", game.shards, SHARDS_ALL) : "ENTER THE HEART OF THE LABYRINTH";
    case 8:
        if (game.keys < KEYS_ALL) return fmt("COMPLETE THE TRIALS: KEYS %d / %d", game.keys, KEYS_ALL);
        return game.guardian_up ? "DEFEAT THE GUARDIAN" : "RETURN TO THE HUB";
    case 9:
        return game.motes < MOTES_ALL ? fmt("GATHER MOTES OF LIGHT: %d / %d", game.motes, MOTES_ALL) : "ENTER THE TEMPLE";
    case 10:
        switch (game.ch10_phase) {
        case 0: return "REWIRE THE CELL'S LOCK (HOLD B)";
        case 4: return "RUN TO THE CELL BLOCK!";
        case 1: return game.cards < CARDS_ALL ? fmt("FIND THE ACCESS CARDS: %d / %d", game.cards, CARDS_ALL) : "GET TO THE BRIDGE";
        case 2: return "DEFEAT PROFESSOR WHISKERTRON";
        default: return "DISABLE THE LASER TRAP";
        }
    default:
        return "";
    }
}

// The game, as the Unreal version's ASparkyGameMode ran it: the title, story pages, the chapters
// and their scripts (what each NPC says, what each pickup unlocks, when a chapter is won),
// dialog, the pause menu, music. Chapters 5-10 are in chapters.c; their worlds in levels.c.

#include <stdarg.h>
#include <stdio.h>
#include "game.h"

game_t game;

const char *fmt(const char *f, ...)
{
    static char bufs[6][LINE_LEN];
    static int n;
    char *b = bufs[n++ % 6];
    va_list ap;
    va_start(ap, f);
    vsnprintf(b, LINE_LEN, f, ap);
    va_end(ap);
    return b;
}

static int hash_id(const char *s)
{
    unsigned h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return (int)(h % 4);
}

static void set_state(gstate_t s)
{
    game.state = s;
    game.state_time = 0;
    game.menu_index = 0;
    music_volume(s == GS_PAUSED ? 0.35f : 1);
}

// ---------------------------------------------------------------- dialog

void converse(const line_t *lines, int n, void (*then)(void))
{
    if (n <= 0) { if (then) then(); return; }
    n = mini(n, MAX_CONVO);
    for (int i = 0; i < n; i++) {
        game.convo[i].who = lines[i].who;
        strncpy(game.convo_text[i], lines[i].text, LINE_LEN - 1);
        game.convo_text[i][LINE_LEN - 1] = 0;
        game.convo[i].text = game.convo_text[i];
    }
    game.convo_n = n;
    game.convo_i = 0;
    game.convo_time = 0;
    game.convo_then = then;
    set_state(GS_CUTSCENE);
    sfx(SFX_TALK, 0.6f);
}

static void advance_convo(void)
{
    game.convo_i++;
    game.convo_time = 0;
    if (game.convo_i < game.convo_n) { sfx(SFX_TALK, 0.6f); return; }
    game.convo_n = 0;
    set_state(GS_PLAYING);
    void (*then)(void) = game.convo_then;
    game.convo_then = NULL;
    if (then) then();
}

void ask(who_t who, const char *question, const char *const *options, int n, void (*then)(int))
{
    game.q_who = who;
    strncpy(game.q_text, question, LINE_LEN - 1);
    game.q_n = mini(n, 4);
    for (int i = 0; i < game.q_n; i++) game.q_opts[i] = options[i];
    game.q_choice = 0;
    game.q_then = then;
    set_state(GS_QUESTION);
    sfx(SFX_TALK, 0.6f);
}

void radio(who_t who, const char *text)
{
    if (game.radio_n >= 8) return;
    game.radio_queue[game.radio_n].who = who;
    strncpy(game.radio_queue_text[game.radio_n], text, LINE_LEN - 1);
    game.radio_queue_text[game.radio_n][LINE_LEN - 1] = 0;
    game.radio_n++;
}

void message(const char *text, col3 color)
{
    strncpy(game.message, text, sizeof game.message - 1);
    game.message[sizeof game.message - 1] = 0;
    game.message_color = color;
    game.message_time = 2.8f;
}

static void tick_dialog(float dt)
{
    game.radio_time = maxf(0, game.radio_time - dt);
    if (game.radio_time <= 0 && game.radio_n > 0) {
        game.radio_line.who = game.radio_queue[0].who;
        strcpy(game.radio_text, game.radio_queue_text[0]);
        game.radio_line.text = game.radio_text;
        for (int i = 1; i < game.radio_n; i++) {
            game.radio_queue[i - 1] = game.radio_queue[i];
            strcpy(game.radio_queue_text[i - 1], game.radio_queue_text[i]);
        }
        game.radio_n--;
        game.radio_time = clampf(1.8f + strlen(game.radio_text) * 0.055f, 3, 8);
        sfx(SFX_TALK, 0.5f);
    }
}

// ---------------------------------------------------------------- chapters

static level_setup_t setup;

static void clear_chapter(void)
{
    rspq_wait();
    ride_end();
    sound_engine(0, 1);
    actors_clear();
    memset(enemies, 0, sizeof enemies);
    part2_clear();
    w_free();
    rig_clear_cache();
    game.boss = -1;
    game.convo_n = 0;
    game.radio_n = 0;
    game.radio_time = 0;
    game.message_time = 0;
    game.float_amount = 0;
}

static void build_chapter(int n)
{
    w_begin();
    rig_build(&player.rig, CR_SPARKY, 0);   // (the cache was cleared)
    player.rig.base_z = -player.body.half;
    setup = levels_build(n);
    w_commit();
    game.catnip_total = 0;
    for (int i = 0; i < MAX_PICKUPS; i++) game.catnip_total += pickups[i].alive && pickups[i].type == PK_CATNIP;
    player_reset_for_chapter();
    player_set_gravity(theme.gravity);
    vec3 start = setup.start;
#ifdef DEV_SPAWN
    {
        static const float at[3] = { DEV_SPAWN };
        start = V(at[0], at[1], at[2]);
    }
#endif
    player_place(start, setup.yaw);
    player_set_checkpoint(start, setup.yaw);
    if (n >= 11) part2_placed();
    coop_chapter_start();
#ifdef DEV_HAT
    player_set_hat(true);
#endif
}

static void go_to_title(void);

static void start_chapter(int n, bool with_story)
{
    clear_chapter();
    game.chapter = n;
    game.chapter_time = 0;
    game.catnip = 0;
    game.lives = 9;
    game.down_timer = 0;
    game.styro = game.supplies = 0;
    game.hat = game.drive_part = game.met_elder = false;
    game.wave = 0;
    game.tickets = 0;
    game.cage_shut = false;
    game.wave_delay = 0;
    game.pods_left = PODS_ALL;
    game.laser_timer = 6;
    game.hyper_time = -1;
    game.captain_taunt = 25;
    game.oxygen = 1;
    game.repairs = 0;
    game.leo_report = 0;
    game.crisis_time = 0;
    game.crisis_on = false;
    game.new_record = false;
    late_reset();
    build_chapter(n);
    player_attract(false, V(0, 0, 0), 0);
    music_play(MUS_NONE);
    if (with_story) {
        const story_chapter_t *s = story_get(n);
        game.pages = s->intro;
        game.page_count = s->intro_n;
        game.page = 0;
        game.after = AFTER_PLAY;
        set_state(GS_STORY);
    } else {
        extern void begin_play_chapter(void);
        begin_play_chapter();
    }
}

static void crisis_on(void) { game.crisis_on = true; }

static const line_t ch3_intro[] = {
    { WHO_CAPTAIN, "Arrr-ROOO! This be Captain Crotch Sniffer! Hand over yer ship! It's nicer than mine!" },
    { WHO_SPARKY, "Not today. Leo, keep their ship busy. I'll knock their boarding pods off our hull." },
    { WHO_LEO, "On it! ...Which one's the fire button?" },
    { WHO_SPARKY, "Ground-pound the clamp on top of each pod, twice. Z in the air. They'll keep on coming till it's off, so be quick!" },
};
static const line_t ch4_intro[] = {
    { WHO_SPARKY, "Mrrrow?! What's happening, Leo?" },
    { WHO_LEO, "I don't know, Sparky! Everything was fine, and then these alarms started going off!" },
    { WHO_SPARKY, "The ship was damaged in the battle and we didn't notice. The climate control module... we'll lose oxygen, gravity, and warmth." },
    { WHO_SPARKY, "My welder. It's on the shelf above my bed. Leo - keep an eye on the oxygen levels!" },
};

static void ch2_start_wave(int n);

void begin_play_chapter(void)
{
    set_state(GS_PLAYING);
    music_play(setup.music);
    sfx(SFX_CHAPTERSTART, 1);
    message(fmt("CHAPTER %d: %s", game.chapter, story_get(game.chapter)->title), C3(1, 0.85f, 0.3f));
    switch (game.chapter) {
    case 1:
        radio(WHO_LEO, "Whoa. Sparky, look at the hats on those guys.");
        radio(WHO_SPARKY, "Fascinating. Let's find whoever's in charge. The big building, straight ahead.");
        break;
    case 2:
#ifdef DEV_WAVE
        // dev: straight into the cage at round N
        game.cage_shut = true;
        player_place(V(-600, 0, 90), 0);
        player_set_checkpoint(V(-600, 0, 90), 0);
        for (int i = 0; i < MAX_GOALS; i++) goals[i].active = false;
        ch2_start_wave(clampi(DEV_WAVE, 1, CAGE_ROUNDS));
        break;
#endif
        radio(WHO_CROWD, "TONIGHT! IN THE CAGE! THE TOUGHEST CAT IN CHINATOWN! THREE FIGHT TICKETS TO GET IN!");
        radio(WHO_SPARKY, "(Years ago. Hiding in plain sight. Three tickets... and the roof gangs have them all. Up the fire escapes, then.)");
        break;
    case 3:
        converse(ch3_intro, 4, NULL);
        break;
    case 4:
        sfx(SFX_ALARM, 1);
        converse(ch4_intro, 4, crisis_on);
        break;
    default:
        late_begin();
        break;
    }
}

void chapter_won(void)
{
    int c = game.chapter;
    settings.reached = maxi(settings.reached, mini(c + 1, NUM_CHAPTERS));
    // records: the most catnip, and the fastest time
    int secs = (int)game.chapter_time;
    if (game.catnip > settings.best_catnip[c - 1]) { settings.best_catnip[c - 1] = game.catnip; game.new_record = true; }
    if (game.catnip_total > 0 && game.catnip >= game.catnip_total) settings.all_catnip |= 1 << (c - 1);
    if (!settings.best_time[c - 1] || secs < settings.best_time[c - 1]) { settings.best_time[c - 1] = maxi(1, secs); game.new_record = true; }
    save_write();
    music_play(MUS_NONE);
    sfx(SFX_CHAPTERCOMPLETE, 1);
    player_cinematic(false, V(0, 0, 0), V(0, 0, 0));
    set_state(GS_CLEAR);
}

static void go_to_title(void)
{
    clear_chapter();
    game.chapter = 1;
    build_chapter(1);
    player_attract(true, V(3500, 0, 0), 3800);
    game.select_chapter = settings.reached;
    music_play(MUS_TITLE);
    set_state(GS_TITLE);
}

void activate_goal(const char *id)
{
    for (int i = 0; i < MAX_GOALS; i++)
        if (goals[i].alive && !strcmp(goals[i].id, id)) goals[i].active = true;
}

int foes_left(void)
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++) n += enemies[i].alive && !enemies[i].dead;
    return n;
}

// chapter 2: fighters inside the cage (alley cats left behind in the alley don't hold up the rounds)
static int cage_foes(void)
{
    int n = 0;
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].alive && !enemies[i].dead && vlen2d(enemies[i].body.pos) < 1100) n++;
    return n;
}

// ---------------------------------------------------------------- menus

typedef enum { IT_START, IT_CHAPTER, IT_COOP, IT_SWAP, IT_MUSIC, IT_RESUME, IT_RESTART, IT_TO_TITLE, IT_RETRY } item_t;

static int items(item_t *out)
{
    int n = 0;
    switch (game.state) {
    case GS_TITLE: out[n++] = IT_START; out[n++] = IT_CHAPTER; out[n++] = IT_COOP; out[n++] = IT_MUSIC; break;
    case GS_PAUSED: out[n++] = IT_RESUME; out[n++] = IT_RESTART; out[n++] = IT_COOP; if (coop_active()) out[n++] = IT_SWAP; out[n++] = IT_MUSIC; out[n++] = IT_TO_TITLE; break;
    case GS_GAMEOVER: out[n++] = IT_RETRY; out[n++] = IT_TO_TITLE; break;
    default: break;
    }
    return n;
}

int menu_items(const char **labels)
{
    item_t it[8];
    int n = items(it);
    for (int i = 0; i < n; i++) {
        switch (it[i]) {
        case IT_START: labels[i] = "NEW GAME"; break;
        case IT_CHAPTER: labels[i] = fmt("< CHAPTER %d >", game.select_chapter); break;
        case IT_COOP: labels[i] = !coop.on ? "2 PLAYERS: OFF" : input_plugged_port(1) || coop_driving() ? "2 PLAYERS: ON" : "2 PLAYERS: NO PAD 2"; break;
        case IT_SWAP: labels[i] = coop.swap ? "P1: LEO  P2: SPARKY" : "P1: SPARKY  P2: LEO"; break;
        case IT_MUSIC: labels[i] = settings.music ? "MUSIC: ON" : "MUSIC: OFF"; break;
        case IT_RESUME: labels[i] = "RESUME"; break;
        case IT_RESTART: labels[i] = "RESTART CHAPTER"; break;
        case IT_TO_TITLE: labels[i] = "QUIT TO TITLE"; break;
        case IT_RETRY: labels[i] = "TRY AGAIN"; break;
        }
    }
    return n;
}

bool menu_on_chapter(void)
{
    item_t it[8];
    int n = items(it);
    return game.menu_index < n && it[game.menu_index] == IT_CHAPTER;
}

static void toggle_pause(void)
{
    if (game.state == GS_PLAYING) { set_state(GS_PAUSED); sfx(SFX_PAUSE, 1); }
    else if (game.state == GS_PAUSED) { set_state(GS_PLAYING); sfx(SFX_PAUSE, 1); }
}

// A new game, or the chapter picked on the title: with two players, they choose who's who first
static void begin_at(int chapter)
{
    if (!coop_active()) { start_chapter(chapter, true); return; }
    game.pick_chapter = chapter;
    game.pick[0] = coop.swap;
    game.pick[1] = !coop.swap;
    game.picked[0] = game.picked[1] = false;
    game.pick_clash = 0;
    set_state(GS_SELECT);
}

// Choosing who's who: each with their own pad moves between Sparky and Leo, A settles it (B takes
// that back, or goes back to the title). Nobody can have the one that's taken.
static void select_input(const controls_t *const pads[2], float dt)
{
    game.pick_clash = maxf(0, game.pick_clash - dt);
    if (!coop_active()) { set_state(GS_TITLE); return; }   // (pad 2 came out)
    if (game.state_time < 0.3f) return;
    for (int i = 0; i < 2; i++) {
        const controls_t *c = pads[i];
        if (c->back) {
            sfx(SFX_MENUMOVE, 1);
            if (!game.picked[i]) { set_state(GS_TITLE); return; }
            game.picked[i] = false;
        } else if (c->confirm && !game.picked[i]) {
            if (game.picked[!i] && game.pick[!i] == game.pick[i]) {
                game.pick_clash = 0.8f;
                sfx(SFX_WRONG, 0.7f);
            } else {
                game.picked[i] = true;
                sfx(game.pick[i] ? SFX_TALK : SFX_MEOW, 1);
            }
        } else if ((c->menu_dir == 3 || c->menu_dir == 4) && !game.picked[i] && game.pick[i] != (c->menu_dir == 4)) {
            game.pick[i] = c->menu_dir == 4;
            sfx(SFX_MENUMOVE, 1);
        }
    }
    if (game.picked[0] && game.picked[1]) {
        coop.swap = game.pick[0] == 1;
        sfx(SFX_MENUSELECT, 1);
        start_chapter(game.pick_chapter, true);
    }
}

static void menu_select(int index)
{
    item_t it[8];
    int n = items(it);
    if (index < 0 || index >= n) return;
    sfx(SFX_MENUSELECT, 1);
    switch (it[index]) {
    case IT_START: begin_at(1); break;
    case IT_CHAPTER: begin_at(game.select_chapter); break;
    case IT_COOP: coop_set(!coop.on); break;
    case IT_SWAP: coop.swap = !coop.swap; break;
    case IT_MUSIC:
        settings.music = !settings.music;
        music_enable(settings.music);
        save_write();
        break;
    case IT_RESUME: toggle_pause(); break;
    case IT_RESTART:
    case IT_RETRY: start_chapter(game.chapter, false); break;
    case IT_TO_TITLE: go_to_title(); break;
    }
}

static void menu_input(const controls_t *c)
{
    switch (game.state) {
    case GS_TITLE:
    case GS_PAUSED:
    case GS_GAMEOVER: {
        item_t it[8];
        int n = items(it);
        if (game.state == GS_PAUSED && (c->start || c->back)) { toggle_pause(); return; }
        if (c->menu_dir == 1 || c->menu_dir == 2) {
            game.menu_index = (game.menu_index + (c->menu_dir == 1 ? -1 : 1) + n) % n;
            sfx(SFX_MENUMOVE, 1);
        }
        if ((c->menu_dir == 3 || c->menu_dir == 4) && game.menu_index < n && it[game.menu_index] == IT_CHAPTER) {
            game.select_chapter = clampi(game.select_chapter + (c->menu_dir == 3 ? -1 : 1), 1, settings.reached);
            sfx(SFX_MENUMOVE, 1);
        }
        if (c->confirm && game.state_time > 0.3f) menu_select(game.menu_index);
        break;
    }
    case GS_STORY: {
        bool press = c->confirm || c->back;
        int len = game.page < game.page_count ? (int)strlen(game.pages[game.page].text) : 0;
        if (press && game.state_time * 70 < len) game.state_time = 1000;   // first press: finish typing the page
        else if (press && game.state_time > 0.25f) {
            game.state_time = 0;
            sfx(SFX_MENUMOVE, 1);
            if (++game.page >= game.page_count) {
                switch (game.after) {
                case AFTER_PLAY: begin_play_chapter(); break;
                case AFTER_NEXT:
                    if (game.chapter < NUM_CHAPTERS) start_chapter(game.chapter + 1, true);
                    else { set_state(GS_END); music_play(MUS_TITLE); }
                    break;
                case AFTER_END: set_state(GS_END); break;
                }
            }
        }
        break;
    }
    case GS_CUTSCENE: {
        bool press = c->confirm || c->back;
        if (game.convo_i >= game.convo_n) break;
        int len = strlen(game.convo[game.convo_i].text);
        if (press && game.convo_time * 60 < len && game.convo_time > 0.1f) game.convo_time = 1000;   // first press: finish typing
        else if (press && game.convo_time > 0.25f) advance_convo();
        break;
    }
    case GS_QUESTION:
        if (c->menu_dir == 1 || c->menu_dir == 2) {
            game.q_choice = (game.q_choice + (c->menu_dir == 1 ? -1 : 1) + game.q_n) % game.q_n;
            sfx(SFX_MENUMOVE, 1);
        }
        if (c->confirm && game.state_time > 0.6f) {
            set_state(GS_PLAYING);
            void (*then)(int) = game.q_then;
            game.q_then = NULL;
            if (then) then(game.q_choice);
        }
        break;
    case GS_CLEAR:
        if ((c->confirm || c->back) && game.state_time > 1.5f) {
            const story_chapter_t *s = story_get(game.chapter);
            game.pages = s->outro;
            game.page_count = s->outro_n;
            game.page = 0;
            game.after = AFTER_NEXT;
            set_state(GS_STORY);
        }
        break;
    case GS_END:
        if ((c->confirm || c->back) && game.state_time > 2) go_to_title();
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------- world events

void on_checkpoint(void)
{
    sfx(SFX_CHECKPOINT, 1);
    message("CHECKPOINT", C3(0.4f, 0.9f, 1));
    player_heal(MAX_HEALTH);
    if (!coop.down) coop.health = MAX_HEALTH;   // (and Leo)
}

void on_player_down(void)
{
    game.lives--;
    game.down_timer = 2.2f;
    message(game.lives > 0 ? fmt("ONE OF NINE LIVES GONE! %d LEFT", game.lives) : "OUT OF LIVES!", C3(1, 0.4f, 0.3f));
}

void on_fell(void)
{
    if (player.down) return;
    if (game.chapter >= 11 && riding()) { part2_fell(); return; }
    vec3 at = player.body.pos;
    if (game.chapter == 1) {
        fx_spawn(FX_SPLASH, V(at.x, at.y, theme.kill_z + 60), C3(1, 0.3f, 0.5f), 1.5f);
        sfx(SFX_SPLASH, 1);
        radio(WHO_LEO, "Careful, Sparky! That bog is all cranberry jelly!");
    } else if (game.chapter == 3) {
        radio(WHO_LEO, "Sparky! You floated off into space! ...Okay, I pulled you back in with the tractor thingy.");
    } else if (game.chapter == 5) {
        fx_spawn(FX_SPLASH, V(at.x, at.y, theme.kill_z + 60), C3(0.5f, 0.8f, 1), 1.5f);
        sfx(SFX_SPLASH, 1);
    }
    player_fell_out();
}

static void ship_goal_on(void)
{
    radio(WHO_LEO, "That's everything! Let's get back to the ship, Sparky.");
    activate_goal("Ship");
}

static void ch1_pickup(pickup_t *p)
{
    switch (p->type) {
    case PK_STYRO:
        game.styro++;
        sfx(SFX_STYRO, 1);
        message(fmt("STYROFOAM %d / %d", game.styro, STYRO_ALL), C3(1, 1, 0.95f));
        if (game.styro == STYRO_ALL)
            radio(WHO_SPARKY, game.met_elder ? "Eight blocks. Now, back to the elder. Time for some engineering." : "Eight blocks of styrofoam. Everyone here seems to want hats... I should find whoever's in charge.");
        else if (game.styro == 1 && !game.met_elder)
            radio(WHO_LEO, "Styrofoam? What do you want with that, Sparky?");
        break;
    case PK_PEANUTBUTTER: case PK_CATFOOD: case PK_TANG: case PK_SOUP: case PK_DRIVEPART:
        sfx(SFX_PICKUP, 1);
        if (p->type == PK_DRIVEPART) {
            game.drive_part = true;
            message("GOT THE ATOM CRUNCH DRIVE PART!", C3(0.4f, 1, 1));
        } else {
            game.supplies |= 1 << (p->type - PK_PEANUTBUTTER);
            message(fmt("GOT %s!", pickup_name(p->type)), C3(1, 0.85f, 0.3f));
            if (p->type == PK_SOUP) radio(WHO_LEO, "Soup! Oh, thank goodness.");
            else if (p->type == PK_PEANUTBUTTER) radio(WHO_SPARKY, "Peanut butter. For the power plant, naturally.");
        }
        if (game.drive_part && game.supplies == 15) ship_goal_on();
        break;
    default:
        break;
    }
}

void on_pickup(pickup_t *p)
{
    switch (p->type) {
    case PK_CATNIP:
        game.catnip++;
        sfx(SFX_CATNIP, 0.6f);
        if (game.catnip % 15 == 0) {
            // a paw back: to whoever's lower (in co-op)
            if (coop_driving() && !coop.down && coop.health < player.health) coop.health++;
            else player_heal(1);
            sfx(SFX_PURR, 0.7f);
        }
        if (game.catnip % 50 == 0) {
            game.lives++;
            sfx(SFX_ONEUP, 1);
            message("EXTRA LIFE!", C3(0.5f, 1, 0.5f));
        }
        return;
    case PK_FISH:
        if (coop.picker == 1) coop.health = mini(MAX_HEALTH, coop.health + 2);   // (Leo ate it)
        else player_heal(2);
        sfx(SFX_PURR, 1);
        return;
    default:
        break;
    }
    if (game.chapter == 1) ch1_pickup(p);
    else if (game.chapter == 2) {
        sfx(SFX_PICKUP, 1);
        message(fmt("FIGHT TICKET %d / %d", ++game.tickets, TICKETS_ALL), C3(1, 0.85f, 0.3f));
        if (game.tickets >= TICKETS_ALL) {
            // the courtyard's gate rolls up
            for (int k = 0; k < MAX_MOVERS; k++)
                if (movers[k].alive && movers[k].gate) {
                    movers[k].alive = false;
                    shape_t *s = w_dynamic(movers[k].shape);
                    if (s) s->flags |= SF_OFF;
                }
            sfx(SFX_CLANG, 1);
            radio(WHO_CROWD, "We've got a full card, ladies and gentlemen! Open the gate!");
        }
    }
    else if (game.chapter >= 5) late_pickup(p);
    else if (p->type == PK_OXYGEN) {
        sfx(SFX_PICKUP, 1);
        game.oxygen = minf(1, game.oxygen + 0.12f);
        message("OXYGEN!", C3(0.5f, 0.9f, 1));
    }
    else if (p->type == PK_WELDER) {
        sfx(SFX_PICKUP, 1);
        player.welder = true;
        message("GOT THE WELDER!", C3(1, 0.85f, 0.3f));
        radio(WHO_SPARKY, "Seven conduits feed the climate module, two of them in the coolant shaft off the cargo bay. Hold B at each break to weld it. And grab any oxygen bottles you see!");
    }
}

static void feast_over(void);
static void cockpit_on(void);
static void early_ambush_beaten(const char *id)
{
    if (!strcmp(id, "Blobs")) spawn_pickup(PK_STYRO, V(-4500, 0, 110), true);
    else if (!strcmp(id, "Feast")) feast_over();
    else if (!strcmp(id, "Roof1")) spawn_pickup(PK_KEYCARD, V(-3300, 700, 1170), true);
    else if (!strcmp(id, "Roof2")) spawn_pickup(PK_KEYCARD, V(-4250, -650, 1270), true);
    else if (!strcmp(id, "Mate")) cockpit_on();
    else if (!strcmp(id, "Stow")) radio(WHO_LEO, "Was that pirates? In OUR engine room? Have they been there this whole time?!");
    else if (!strcmp(id, "Stow2")) {
        for (int i = 0; i < MAX_REPAIRS; i++) repairs[i].enabled = true;
        radio(WHO_SPARKY, "That's all of them. Now the module itself.");
    }
}

void on_ambush_beaten(const char *id)
{
    if (game.chapter >= 5) { late_ambush_beaten(id); return; }
    early_ambush_beaten(id);
}

static void young_leo_waits(void)
{
    int i = find_npc("YoungLeo");
    if (i >= 0) {
        npc_set_pos(&npcs[i], V(-1250, 0, 0));
        npcs[i].talk = true;   // (co-op: he's been riding along with player 2, and now has something to say)
    }
    message(i >= 0 && npcs[i].along ? "TALK TO THE KID! (B)" : "SOMEONE IS WAITING BY THE GATE", C3(1, 0.85f, 0.3f));
    for (int k = 0; k < MAX_MOVERS; k++)
        if (movers[k].alive && movers[k].gate) {
            movers[k].alive = false;
            shape_t *s = w_dynamic(movers[k].shape);
            if (s) s->flags |= SF_OFF;
        }
}

static const line_t ch2_win[] = {
    { WHO_CROWD, "SPARKY! SPARKY! SPARKY WINS!" },
    { WHO_SPARKY, "(Every night, a new challenger. Every night, the same hiding place.)" },
};

void on_enemy_killed(enemy_t *e)
{
    if (game.boss >= 0 && &enemies[game.boss] == e) game.boss = -1;
    if (frand() < 0.16f && game.chapter != 1 && e->type != EN_DRONE) spawn_pickup(PK_FISH, vadd(e->body.pos, V(0, 0, 10)), true);
    if (game.chapter >= 5) late_enemy_killed(e);
    if (game.chapter == 2 && game.cage_shut && cage_foes() == 0) {
        sfx(SFX_CHEER, 1);
        if (game.wave >= CAGE_ROUNDS) converse(ch2_win, 2, young_leo_waits);
        else {
            game.wave_delay = 2.5f;
            message("WAVE CLEARED!", C3(1, 0.85f, 0.3f));
        }
    }
}

// ---------------------------------------------------------------- chapter 1: talking

static const line_t elder_meet[] = {
    { WHO_ELDER, "Strangers! Welcome to Cranberry Plasma. You've arrived in time for the velcro party." },
    { WHO_SPARKY, "Thank you. We need parts for our atom crunch drive 6000. And cat food. And Tang." },
    { WHO_LEO, "And soup." },
    { WHO_ELDER, "Parts? Ha! Here, one's standing is the complexity and design of one's styrofoam hat. Only the high-hatted may trade." },
    { WHO_ELDER, "And you, little cat, have no hat at all." },
    { WHO_SPARKY, "(Leo... I believe I can design a hat that is both aesthetically pleasing and mechanically brilliant.)" },
    { WHO_SPARKY, "(I'll need eight blocks of styrofoam.)" },
    { WHO_ELDER, "Styrofoam? It blows all over. The old hat tower, the velcro hall, the hat hall, the bog, the floating rocks and higher still, jelly hill... and out west, where the blobs live." },
};
static const line_t elder_hat[] = {
    { WHO_ELDER, "By the great foam! Tiers! Gears! An ANTENNA! It is... it is higher than mine." },
    { WHO_ELDER, "Exalted one! Take the atom crunch part with our blessing. And the merchants' stalls are yours: take whatever you need." },
    { WHO_LEO, "Ha! Nice hat, Sparky." },
    { WHO_LEO, "Uh, Sparky? Something's coming up out of the bog. A lot of something. I think they smelled the food." },
};
static const line_t engineering[] = { { WHO_SPARKY, "Stand back, everyone. This calls for a little engineering." } };

#define LN(a) (int)(sizeof(a) / sizeof(a[0]))
static void objective_sound(void) { sfx(SFX_OBJECTIVE, 1); }
static void feast_on(void)
{
    ambush_arm("Feast");
    message("DEFEND THE PLAZA!", C3(1, 0.85f, 0.3f));
}
static void feast_over(void)
{
    for (int i = 0; i < MAX_PICKUPS; i++)
        if (pickups[i].alive && pickups[i].type != PK_CATNIP && pickups[i].type != PK_STYRO) pickups[i].active = true;
    radio(WHO_SPARKY, "That's the last of them. Now: the drive part and the supplies, before anything else gets hungry.");
    message("COLLECT THE DRIVE PART AND THE SUPPLIES!", C3(1, 0.85f, 0.3f));
}

static void craft_hat(void)
{
    game.hat = true;
    player_set_hat(true);
    fx_spawn(FX_BURST, vadd(player.body.pos, V(0, 0, 60)), C3(1, 1, 0.8f), 3);
    fx_spawn(FX_POOF, player.body.pos, WHITE, 2);
    sfx(SFX_HATCRAFT, 1);
    sfx(SFX_CHEER, 1);
    converse(elder_hat, LN(elder_hat), feast_on);
}

static void ch1_talk(npc_t *n)
{
    const char *id = n->id;
    line_t one = { WHO_LOCAL, "" };
    if (!strcmp(id, "Elder")) {
        if (!game.met_elder) {
            game.met_elder = true;
            converse(elder_meet, 8, objective_sound);
        } else if (game.styro < STYRO_ALL && !game.hat) {
            one = (line_t){ WHO_ELDER, fmt("Hat-less still, little cat? The hat tower, the velcro hall, my own hat hall, the bog, the floating rocks (all the way up), jelly hill, and the blobs' isle out west. You have %d of eight.", game.styro) };
            converse(&one, 1, NULL);
        } else if (!game.hat) {
            converse(engineering, 1, craft_hat);
        } else {
            if (!ambush_beaten("Feast")) one = (line_t){ WHO_ELDER, "The plaza, Exalted One! They're eating the BUNTING!" };
            else one = (line_t){ WHO_ELDER, game.drive_part && game.supplies == 15 ? "Your ship awaits, Exalted One. Will you not stay for the feast? ...Another time, then." : "The merchants' stalls are in the plaza, Exalted One. Take what you need." };
            converse(&one, 1, NULL);
        }
        return;
    }
    if (!strncmp(id, "Merchant", 8)) {
        one.text = game.hat ? "For one so high-hatted? Free! Take it, take it!" : "I only trade with the well-hatted. Come back when you have something on your head.";
        converse(&one, 1, NULL);
        return;
    }
    if (!strcmp(id, "Velcro")) {
        static const line_t v[] = {
            { WHO_LOCAL, "Welcome to the velcro party! Jump at the fuzzy walls and you'll stick fast!" },
            { WHO_LOCAL, "Press A to jump off again. Wall to wall, all the way up! There's styrofoam at the top, I think." },
        };
        converse(v, 2, NULL);
        return;
    }
    if (!strcmp(id, "Tower")) {
        one.text = "The old hat tower! Each tier's a hat from the old days. Jump twice in the air to reach the higher ones.";
        converse(&one, 1, NULL);
        return;
    }
    if (!strcmp(id, "Bog")) {
        one.text = "The lily pads sink if you stand on them too long. And the bog blobs bite! Stomp them, or swipe them with B.";
        converse(&one, 1, NULL);
        return;
    }
    static const char *snub[4] = {
        "Your head is so... bare. How do you live like that?",
        "No hat? At the velcro party? The nerve.",
        "My hat has four tiers. FOUR. What does yours have? Oh. Nothing.",
        "Watch out for the bog blobs on jelly hill. They're more jelly than blob.",
    };
    static const char *praise[4] = {
        "Exalted one! May your antenna never droop!",
        "Such gears! Such tiers! I must tell my cousins!",
        "I'll never wear this old thing again. Look at it. Two tiers. Pathetic.",
        "Will you be giving a speech at the feast? Please say yes.",
    };
    int k = hash_id(id);
    one.text = game.hat ? praise[k] : snub[k];
    converse(&one, 1, NULL);
}

static const line_t young_leo_win[] = {
    { WHO_LEO, "That was amazing! You beat Meatball! Nobody beats Meatball!" },
    { WHO_LEO, "Hey... can I buy you a can of tuna? I'm Leo. I'm... pretty average, really." },
    { WHO_SPARKY, "Sparky. Tuna is acceptable." },
    { WHO_SPARKY, "Tell me, Leo. Have you ever wanted to see the stars? I'm building a spaceship. I could use someone with... thumbs." },
    { WHO_LEO, "A spaceship? You? ...Sure, why not. I'm not doing anything else." },
};

void on_talk(npc_t *n)
{
    n->talk_time = 3;
    const char *id = n->id;
    line_t one = { WHO_NONE, "" };
    switch (game.chapter) {
    case 1:
        ch1_talk(n);
        break;
    case 2:
        if (!strcmp(id, "YoungLeo")) {
            if (game.wave >= CAGE_ROUNDS && game.boss < 0 && cage_foes() == 0) converse(young_leo_win, 5, chapter_won);
            else { one = (line_t){ WHO_LEO, "Go get 'em, kitty! I put my last five bucks on you!" }; converse(&one, 1, NULL); }
        } else if (!strcmp(id, "Bookie")) {
            one = (line_t){ WHO_CROWD, game.tickets >= TICKETS_ALL ? "You're on, cat. Through the gate at the end of the alley. Don't keep the crowd waiting." : "No tickets, no fight. Three of 'em. The roof gangs took the lot: up the fire escapes, over the planks, and watch your step." };
            converse(&one, 1, NULL);
        }
        break;
    case 4:
        if (!strcmp(id, "Leo")) {
            one = (line_t){ WHO_LEO, fmt("Oxygen's at %d percent, Sparky! I'm keeping an eye on it, like you said! ...It's going down.", (int)roundf(game.oxygen * 100)) };
            converse(&one, 1, NULL);
        }
        break;
    default:
        late_talk(n);
        break;
    }
}

// ---------------------------------------------------------------- chapter 4: repairs

static void conduits_done(void) { chapter_won(); }

void on_repaired(repair_t *r)
{
    if (game.chapter >= 5) {
        // (chapter 10's lock and consoles)
        extern void ch10_repaired(repair_t *r);
        ch10_repaired(r);
        return;
    }
    game.repairs++;
    sfx(SFX_OBJECTIVE, 1);
    if (!strcmp(r->id, "Module")) {
        sfx(SFX_PURR, 1);
        static const line_t l[] = { { WHO_SPARKY, "Purrrrr... And... reconnected. The module's humming again." } };
        converse(l, 1, conduits_done);
        return;
    }
    message(fmt("CONDUIT %d / %d SEALED", game.repairs, CONDUITS_ALL), C3(0.5f, 1, 0.6f));
    if (game.repairs >= CONDUITS_ALL) {
        ambush_arm("Stow2");
        radio(WHO_LEO, "Sparky! The rest of those pirates are in the engine room! They're unscrewing the module! With their TEETH!");
    }
}

// ---------------------------------------------------------------- chapter 3: pods

static void mate_on(void)
{
    ambush_arm("Mate");
    message("THE FIRST MATE'S ON THE HULL!", C3(1, 0.85f, 0.3f));
}

static void cockpit_on(void)
{
    radio(WHO_SPARKY, "He's down. Leo, I'm heading for the cockpit. Hold on to something!");
    activate_goal("Cockpit");
    message("GET TO THE COCKPIT HATCH!", C3(1, 0.85f, 0.3f));
}

void on_pod_detached(pod_t *p)
{
    (void)p;
    game.pods_left--;
    sfx(SFX_CHEER, 0.4f);
    if (game.pods_left > 0) {
        message(fmt("POD KNOCKED OFF! %d LEFT", game.pods_left), C3(1, 0.85f, 0.3f));
        static const char *taunts[4] = {
            "Hey! That was my second-best pod! Get that cat!",
            "Arrr-ROO! Ye'll pay for that, ye flea-bitten furball!",
            "Three pods! Three! Well I've got three MORE! Launch 'em all!",
            "Quit knocking me pods off! Them's RENTED!",
        };
        if (game.pods_left == 3) {
            // the second wave lands
            static const vec3 at[3] = { { 1300, 180, 0 }, { -1350, -1200, -250 }, { -1350, 1200, -250 } };
            for (int i = 0; i < 3; i++) {
                spawn_pod(at[i], V(0, at[i].y < 0 ? -1 : 1, 0.4f));
                for (int k = 0; k < 2; k++) {
                    enemy_t *e = spawn_enemy(k ? EN_GUNNER : EN_PIRATEDOG, vadd(at[i], V(k ? 300 : -300, 0, 0)), 0, BRUTE_PIRATE);
                    if (e) { e->leash = 1400; fx_spawn(FX_POOF, e->body.pos, C3(0.9f, 0.8f, 0.8f), 2); }
                }
                fx_spawn(FX_BURST, vadd(at[i], V(0, 0, 150)), C3(1, 0.5f, 0.2f), 4);
            }
            shake_all(14);
            sfx(SFX_EXPLOSION, 1);
            sfx(SFX_ALARM, 1);
            radio(WHO_CAPTAIN, taunts[2]);
        } else radio(WHO_CAPTAIN, taunts[game.pods_left == 5 ? 0 : game.pods_left == 4 ? 1 : 3]);
        return;
    }
    static const line_t l[] = {
        { WHO_CAPTAIN, "All me pods! This ain't over, cat! I'll follow ye to the ends of the galaxy!" },
        { WHO_CAPTAIN, "First Mate Mutt! Ye great lump! Get out there and don't come back without a cat!" },
        { WHO_SPARKY, "One more, Leo, between me and the cockpit. Then hold on to something!" },
    };
    converse(l, 3, mate_on);
}

// ---------------------------------------------------------------- goals

static void ch2_wave_1(void) { ch2_start_wave(1); }

void on_goal(goal_t *g)
{
    if (game.chapter >= 5) { late_goal(g); return; }
    const char *id = g->id;
    if (!strcmp(id, "Ship")) {
        static const line_t l[] = {
            { WHO_LEO, "All aboard! Peanut butter for the power plant, cat food, Tang, and soup. My soup." },
            { WHO_SPARKY, "And one atom crunch part, courtesy of my hat. Let's go, Leo." },
        };
        converse(l, 2, chapter_won);
    } else if (!strcmp(id, "Cage") && !game.cage_shut) {
        game.cage_shut = true;
        // shut the gate behind him
        mover_t *gate = spawn_mover(V(-975, 0, 200), V(25, 180, 200), T_CAGE, C3(0.7f, 0.7f, 0.75f), MV_BOB, V(0, 0, 0), 10, 0, false);
        if (gate) gate->gate = true;
        sfx(SFX_CLANG, 1);
        sfx(SFX_CHEER, 1);
        player_set_checkpoint(V(-600, 0, 90), 0);
        // (Leo's in here too, or Sparky could slip out to him through the bars)
        if (coop_driving() && !coop.down) buddy_poof_to_sparky(&buddies[coop.buddy]);
        static const line_t l[] = {
            { WHO_CROWD, "IN THIS CORNER... THE MYSTERY CAT WHO NEVER LOSES... SPARKY!" },
            { WHO_CROWD, "AND TONIGHT'S CHALLENGERS: THE FISHERMAN'S WHARF GANG!" },
            { WHO_SPARKY, "(Swipe with B. Pounce in the air. Or simply land on their heads.)" },
        };
        converse(l, 3, ch2_wave_1);
    } else if (!strcmp(id, "Cockpit")) {
        game.hyper_time = 0;
        sfx(SFX_HYPERSPACE, 1);
        player_cinematic(true, V(2600, -1600, 900), V(1000, 0, 300));
        static const line_t l[] = {
            { WHO_SPARKY, "Hold on, Leo!" },
            { WHO_NONE, "In a desperate bid to escape, Sparky activated the hyperspace drive, making an uncalculated leap into the unknown." },
        };
        converse(l, 2, chapter_won);
    }
}

// ---------------------------------------------------------------- chapter 2: the cage

static void meatball_in(void)
{
    enemy_t *b = spawn_enemy(EN_MEATBALL, V(600, 0, 30), 180, 0);
    game.boss = b ? (int)(b - enemies) : -1;
    strcpy(game.boss_name, "MEATBALL");
    fx_spawn(FX_POOF, V(600, 0, 120), C3(1, 0.8f, 0.6f), 3);
    message("FINAL ROUND!", C3(1, 0.85f, 0.3f));
}

static void ch2_start_wave(int n)
{
    game.wave = n;
    sfx(SFX_CHEER, 0.7f);
    vec3 at[8];
    int var[8], count = 0;
    if (n == 1) {
        message("ROUND 1!", C3(1, 0.85f, 0.3f));
        at[0] = V(500, 300, 30); var[0] = 0;
        at[1] = V(500, -300, 30); var[1] = 1;
        at[2] = V(650, 0, 30); var[2] = 2;
        at[3] = V(0, 600, 30); var[3] = 3;
        count = 4;
    } else if (n == 2) {
        message("ROUND 2!", C3(1, 0.85f, 0.3f));
        at[0] = V(600, 0, 30); var[0] = 2;
        at[1] = V(0, 600, 30); var[1] = 3;
        at[2] = V(0, -600, 30); var[2] = 0;
        at[3] = V(300, 450, 30); var[3] = 1;
        at[4] = V(300, -450, 30); var[4] = 2;
        at[5] = V(-300, 550, 30); var[5] = 3;
        count = 6;
    } else if (n == 3) {
        message("ROUND 3: THE DUMPSTER TWINS!", C3(1, 0.85f, 0.3f));
        for (int i = -1; i <= 1; i += 2) {
            enemy_t *e = spawn_enemy(EN_BRUTE, V(550, i * 350.f, 30), 180, BRUTE_CAT);
            if (e) { e->aggro = 4000; e->leash = 0; fx_spawn(FX_POOF, e->body.pos, C3(0.8f, 0.8f, 0.8f), 2.5f); }
            at[count] = V(-200, i * 600.f, 30);
            var[count++] = i + 1;
        }
    } else if (n == 4) {
        message("ROUND 4: EVERYBODY!", C3(1, 0.85f, 0.3f));
        for (int i = 0; i < 6; i++) {
            at[i] = vadd(vmul(yaw_vec(-100 + i * 40.f), 620), V(0, 0, 30));
            var[i] = i;
        }
        count = 6;
        enemy_t *e = spawn_enemy(EN_BRUTE, V(700, 0, 30), 180, BRUTE_CAT);
        if (e) { e->aggro = 4000; e->leash = 0; }
    } else if (n == CAGE_ROUNDS) {
        static const line_t l[] = {
            { WHO_CROWD, "AND NOW... THE MAIN EVENT! FROM THE MEAN STREETS OF THE TENDERLOIN... MEEEEATBALL!" },
            { WHO_MEATBALL, "Heh. You're the little genius they all talk about? Let's see how smart you are on your back." },
            { WHO_SPARKY, "(He'll leap and slam the mat. Jump the shockwave, then strike while he's dizzy.)" },
        };
        converse(l, 3, meatball_in);
    }
    for (int i = 0; i < count; i++) {
        spawn_enemy(EN_ALLEYCAT, at[i], vec_yaw(vmul(at[i], -1)), var[i]);
        fx_spawn(FX_POOF, at[i], C3(0.8f, 0.8f, 0.8f), 1.5f);
    }
}

// ---------------------------------------------------------------- chapters 3 and 4: ticking

static void ch3_tick(float dt)
{
    if (game.hyper_time >= 0) {
        game.hyper_time += dt;
        if (game.hyper_time > 1.5f) ship.gone = true;
        return;
    }
    if (!playing()) return;
    // the pirate ship's laser fire: aimed where Sparky is going
    game.laser_timer -= dt;
    if (game.laser_timer <= 0) {
        game.laser_timer = game.pods_left > 3 ? frange(2.2f, 3.6f) : game.pods_left > 0 ? frange(1.6f, 2.8f) : !ambush_beaten("Mate") ? frange(2.4f, 3.8f) : frange(0.8f, 1.6f);   // (hotter and hotter)
        body_t *who = pawn_any();   // (in co-op: either of them)
        vec3 aim = vadd(vmad(who->pos, who->vel, 1.2f), V(frange(-150, 150), frange(-150, 150), 0));
        float z;
        if (w_floor(aim, 1, aim.z - 1500, aim.z + 600, &z) >= 0) spawn_hazard(HZ_LASER, V(aim.x, aim.y, z), V(0, 0, 0), 1, 0);
    }
    // every pod left on goes on letting pirates out
    for (int i = 0; i < MAX_PODS; i++) {
        pod_t *p = &pods[i];
        if (!p->alive || p->loose) continue;
        p->wait -= dt;
        if (p->wait > 0) continue;
        p->wait = frange(20, 30);
        if (foes_left() >= 7 || vdist2d(p->pos, player.body.pos) > 2200) continue;
        vec3 at = vadd(p->pos, vmul(yaw_vec(frange(0, 360)), 220));
        enemy_t *e = spawn_enemy(frand() < 0.35f ? EN_GUNNER : EN_PIRATEDOG, at, 0, 0);
        if (e) { e->leash = 1400; fx_spawn(FX_POOF, at, C3(0.9f, 0.8f, 0.8f), 1.5f); sfx_at(SFX_BARK, at, 1); }
    }
    game.captain_taunt -= dt;
    if (game.captain_taunt <= 0) {
        game.captain_taunt = frange(22, 35);
        static const char *t[3] = {
            "Arrr-roo! Sniff 'em out, lads! Sniff 'em ALL out!",
            "A cat! Captaining a ship! In MY sector! Fire everything!",
            "When I get me paws on that ship, the first thing I'm doing is... rolling in something.",
        };
        radio(WHO_CAPTAIN, t[irange(0, 2)]);
    }
}

static void ch4_tick(float dt)
{
    if (!game.crisis_on || !playing()) return;
    game.crisis_time += dt;
    int conduits = mini(game.repairs, CONDUITS_ALL);
    game.oxygen = maxf(0, game.oxygen - dt / 240 * (1 - 0.08f * conduits));
    float fail = 1 - game.oxygen;
    // gravity fades, floors frost over
    float G = lerpf(2.4f, 0.75f, clampf(fail * 1.3f, 0, 1));
    player_set_gravity(G);
    player_set_ice(clampf((fail - 0.15f) * 1.6f, 0, 1));
    theme.gravity = G;
    game.float_amount = clampf(fail * 1.4f, 0, 1);
    theme.fog = clerp(C3(0.05f, 0.05f, 0.08f), C3(0.55f, 0.75f, 0.95f), clampf(fail, 0, 1));
    theme.fog_start = lerpf(2500, 300, fail);
    theme.fog_end = lerpf(9000, 3500, fail);
    static const float marks[4] = { 0.75f, 0.5f, 0.25f, 0.1f };
    static const char *reports[4] = {
        "Sparky! Oxygen's at seventy-five percent! Is that... good?",
        "Fifty percent, Sparky! And my soup is floating away!",
        "Twenty-five percent! It's getting really cold up here!",
        "Ten percent! Sparky, I can see my breath! Hurry!",
    };
    if (game.leo_report < 4 && game.oxygen < marks[game.leo_report]) {
        radio(WHO_LEO, reports[game.leo_report]);
        sfx(SFX_ALARM, 0.5f);
        game.leo_report++;
    }
    if (game.oxygen <= 0) {
        game.crisis_on = false;
        music_play(MUS_NONE);
        message("OUT OF OXYGEN", C3(1, 0.4f, 0.3f));
        sfx(SFX_DEATH, 1);
        set_state(GS_GAMEOVER);
    }
}

static void tick_chapter(float dt)
{
    switch (game.chapter) {
    case 2:
        if (game.wave_delay > 0) {
            game.wave_delay -= dt;
            if (game.wave_delay <= 0) ch2_start_wave(game.wave + 1);
        }
        break;
    case 3: ch3_tick(dt); break;
    case 4: ch4_tick(dt); break;
    default: late_tick(dt); break;
    }
}

const char *objective(void)
{
    const char *a = ambush_status();
    if (a[0]) return a;
    switch (game.chapter) {
    case 1:
        if (!game.met_elder && game.styro < STYRO_ALL) return "FIND WHOEVER IS IN CHARGE";
        if (game.styro < STYRO_ALL && !game.hat) return fmt("FIND STYROFOAM: %d / %d", game.styro, STYRO_ALL);
        if (!game.hat) return "BRING THE STYROFOAM TO THE ELDER";
        if (!ambush_beaten("Feast")) return "DEFEND THE PLAZA";
        if (!(game.drive_part && game.supplies == 15))
            return fmt("DRIVE PART %s   SUPPLIES %d / 4", game.drive_part ? "OK" : "--", __builtin_popcount(game.supplies));
        return "BACK TO THE SHIP";
    case 2:
        if (game.tickets < TICKETS_ALL && !game.cage_shut) return fmt("FIND FIGHT TICKETS: %d / %d", game.tickets, TICKETS_ALL);
        if (!game.cage_shut) return "GET TO THE CAGE";
        if (game.wave >= CAGE_ROUNDS && cage_foes() == 0) return "TALK TO THE KID BY THE GATE";
        return game.wave >= CAGE_ROUNDS ? "BEAT MEATBALL" : fmt("ROUND %d", maxi(1, game.wave));
    case 3:
        if (game.pods_left > 0) return fmt("KNOCK OFF THE BOARDING PODS: %d LEFT", game.pods_left);
        if (!ambush_beaten("Mate")) return "FIGHT YOUR WAY TO THE COCKPIT";
        return "GET TO THE COCKPIT HATCH";
    case 4:
        if (!game.crisis_on && game.repairs == 0) return "";
        if (!player.welder) return "GET THE WELDER FROM THE SHELF";
        if (game.repairs < CONDUITS_ALL) return fmt("WELD THE CONDUITS: %d / %d", game.repairs, CONDUITS_ALL);
        if (!ambush_beaten("Stow2")) return "CLEAR THE ENGINE ROOM";
        return "REPAIR THE CLIMATE MODULE";
    default:
        return late_objective();
    }
}

// ---------------------------------------------------------------- the frame

void game_init(void)
{
    memset(&game, 0, sizeof game);
    game.boss = -1;
#ifdef DEV_COOP
    coop.on = true;
#ifdef DEV_SWAP
    coop.swap = true;
#endif
#endif
    player_init();
    actors_build_models();
#ifdef DEV_CHAPTER
    game.select_chapter = DEV_CHAPTER;
#ifdef DEV_STORY
    start_chapter(DEV_CHAPTER, true);
#else
    start_chapter(DEV_CHAPTER, false);
#endif
#else
    go_to_title();
#ifdef DEV_COOP
    begin_at(1);   // (dev: who's who)
#endif
#endif
}

// Co-op: in the menus and the dialog, either pad will do
static void merge_pads(controls_t *c, const controls_t *c2)
{
    c->confirm |= c2->confirm;
    c->back |= c2->back;
    c->start |= c2->start;
    if (!c->menu_dir) c->menu_dir = c2->menu_dir;
}

void game_update(const controls_t *cin, const controls_t *cin2, float dt)
{
#ifdef DEV_COOP
    extern void coop_autoplay(controls_t *c, float dt);
    controls_t fake;
    coop_autoplay(&fake, dt);
    cin2 = &fake;
#endif
    // player 2: Start joins in (on the title, or any time in a chapter); once in, it pauses too
    bool join = cin2->start && ((game.state == GS_TITLE && !coop.on) || (game.state == GS_PLAYING && !coop_driving() && !(riding() && !rides_apart() && coop_active())));
    if (join) {
        if (!coop.on) coop.swap = false;   // (player 1's been Sparky up to now)
        coop_set(true);
        if (game.state == GS_PLAYING) message(coop_driving() || (riding() && coop_gunner()) ? "LEO JOINS IN!" : "LEO JOINS IN NEXT CHAPTER", C3(0.6f, 0.8f, 1));
    }
    // whose pad is whose: cc is Sparky's, coop.pad is Leo's
    bool swapped = coop_swapped();
    input_swap(swapped);
    const controls_t *leo = swapped ? cin : cin2;
    controls_t cc = swapped ? *cin2 : *cin;
    coop.pad = coop.on ? *leo : (controls_t){ 0 };
    if (coop.on && !join && game.state != GS_PLAYING) merge_pads(&cc, leo);
    if (coop.on && !join && game.state == GS_PLAYING && leo->start) cc.start = true;
#ifdef DEV_AUTO
    extern void player_autoplay(controls_t *c, float dt);
    if (game.state != GS_TITLE && game.state != GS_SELECT) player_autoplay(&cc, dt);
#endif
    const controls_t *c = &cc;
    game.real_time += dt;
    game.state_time += dt;
    game.message_time = maxf(0, game.message_time - dt);
    if (game.state == GS_CUTSCENE) game.convo_time += dt;
    bool paused = game.state == GS_PAUSED;
    if (game.state == GS_PLAYING) {
        if (c->start && !player.down) toggle_pause();
        else {
            coop_sparky(c, dt);
            player_update(c, dt);
        }
        if (game.state == GS_PLAYING) {
            game.chapter_time += dt;
            tick_dialog(dt);
            tick_chapter(dt);
            if (game.down_timer > 0) {
                game.down_timer -= dt;
                if (game.down_timer <= 0) {
                    if (game.lives > 0 && coop_sparky_waits(dt)) game.down_timer = 0.001f;
                    else if (game.lives > 0) player_respawn();
                    else { set_state(GS_GAMEOVER); music_play(MUS_NONE); }
                }
            }
        }
    } else if (game.state == GS_SELECT) {
        select_input((const controls_t *const[2]){ cin, cin2 }, dt);
    } else {
        menu_input(c);
        if (game.state == GS_CUTSCENE && game.hyper_time >= 0) tick_chapter(dt);   // the hyperspace jump plays out during its cutscene
        if (!paused && game.state != GS_TITLE) {
            // the world goes on (gravity, platforms) while people talk
            controls_t none = { 0 };
            if (game.state != GS_PLAYING) player_update(&none, dt);
        }
    }
    if (!paused) {
        actors_update(dt);
        enemies_update(dt);
        part2_update(dt);
    } else {
        sound_engine(0, 1);
    }
    cameras_update(c, dt);
    player_animate(paused ? 0 : dt);
}

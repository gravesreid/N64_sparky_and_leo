// Everything 2D, as the Unreal version's ASparkyHUD drew it on its 320x240 virtual screen (the
// N64's own): the pixel font, pixel-art portraits, the dialog boxes, menus and screens.

#include <libdragon.h>
#include "game.h"
#include "font.h"

static const col3 White = { 1, 1, 1 }, Gold = { 1, 0.82f, 0.3f }, Grey = { 0.65f, 0.62f, 0.7f }, Red = { 0.95f, 0.2f, 0.15f };
static const col3 Green = { 0.45f, 1, 0.45f }, Cyan = { 0.35f, 0.9f, 1 }, Pink = { 1, 0.45f, 0.65f }, Cranberry = { 0.85f, 0.2f, 0.4f };
// the TV's overscan: the corners' readouts come in a little
#define SAFE_X 12
#define SAFE_Y 10

static surface_t font_surf, paw_surf, portrait_surf[WHO_COUNT];
static enum { M_NONE, M_RECT, M_TEXT, M_SPRITE } mode;

// ---------------------------------------------------------------- art (from the Unreal HUD)

typedef struct { char key; col3 c; } pal_t;
static const char *SparkyRows[14] = {
    ".G..........G.", "GPG........GPG", "GPGG......GGPG", "GGGGGGGGGGGGGG", "BBCCBBBBBBCCBB", "GBCCBGgGGBCCBG", "GGGGGGgGGGGGGG",
    "GWEKWGGGGWEKWG", "GWEKWGGGGWEKWG", "GGGGGWWWWGGGGG", "GGGGWWPPWWGGGG", ".GGGWKWWKWGGG.", "..GGGWWWWGGG..", "...YYYCYYYY...",
};
static const char *LeoRows[14] = {
    "....HHHHHH....", "...HHHHHHHH...", "..HHHHHHHHHH..", "..HSSSSSSSSH..", "..HSHHSSHHSH..", "..SSKSSSSKSS..", "..SSSSSSSSSS..",
    "..SSSSSNSSSS..", "..SSSSSSSSSS..", "...SSMMMMSS...", "....SSSSSS....", ".....SSSS.....", "..TTTTTTTTTT..", ".TTTTTTTTTTTT.",
};
static const char *ElderRows[14] = {
    "..W..WWWW..W..", "..W.WWWWWW.W..", "..WWWWWWWWWW..", "..OOOOOOOOOO..", "...RRRRRRRR...", "..RRRRRRRRRR..", "..RKKKRRKKKR..",
    "..RKKKRRKKKR..", "..RRRRRRRRRR..", "..RRRRRRRRRR..", "...RRDDDDRR...", "....RRRRRR....", "..OOOOOOOOOO..", ".OOOOOOOOOOOO.",
};
static const char *LocalRows[14] = {
    "..............", "......WW......", "....WWWWWW....", "...WWWWWWWW...", "...RRRRRRRR...", "..RRRRRRRRRR..", "..RKKKRRKKKR..",
    "..RKKKRRKKKR..", "..RRRRRRRRRR..", "..RRRRRRRRRR..", "...RRDDDDRR...", "....RRRRRR....", "..VVVVVVVVVV..", ".VVVVVVVVVVVV.",
};
static const char *CaptainRows[14] = {
    "..DDDDDDDDDD..", ".DDDDDWWDDDDD.", "DDDDDDDDDDDDDD", "..TTTTTTTTTT..", ".LTTTTTTTTTTL.", ".LTKKKTTWWTTL.", ".LTKKKTTWKTTL.",
    "..TTTTTTTTTT..", "..TTTNNNNTTT..", ".TTTTTNNTTTTT.", ".TTWTWTTWTWTT.", ".TTTTTTTTTTTT.", "..RRRRRRRRRR..", ".RRRRRYRRRRRR.",
};
static const char *MeatballRows[14] = {
    "GG..........G.", "GPG........GPG", "..GG......GGPG", "GGGGGGGGGGGGGG", "GGgGGGgGGgGGGG", "GGPGGGgGGGGGGG", "GGPGGGGGGGGGGG",
    "GWYKWGGGGWYKWG", "GWYKWGGGGWYKWG", "GGGGGWWWWGGGGG", "GGGGWWPPWWGGGG", "GGGGWKKKKWGGGG", ".GGGGWWWWGGGG.", "..GGGGGGGGGG..",
};
static const char *FluffRows[14] = {
    "..............", ".FF........FF.", "FPPF......FPPF", "FPPFFFFFFFFPPF", ".FFFFFFFFFFFF.", "FFKKKFFFFKKKFF", "FKWKKFFFFKWKKF",
    "FKKKKFFFFKKKKF", "FFKKFFFFFFKKFF", "FFFFFCCCCFFFFF", "FFFFCCPPCCFFFF", ".FFFCCCCCCFFF.", "..FFFCCCCFFF..", "....FFFFFF....",
};
static const char *GuardianRows[14] = {
    "....gGGGGg....", "...GGGGGGGG...", "..GGgGGGGgGG..", ".GGGGGGGGGGGG.", ".GKKKGGGGKKKG.", ".GKEEKGGKEEKG.", ".GKKKGGGGKKKG.",
    ".GGGGGggGGGGG.", "..GGGGggGGGG..", "..GgGGGGGGgG..", "...GKKKKKKG...", "...GGGGGGGG...", "....GgGGgG....", ".....GGGG.....",
};
static const char *OrbRows[14] = {
    ".....oooo.....", "...oo....oo...", "..o..OOOO..o..", ".o..OOOOOO..o.", ".o.OOWWWWOO.o.", "o.OOWWWWWWOO.o", "o.OOWWKKWWOO.o",
    "o.OOWWKKWWOO.o", "o.OOWWWWWWOO.o", ".o.OOWWWWOO.o.", ".o..OOOOOO..o.", "..o..OOOO..o..", "...oo....oo...", ".....oooo.....",
};
static const char *CrowdRows[14] = {
    "..............", "........KK....", ".......KSSK...", "......KSSSSK..", ".....KSSSSSK..", "....KSSSSSK...", "...KKSSSSK....",
    "..KYYKKKK.....", ".KYYYK........", ".KYYK.........", "..KK..........", "..............", "..............", "..............",
};
// chapter 10's: the professor (monocle, chrome plate, lab coat) and a guard unit
static const char *ProfessorRows[14] = {
    "..W........W..", "WPW........WPW", "WPWW......WWPW", "WWWWCCCCCCWWWW", "WWWWWWWWWWWWWW", "WgWWWWgWWWWgWW", "WWWWWWWWWWWWWW",
    "WRRKWWWWWMMMMW", "WRRKWWWWWMRRMW", "WWWWWWWWWMMMMW", "WWWWWPPWWWWWWW", "WWWWKWWKWWWWWW", ".WWWWKKWWWWWW.", "..LLLLLLLLLL..",
};
static const char *RobotRows[14] = {
    "......AA......", "......AA......", "..SSSSSSSSSS..", ".SSSSSSSSSSSS.", ".SDDDDDDDDDDS.", ".SDVVVVVVVVDS.", ".SDVWVVVVWVDS.",
    ".SDDDDDDDDDDS.", ".SSSSSSSSSSSS.", ".SSKSKSKSKSSS.", ".SSSSSSSSSSSS.", "..SSSSSSSSSS..", "...DDDDDDDD...", "..SSSSSSSSSS..",
};

static void build_portrait(who_t who, const char *const *rows, const pal_t *pal, int pn)
{
    surface_t s = surface_alloc(FMT_RGBA16, 16, 16);
    uint16_t *px = s.buffer;
    memset(px, 0, s.stride * 16);
    for (int r = 0; r < 14; r++)
        for (int c = 0; c < 14; c++) {
            char k = rows[r][c];
            for (int i = 0; i < pn; i++)
                if (pal[i].key == k) {
                    col3 v = pal[i].c;
                    px[r * (s.stride / 2) + c] = color_to_packed16(RGBA32(u8(v.r), u8(v.g), u8(v.b), 255));
                }
        }
    portrait_surf[who] = s;
}

#define P(k, r, g, b) { k, { r, g, b } }
static void build_portraits(void)
{
    const pal_t sparky[] = { P('G', 0.55f, 0.6f, 0.7f), P('g', 0.32f, 0.36f, 0.45f), P('P', 0.95f, 0.6f, 0.65f), P('W', 0.95f, 0.95f, 0.92f),
                             P('E', 0.25f, 0.8f, 0.35f), P('K', 0.05f, 0.05f, 0.08f), P('B', 0.85f, 0.62f, 0.2f), P('C', 0.35f, 0.9f, 1),
                             P('Y', 0.95f, 0.8f, 0.15f) };
    build_portrait(WHO_SPARKY, SparkyRows, sparky, 9);
    const pal_t leo[] = { P('H', 0.42f, 0.27f, 0.15f), P('S', 0.95f, 0.76f, 0.62f), P('K', 0.1f, 0.08f, 0.08f), P('N', 0.85f, 0.65f, 0.52f),
                          P('M', 0.7f, 0.35f, 0.35f), P('T', 0.5f, 0.56f, 0.62f) };
    build_portrait(WHO_LEO, LeoRows, leo, 6);
    const pal_t local[] = { P('W', 0.97f, 0.97f, 0.93f), P('O', 0.9f, 0.7f, 0.2f), P('R', 0.8f, 0.28f, 0.4f), P('K', 0.05f, 0.03f, 0.06f),
                            P('D', 0.5f, 0.12f, 0.2f), P('V', 0.45f, 0.25f, 0.6f) };
    build_portrait(WHO_ELDER, ElderRows, local, 6);
    build_portrait(WHO_LOCAL, LocalRows, local, 6);
    const pal_t captain[] = { P('D', 0.08f, 0.07f, 0.08f), P('W', 0.95f, 0.95f, 0.9f), P('T', 0.75f, 0.58f, 0.38f), P('L', 0.5f, 0.38f, 0.25f),
                              P('K', 0.05f, 0.05f, 0.05f), P('N', 0.12f, 0.1f, 0.1f), P('R', 0.6f, 0.08f, 0.1f), P('Y', 0.9f, 0.75f, 0.2f) };
    build_portrait(WHO_CAPTAIN, CaptainRows, captain, 8);
    const pal_t meatball[] = { P('G', 0.5f, 0.42f, 0.36f), P('g', 0.3f, 0.24f, 0.2f), P('P', 0.95f, 0.55f, 0.6f), P('W', 0.8f, 0.72f, 0.65f),
                               P('Y', 0.9f, 0.8f, 0.1f), P('K', 0.05f, 0.05f, 0.05f) };
    build_portrait(WHO_MEATBALL, MeatballRows, meatball, 6);
    const pal_t crowd[] = { P('K', 0.05f, 0.05f, 0.05f), P('S', 0.75f, 0.75f, 0.8f), P('Y', 0.9f, 0.2f, 0.2f) };
    build_portrait(WHO_CROWD, CrowdRows, crowd, 3);
    const pal_t fluff[] = { P('F', 0.9f, 0.68f, 0.42f), P('C', 1, 0.92f, 0.78f), P('K', 0.06f, 0.04f, 0.04f), P('W', 1, 1, 1), P('P', 0.95f, 0.6f, 0.62f) };
    build_portrait(WHO_FLUFF, FluffRows, fluff, 5);
    const pal_t chief[] = { P('W', 0.2f, 0.6f, 0.9f), P('O', 0.75f, 0.28f, 0.15f), P('R', 0.48f, 0.72f, 0.42f), P('K', 0.05f, 0.03f, 0.06f),
                            P('D', 0.25f, 0.45f, 0.2f), P('V', 0.35f, 0.55f, 0.2f) };
    build_portrait(WHO_CHIEF, LocalRows, chief, 6);
    const pal_t sci[] = { P('W', 0.75f, 1, 1), P('O', 0.5f, 0.85f, 0.95f), P('R', 0.55f, 0.85f, 0.9f), P('K', 0.1f, 0.15f, 0.3f),
                          P('D', 0.3f, 0.5f, 0.6f), P('V', 0.6f, 0.45f, 0.85f) };
    build_portrait(WHO_SCIENTIST, ElderRows, sci, 6);
    const pal_t princess[] = { P('W', 0.75f, 1, 1), P('O', 0.5f, 0.85f, 0.95f), P('R', 0.8f, 0.6f, 0.9f), P('K', 0.1f, 0.15f, 0.3f),
                               P('D', 0.3f, 0.5f, 0.6f), P('V', 0.6f, 0.45f, 0.85f) };
    build_portrait(WHO_PRINCESS, LocalRows, princess, 6);
    const pal_t guardian[] = { P('G', 0.95f, 0.78f, 0.3f), P('g', 0.6f, 0.45f, 0.15f), P('E', 0.6f, 1, 1), P('K', 0.08f, 0.05f, 0.1f) };
    build_portrait(WHO_GUARDIAN, GuardianRows, guardian, 4);
    const pal_t echo[] = { P('G', 0.45f, 0.75f, 0.85f), P('g', 0.3f, 0.5f, 0.65f), P('P', 0.6f, 0.85f, 0.95f), P('W', 0.8f, 1, 1),
                           P('E', 1, 1, 1), P('K', 0.1f, 0.2f, 0.3f), P('B', 0.5f, 0.8f, 0.9f), P('C', 0.9f, 1, 1), P('Y', 0.6f, 0.9f, 1) };
    build_portrait(WHO_ECHO, SparkyRows, echo, 9);
    const pal_t entity[] = { P('O', 1, 0.85f, 0.55f), P('o', 0.35f, 0.45f, 0.8f), P('W', 1, 1, 1), P('K', 0.15f, 0.1f, 0.3f) };
    build_portrait(WHO_ENTITY, OrbRows, entity, 4);
    const pal_t being[] = { P('O', 0.65f, 0.9f, 1), P('o', 0.35f, 0.45f, 0.8f), P('W', 1, 1, 1), P('K', 0.15f, 0.1f, 0.3f) };
    build_portrait(WHO_BEING, OrbRows, being, 4);
    const pal_t prof[] = { P('W', 0.85f, 0.84f, 0.82f), P('g', 0.6f, 0.58f, 0.6f), P('P', 0.95f, 0.6f, 0.65f), P('C', 0.75f, 0.78f, 0.85f),
                           P('R', 1, 0.2f, 0.15f), P('K', 0.05f, 0.05f, 0.08f), P('M', 0.55f, 0.58f, 0.65f), P('L', 0.95f, 0.95f, 1) };
    build_portrait(WHO_PROFESSOR, ProfessorRows, prof, 8);
    const pal_t robot[] = { P('A', 0.8f, 0.5f, 1), P('S', 0.62f, 0.65f, 0.72f), P('D', 0.22f, 0.23f, 0.28f), P('V', 0.75f, 0.35f, 1),
                            P('W', 1, 0.9f, 1), P('K', 0.08f, 0.08f, 0.1f) };
    build_portrait(WHO_ROBOT, RobotRows, robot, 6);
    // part two's
    const pal_t cmdr[] = { P('W', 0.3f, 0.85f, 0.75f), P('O', 0.95f, 0.8f, 0.3f), P('R', 0.85f, 0.65f, 0.5f), P('K', 0.05f, 0.05f, 0.08f),
                           P('D', 0.15f, 0.4f, 0.45f), P('V', 0.2f, 0.55f, 0.6f) };
    build_portrait(WHO_COMMANDER, LocalRows, cmdr, 6);
    const pal_t colonist[] = { P('W', 0.85f, 0.88f, 0.95f), P('O', 0.6f, 0.65f, 0.75f), P('R', 0.9f, 0.75f, 0.65f), P('K', 0.05f, 0.05f, 0.08f),
                               P('D', 0.45f, 0.5f, 0.6f), P('V', 0.55f, 0.6f, 0.7f) };
    build_portrait(WHO_COLONIST, LocalRows, colonist, 6);
    const pal_t racer[] = { P('G', 0.9f, 0.5f, 0.15f), P('g', 0.6f, 0.28f, 0.08f), P('P', 0.95f, 0.55f, 0.6f), P('W', 1, 0.9f, 0.75f),
                            P('Y', 0.4f, 0.9f, 0.3f), P('K', 0.05f, 0.05f, 0.05f) };
    build_portrait(WHO_RACER, MeatballRows, racer, 6);
    const pal_t crusher[] = { P('A', 1, 0.4f, 0.1f), P('S', 0.6f, 0.35f, 0.2f), P('D', 0.28f, 0.16f, 0.1f), P('V', 1, 0.3f, 0.1f),
                              P('W', 1, 0.9f, 0.6f), P('K', 0.08f, 0.05f, 0.04f) };
    build_portrait(WHO_CRUSHER, RobotRows, crusher, 6);
    const pal_t null[] = { P('O', 0.22f, 0.08f, 0.35f), P('o', 0.05f, 0.02f, 0.1f), P('W', 0.85f, 0.6f, 1), P('K', 0.02f, 0.01f, 0.04f) };
    build_portrait(WHO_NULL, OrbRows, null, 4);
}

void hud_init(void)
{
    // the font atlas: 16 x 6 cells of 8 x 8 for ASCII 32..127, I4
    font_surf = surface_alloc(FMT_I4, 128, 48);
    uint8_t *f = font_surf.buffer;
    memset(f, 0, font_surf.stride * 48);
    for (size_t g = 0; g < sizeof font_glyphs / sizeof font_glyphs[0]; g++) {
        int code = (unsigned char)font_glyphs[g].ch;
        if (code < 32 || code >= 128) continue;
        int cx = (code - 32) % 16 * 8, cy = (code - 32) / 16 * 8;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 5; c++)
                if (font_glyphs[g].rows[r] & (1 << (4 - c))) {
                    int x = cx + c, y = cy + r;
                    uint8_t *b = &f[y * font_surf.stride + x / 2];
                    *b |= (x & 1) ? 0x0F : 0xF0;
                }
    }
    // a paw print
    static const char *paw[8] = { ".XX..XX.", ".XX..XX.", "X......X", "XX.XX.XX", "..XXXX..", ".XXXXXX.", ".XXXXXX.", "..XXXX.." };
    paw_surf = surface_alloc(FMT_I4, 8, 8);
    uint8_t *p = paw_surf.buffer;
    memset(p, 0, paw_surf.stride * 8);
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            if (paw[y][x] == 'X') p[y * paw_surf.stride + x / 2] |= (x & 1) ? 0x0F : 0xF0;
    build_portraits();
}

// ---------------------------------------------------------------- primitives

static color_t rgba(col3 c, float a) { return RGBA32(u8(c.r), u8(c.g), u8(c.b), u8(a)); }

static void rect(float x, float y, float w, float h, col3 c, float a)
{
    if (mode != M_RECT) {
        mode = M_RECT;
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    }
    int x0 = (int)floorf(x + 0.5f), y0 = (int)floorf(y + 0.5f), x1 = (int)floorf(x + w + 0.5f), y1 = (int)floorf(y + h + 0.5f);
    x0 = maxi(x0, 0); y0 = maxi(y0, 0); x1 = mini(x1, 320); y1 = mini(y1, 240);
    if (x1 <= x0 || y1 <= y0) return;
    rdpq_set_prim_color(rgba(c, a));
    rdpq_fill_rectangle(x0, y0, x1, y1);
}

static float text_width(const char *s, float scale) { return ((int)strlen(s) * FONT_ADVANCE - 1) * scale; }

// align: 0 left, 1 centre, 2 right
static float text_na(const char *s, int n, float x, float y, col3 c, float a, float scale, int align, bool shadow)
{
    if (n <= 0) return 0;
    float w = (n * FONT_ADVANCE - 1) * scale;
    if (align == 1) x -= w / 2;
    else if (align == 2) x -= w;
    x = floorf(x + 0.5f);
    y = floorf(y + 0.5f);
    if (mode != M_TEXT) {
        mode = M_TEXT;
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, PRIM), (TEX0, 0, PRIM, 0)));
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_mode_filter(FILTER_POINT);
        rdpq_tex_upload(TILE0, &font_surf, NULL);
    }
    for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
        float off = pass == 0 ? scale : 0;
        rdpq_set_prim_color(pass == 0 ? RGBA32(0, 0, 0, u8(a * 0.85f)) : rgba(c, a));
        float cx = x + off;
        for (int i = 0; i < n; i++) {
            unsigned ch = (unsigned char)s[i];
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            if (ch > 32 && ch < 128 && cx < 320 && cx + 5 * scale > 0) {
                int gx = (ch - 32) % 16 * 8, gy = (ch - 32) / 16 * 8;
                rdpq_texture_rectangle_scaled(TILE0, cx, y + off, cx + 5 * scale, y + off + 7 * scale, gx, gy, gx + 5, gy + 7);
            }
            cx += FONT_ADVANCE * scale;
        }
    }
    return w;
}

static float text(const char *s, float x, float y, col3 c, float scale, int align)
{
    return text_na(s, strlen(s), x, y, c, 1, scale, align, true);
}

static float text_a(const char *s, float x, float y, col3 c, float a, float scale, int align)
{
    return text_na(s, strlen(s), x, y, c, a, scale, align, true);
}

static void sprite_mask(surface_t *s, float x, float y, float px, col3 c, float a)
{
    if (mode != M_SPRITE) {
        mode = M_SPRITE;
        rdpq_set_mode_standard();
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_mode_filter(FILTER_POINT);
    }
    rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, PRIM), (TEX0, 0, PRIM, 0)));
    rdpq_set_prim_color(rgba(c, a));
    rdpq_tex_blit(s, x, y, &(rdpq_blitparms_t){ .scale_x = px, .scale_y = px });
}

static void paw(float x, float y, col3 c, float a)
{
    sprite_mask(&paw_surf, x + 1, y + 1, 1, C3(0, 0, 0), 0.8f * a);
    sprite_mask(&paw_surf, x, y, 1, c, a);
}

static void portrait(who_t who, float x, float y, float px)
{
    if (who <= WHO_NONE || who >= WHO_COUNT || !portrait_surf[who].buffer) return;
    rect(x - 1, y - 1, 14 * px + 2, 14 * px + 2, who_color(who), 1);
    rect(x, y, 14 * px, 14 * px, C3(0.08f, 0.05f, 0.12f), 1);
    if (mode != M_SPRITE) {
        mode = M_SPRITE;
        rdpq_set_mode_standard();
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_mode_filter(FILTER_POINT);
    }
    rdpq_mode_combiner(RDPQ_COMBINER_TEX);
    rdpq_mode_alphacompare(1);
    rdpq_tex_blit(&portrait_surf[who], x, y, &(rdpq_blitparms_t){ .width = 14, .height = 14, .scale_x = px, .scale_y = px });
    rdpq_mode_alphacompare(0);
}

static void bar(float x, float y, float w, float h, float frac, col3 c, int segments)
{
    rect(x - 1, y - 1, w + 2, h + 2, C3(0, 0, 0), 0.8f);
    rect(x, y, w, h, cmul(c, 0.25f), 0.9f);
    frac = clampf(frac, 0, 1);
    if (segments > 0) {
        float sw = w / segments;
        int lit = (int)ceilf(frac * segments - 0.001f);
        for (int i = 0; i < lit; i++) rect(x + i * sw, y, sw - 1, h, c, 1);
    } else {
        rect(x, y, w * frac, h, c, 1);
    }
}

static void panel(float x, float y, float w, float h, float a)
{
    rect(x, y, w, h, C3(0.05f, 0.02f, 0.08f), a);
    rect(x, y, w, 1, Cranberry, 1);
    rect(x, y + h - 1, w, 1, Cranberry, 1);
    rect(x, y, 1, h, Cranberry, 1);
    rect(x + w - 1, y, 1, h, Cranberry, 1);
    rect(x + 1, y + 1, w - 2, 1, Gold, 0.35f);
}

static void dim(float a) { rect(0, 0, 320, 240, C3(0.01f, 0, 0.03f), a); }

// Word wrap: the lines' starts and lengths
static int wrap(const char *s, int max_chars, int *starts, int *lens, int max_lines)
{
    int n = 0, len = strlen(s), i = 0;
    while (i < len && n < max_lines) {
        while (i < len && s[i] == ' ') i++;
        int line_start = i, last_break = -1, j = i;
        while (j < len && j - line_start < max_chars) {
            if (s[j] == ' ') last_break = j;
            j++;
        }
        int end = j;
        if (j < len && s[j] != ' ' && last_break > line_start) end = last_break;
        starts[n] = line_start;
        lens[n] = end - line_start;
        n++;
        i = end;
    }
    return n;
}

// ---------------------------------------------------------------- pieces

static void menu(float y)
{
    extern int menu_items(const char **labels);
    const char *labels[8];
    int n = menu_items(labels);
    for (int i = 0; i < n; i++) {
        bool sel = i == game.menu_index;
        col3 c = sel ? cmul(Gold, 0.8f + 0.2f * sinf(game.real_time * 8)) : White;
        text(labels[i], 160, y + i * 13, c, 1, 1);
        if (sel) paw(160 - text_width(labels[i], 1) * 0.5f - 14, y + i * 13 - 1, Cyan, 1);
    }
}

static void dialog_box(who_t who, const char *str, bool blocking, float time)
{
    // (with a screen each, the radio's across the line between them, as much in one's way as the other's)
    float y = blocking ? 168 : coop_split() ? 97 : 182, h = blocking ? 64 : 48, px = blocking ? 3 : 2;
    panel(6, y, 308, h, blocking ? 0.88f : 0.72f);
    float tx = 14;
    if (who != WHO_NONE) {
        portrait(who, 12, y + 8, px);
        tx = 12 + 14 * px + 8;
        text(who_name(who), tx, y + 6, who_color(who), 1, 0);
    }
    // the typewriter
    int len = strlen(str);
    int shown = blocking ? mini(len, (int)(time * 60)) : len;
    int max_chars = (int)((306 - tx) / FONT_ADVANCE);
    int starts[8], lens[8];
    int n = wrap(str, max_chars, starts, lens, 8);
    float ly = y + (who != WHO_NONE ? 17 : 8);
    int max_lines = blocking ? 5 : 3;
    for (int i = 0; i < n && i < max_lines; i++) {
        int vis = clampi(shown - starts[i], 0, lens[i]);
        text_na(str + starts[i], vis, tx, ly + i * 9, who == WHO_NONE ? C3(0.95f, 0.9f, 0.8f) : White, 1, 1, 0, true);
    }
    if (blocking && shown >= len && fmodf(game.real_time, 0.8f) < 0.5f) text(">", 304, y + h - 11, Gold, 1, 0);
}

static void logo(float y)
{
    text("THE ADVENTURES OF", 160, y, Gold, 1, 1);
    // SPARKY & LEO, each letter bobbing
    const char *s = "SPARKY & LEO";
    float scale = 3, x = 160 - text_width(s, scale) * 0.5f;
    for (int i = 0; s[i]; i++) {
        float bob = sinf(game.real_time * 3 + i * 0.6f) * 2;
        col3 c = i < 6 ? Cyan : i > 7 ? Gold : Pink;
        text_na(&s[i], 1, x, y + 12 + bob, c, 1, scale, 0, true);
        x += FONT_ADVANCE * scale;
    }
}

static void line2d(float x0, float y0, float x1, float y1, float w, col3 c, float a)
{
    if (mode != M_RECT) {
        mode = M_RECT;
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    }
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.5f) return;
    float nx = -dy / l * w * 0.5f, ny = dx / l * w * 0.5f;
    rdpq_set_prim_color(rgba(c, a));
    float A[2] = { x0 + nx, y0 + ny }, B[2] = { x1 + nx, y1 + ny }, C[2] = { x1 - nx, y1 - ny }, D[2] = { x0 - nx, y0 - ny };
    rdpq_triangle(&TRIFMT_FILL, A, B, C);
    rdpq_triangle(&TRIFMT_FILL, A, C, D);
}

static void hyperspace(float t)
{
    // stars stretched into streaks of light
    rstream R = rs_make(77);
    float k = clampf(t / 2, 0, 1);
    dim(0.2f + 0.5f * k);
    for (int i = 0; i < 90; i++) {
        float a = rs_range(&R, 0, 2 * PI), d0 = rs_range(&R, 0.05f, 1) * 320 * 0.6f;
        float len = (40 + rs_range(&R, 0, 300)) * k * k;
        float sp = fmodf(d0 + t * 900 * (0.5f + k), 320 * 0.7f);
        float bright = 0.7f + 0.3f * rs_frand(&R);
        float sx = 160 + cosf(a) * sp, sy = 120 + sinf(a) * sp;
        line2d(sx, sy, sx + cosf(a) * len, sy + sinf(a) * len, 1, C3(bright, 0.85f, 1), 0.9f);
    }
    if (t > 2.2f) {
        dim(clampf((t - 2.2f) * 2, 0, 1));
        rect(0, 0, 320, 240, White, clampf(1 - fabsf(t - 2.4f) * 4, 0, 1));
    }
}

// ---------------------------------------------------------------- playing

static void hearts(float x, float y, int health, col3 c)
{
    for (int i = 0; i < MAX_HEALTH; i++) {
        bool on = i < health;
        bool low = health <= 1 && on && fmodf(game.real_time, 0.6f) < 0.3f;
        paw(x + i * 11, y, on ? (low ? Red : c) : C3(0.2f, 0.15f, 0.25f), on ? 1 : 0.8f);
    }
}

static void catnip_count(float y)
{
    const char *cn = fmt("%d/%d", game.catnip, game.catnip_total);
    text(cn, 320 - SAFE_X, y + 1, Green, 1, 2);
    col3 leaf = C3(0.35f, 0.9f, 0.3f);
    float x = 320 - SAFE_X - text_width(cn, 1) - 11;
    rect(x + 2, y, 3, 3, leaf, 1);
    rect(x, y + 3, 3, 3, leaf, 1);
    rect(x + 4, y + 3, 3, 3, leaf, 1);
    rect(x + 3, y + 6, 1, 3, cmul(leaf, 0.6f), 1);
}

// What only one of them needs to know, in their own part of the screen: Sparky's from y0, Leo's
// from y1 (the same when they share it)
static void prompts(float y0, float y1, bool split)
{
    float T = game.real_time, at = split ? 88 : 150;
    repair_t *r = player.welder ? repair_near() : NULL;
    if (r) {
        if (r->enabled) {
            bool rewire = game.chapter == 10;
            text(player.welding ? (rewire ? "REWIRING..." : "WELDING...") : (rewire ? "HOLD B TO REWIRE" : "HOLD B TO WELD"), 160, y0 + at, Cyan, 1, 1);
            bar(110, y0 + at + 10, 100, 4, r->progress, Cyan, 0);
        } else {
            text("SEAL ALL THE CONDUITS FIRST", 160, y0 + at, Grey, 1, 1);
        }
    }
    if (player.interact >= 0 && playing()) text("B: TALK", 160, y0 + at + sinf(T * 6), White, 1, 1);
    if (player.cling) text("A: JUMP OFF   Z: LET GO", 160, y0 + at, Pink, 1, 1);
    if (!coop_driving() || !playing()) return;
    if (coop_can_go_to_leo() && !player.down && !r && player.interact < 0 && !player.cling) {
        float d = vdist(player.body.pos, buddies[coop.buddy].body.pos);
        bool hint = coop.to_leo_hint > 0 && d > (riding() ? 1500 : 600);
        if (hint || d > (riding() ? 6000 : 2500)) text("L: GO TO LEO", 160, y0 + at, Pink, 1, 1);
    }
    if (coop.interact >= 0 && (split || player.interact < 0)) text(split ? "B: TALK" : "LEO, B: TALK", 160, y1 + at + sinf(T * 6), Cyan, 1, 1);
    else if (split && !coop.down && rides[1].kind != RIDE_KART && vdist(player.body.pos, buddies[coop.buddy].body.pos) > (leo_riding() ? 6000 : 2500)) text("L: BACK TO SPARKY", 160, y1 + at, Cyan, 1, 1);
}

static const char *const how_sparky[2] = { "A JUMP (AGAIN IN AIR: SOMERSAULT)  B SWIPE", "Z IN AIR: GROUND POUND  Z+A: BACKFLIP" };
static const char *const how_leo[2] = { "A JUMP (AGAIN: FLAIL)  B SOUP CAN", "Z IN AIR: BELLY FLOP  L: BACK TO SPARKY" };

static void draw_playing(void)
{
    float T = game.real_time;
    bool split = coop_split();
    // each one's part of the screen: where it starts
    float ys = split && coop_swapped() ? 120 : 0, yl = split && !coop_swapped() ? 120 : 0;
    if (split) {
        // each of them: a tiny portrait and their paws, at the top of their own screen
        float ps = ys > 0 ? ys + 6 : SAFE_Y, pl = yl > 0 ? yl + 6 : SAFE_Y;
        portrait(player.big ? WHO_FLUFF : WHO_SPARKY, SAFE_X, ps, 1);
        hearts(SAFE_X + 19, ps + 3, player.health, Pink);
        portrait(WHO_LEO, SAFE_X, pl, 1);
        if (coop.down) text("BACK SOON", SAFE_X + 19, pl + 4, C3(0.6f, 0.8f, 1), 1, 0);
        else hearts(SAFE_X + 19, pl + 3, coop.health, Cyan);
        text(fmt("X%d", game.lives), SAFE_X + 78, ps + 4, White, 1, 0);
    } else {
        // paws (health), and lives: a tiny Sparky and the count
        hearts(SAFE_X, SAFE_Y, player.health, Pink);
        portrait(player.big ? WHO_FLUFF : WHO_SPARKY, SAFE_X, SAFE_Y + 12, 1);
        text(fmt("X%d", game.lives), SAFE_X + 17, SAFE_Y + 16, White, 1, 0);
    }
    catnip_count(SAFE_Y);
    part2_hud();
    // objective
    const char *obj = objective();
    if (obj[0]) text_a(obj, 160, split ? SAFE_Y + 18 : SAFE_Y + 1, Gold, 0.9f, 1, 1);

    // the boss's health
    if (game.boss >= 0 && enemies[game.boss].alive && !enemies[game.boss].dead) {
        enemy_t *b = &enemies[game.boss];
        float y = split ? SAFE_Y + 28 : SAFE_Y + 18;
        text(game.boss_name, 160, y, C3(0.95f, 0.65f, 0.45f), 1, 1);
        bar(90, y + 9, 140, 5, (float)b->hp / b->max_hp, Red, b->max_hp <= 28 ? b->max_hp : 0);
    }
    // chapter 4's gauges
    if (game.chapter == 4 && (game.crisis_on || game.repairs > 0)) {
        float o2 = game.oxygen;
        bool low = o2 < 0.25f && fmodf(T, 0.5f) < 0.25f;
        float y = SAFE_Y + 34;
        text("O2", SAFE_X, y, low ? Red : White, 1, 0);
        bar(SAFE_X + 16, y + 1, 70, 5, o2, o2 > 0.5f ? Green : o2 > 0.25f ? Gold : Red, 20);
        text("GRAV", SAFE_X, y + 10, Grey, 1, 0);
        bar(SAFE_X + 28, y + 11, 58, 3, clampf(1 - (1 - o2) * 1.3f, 0, 1), C3(0.7f, 0.5f, 1), 0);
        text("TEMP", SAFE_X, y + 18, Grey, 1, 0);
        bar(SAFE_X + 28, y + 19, 58, 3, o2, cadd(cmul(C3(1, 0.5f, 0.2f), o2), cmul(Cyan, 1 - o2)), 0);
        if (o2 < 0.5f) {
            // frost creeping in from the edges
            float f = (0.5f - o2) * 2;
            rect(0, 0, 320, 14 * f, C3(0.75f, 0.9f, 1), 0.25f * f);
            rect(0, 240 - 14 * f, 320, 14 * f, C3(0.75f, 0.9f, 1), 0.25f * f);
        }
    }
    prompts(ys, yl, split);

    // the controls, at the start of chapter 1
    bool teaching = game.chapter == 1 && game.chapter_time < 14 && playing();
    if (teaching) {
        float a = clampf(14 - game.chapter_time, 0, 1);
        for (int who = 0; who < (split ? 2 : 1); who++) {
            // (a screen each: just two lines, up out of the way)
            float y0 = split ? (who ? yl + 22 : ys + (ys > 0 ? 22 : 38)) : 36;
            if (!who && player.down) continue;   // (he's choosing where to come back)
            const char *const *how = who ? how_leo : how_sparky;
            panel(30, y0, 260, split ? 26 : 34, 0.6f * a);
            text_a(how[0], 160, y0 + 5, who ? Cyan : White, a, 1, 1);
            text_a(how[1], 160, y0 + 15, who ? Cyan : White, a, 1, 1);
            if (!split) text_a("C BUTTONS: CAMERA   R: RECENTRE", 160, y0 + 25, Grey, a, 1, 1);
        }
    }
    if (game.chapter == 5 && game.ch5_phase == 2 && game.trust > 0) {
        float y = split ? ys + 96 : 140;
        text("TRUST", 160, y, C3(1, 0.75f, 0.45f), 1, 1);
        bar(110, y + 10, 100, 5, game.trust, C3(1, 0.75f, 0.45f), 10);
    }
    bool radio = game.radio_time > 0 && playing();
    if (game.message_time > 0) {
        float a = clampf(game.message_time * 2, 0, 1);
        float scale = text_width(game.message, 2) < 290 ? 2 : 1;
        // (for both of them: across the line between their screens, or over the radio there)
        float y = split ? (radio ? 80 : 113) : teaching ? 80 : 64;
        text_a(game.message, 160, y, game.message_color, a, scale, 1);
    }
    if (radio) dialog_box(game.radio_line.who, game.radio_line.text, false, 10);
    if (player.down) {
        float a = clampf((2.2f - game.down_timer) * 0.4f, 0, 0.6f);
        if (split) rect(0, ys, 320, 120, C3(0.01f, 0, 0.03f), a);
        else dim(a);
        if (game.lives > 0 && coop_can_go_to_leo()) {
            text(coop.to_leo ? "COMING BACK BESIDE LEO" : "COMING BACK AT THE CHECKPOINT", 160, ys + 52, White, 1, 1);
            text(coop.to_leo ? "L: AT THE CHECKPOINT" : "L: BESIDE LEO", 160, ys + 68, Pink, 1, 1);
        }
    }
}

// ---------------------------------------------------------------- part two

static const char *ordinal(int n) { return n == 1 ? "ST" : n == 2 ? "ND" : n == 3 ? "RD" : "TH"; }

// where a point is on view cam's part of the screen, from y0 down, h high (false: behind the camera,
// or off it); dx, dy: which way it is from the middle
static bool screen_point(int cam, float y0, float h, vec3 p, float *sx, float *sy, float *dx, float *dy)
{
    const view_cam_t *k = &cams[cam];
    vec3 f = vnorm(vsub(k->look, k->pos));
    vec3 r = vnorm(vcross(V(0, 0, 1), f)), u = vcross(f, r);
    vec3 d = vsub(p, k->pos);
    float x = vdot(d, r), y = vdot(d, u), z = vdot(d, f);
    float l = sqrtf(x * x + y * y);
    *dx = l > 0 ? x / l : 0;
    *dy = l > 0 ? -y / l : -1;
    if (z < 50) return false;
    float focal = h < 200 ? 155 : 230;
    *sx = 160 + x / z * focal;
    *sy = y0 + h * 0.5f - y / z * focal;
    return *sx > 20 && *sx < 300 && *sy > y0 + (h < 200 ? 20 : 30) && *sy < y0 + h - (h < 200 ? 10 : 25);
}

// What one of them needs to know at the wheel: on the whole screen, or their half of it
static void ride_hud(int who, bool split)
{
    float T = game.real_time;
    float y0 = !split ? 0 : (who == 1) != coop_swapped() ? 120 : 0, h = split ? 120 : 240;
    bool low_half = y0 > 0;
    float y = !split ? SAFE_Y + 34 : low_half ? y0 + 24 : SAFE_Y + 18;
    float foot = !split || low_half ? 240 - SAFE_Y - 10 : 106;   // the bottom line
    // the controls, at the start
    bool teach = game.chapter_time < 12 && playing();
    if (race_active()) {
        float cd = race_countdown();
        if (cd > 0.6f) text(fmt("%d", (int)ceilf(cd - 0.6f)), 160, split ? y0 + 52 : 84, Gold, split ? 3 : 4, 1);
        text(fmt("LAP %d/%d", race_lap(who), race_laps()), SAFE_X, y, White, 1, 0);
        float c = race_clock();
        text(fmt("%d:%02d.%d", (int)c / 60, (int)c % 60, (int)(c * 10) % 10), SAFE_X, y + 10, Grey, 1, 0);
        int pl = !split && race_finished_place() ? race_finished_place() : race_place(who);
        if (!teach || !split) text(fmt("%d%s", pl, ordinal(pl)), 320 - SAFE_X, split ? foot - 12 : 196, pl == 1 ? Gold : White, split ? 2 : 3, 2);
    }
    // rings, and a pointer to the next one
    if (rings_total() > 0) {
        text(fmt("RINGS %d/%d", rings_passed(), rings_total()), SAFE_X, y, Gold, 1, 0);
        int n = ring_next();
        float sx, sy, dx, dy;
        if (n >= 0 && playing()) {
            if (screen_point(who, y0, h, ring_pos(n), &sx, &sy, &dx, &dy)) {
                text("+", sx, sy - 4, Gold, 1, 1);
            } else {
                float ax = 160 + dx * 120, ay = y0 + h * 0.5f + dy * (split ? 36 : 90);
                const char *arrow = fabsf(dx) > fabsf(dy) ? (dx > 0 ? ">" : "<") : (dy > 0 ? "V" : "^");
                if (fmodf(T, 0.6f) < 0.4f) text(arrow, ax, ay - 4, Gold, 2, 1);
            }
        }
    }
    // the rocket's boost
    if (rides[who].kind == RIDE_ROCKET && !(teach && split)) {
        text("BOOST", SAFE_X, foot - 12, Cyan, 1, 0);
        bar(SAFE_X + 34, foot - 11, 60, 5, rides[who].boost_meter, Cyan, 0);
    }
    if (!teach) return;
    float a = clampf(12 - game.chapter_time, 0, 1), py = split ? foot - 18 : 150;
    bool two = coop_gunner();
    panel(30, py, 260, two ? 34 : 24, 0.6f * a);
    col3 col = split && who ? Cyan : White;
    if (rides[who].kind == RIDE_ROCKET) {
        text_a("STICK: FLY (UP DIVES)  A: BOOST", 160, py + 4, col, a, 1, 1);
        text_a(!split ? "B: LASERS  Z: MISSILE" : who ? "B: LASERS  Z: MISSILE  L: TO SPARKY" : "B: LASERS  Z: MISSILE  L: TO LEO", 160, py + 14, col, a, 1, 1);
    } else {
        text_a("A: GAS  B: BRAKE  STICK: STEER", 160, py + 4, col, a, 1, 1);
        text_a("R: HOP  Z: FIRE A ROCKET (WHEN LOADED)", 160, py + 14, col, a, 1, 1);
    }
    if (two) text_a("LEO: STICK AIMS THE GUN  B FIRES", 160, py + 24, Cyan, a, 1, 1);
}

void part2_hud(void)
{
    if (game.chapter < 11 && game.p2_timer < 0) return;   // (chapter 10's way out has a clock too)
    float T = game.real_time;
    // a clock running down
    if (game.p2_timer >= 0) {
        int s = (int)ceilf(game.p2_timer);
        bool low = s <= 20;
        col3 c = low && fmodf(T, 0.5f) < 0.25f ? Red : low ? C3(1, 0.6f, 0.3f) : White;
        text(fmt("TIME %d:%02d", s / 60, s % 60), coop_split() ? 320 - SAFE_X : 160, SAFE_Y + 12, c, 1, coop_split() ? 2 : 1);
    }
    // the pirate flagship's hull
    float fh = flagship_health();
    if (fh >= 0) {
        float y = SAFE_Y + (coop_split() ? 28 : 22);
        text("PIRATE FLAGSHIP", 160, y, C3(0.95f, 0.65f, 0.45f), 1, 1);
        bar(90, y + 9, 140, 5, fh, Red, 0);
    }
    if (riding()) {
        bool split = leo_riding() && coop_split();
        ride_hud(0, split);
        if (split) ride_hud(1, true);
    }
    // rockets in the launcher / the bazooka
    // (each on their own screen, when they have one)
    if (coop_split()) {
        float ys = coop_swapped() ? 240 - SAFE_Y - 10 : 106, yl = coop_swapped() ? 106 : 240 - SAFE_Y - 10;
        if (leo_riding() && game.chapter_time < 12) return;   // (the controls are there)
        if (player.ammo > 0) text(fmt("ROCKETS x%d", player.ammo), SAFE_X, ys, C3(0.95f, 0.8f, 0.3f), 1, 0);
        if (coop.ammo > 0) text(fmt("ROCKETS x%d", coop.ammo), SAFE_X, yl, Cyan, 1, 0);
    } else {
        if (player.ammo > 0) text(fmt("ROCKETS x%d", player.ammo), SAFE_X, 240 - SAFE_Y - 10, C3(0.95f, 0.8f, 0.3f), 1, 0);
        if (coop_driving() && coop.ammo > 0) text(fmt("LEO'S ROCKETS x%d", coop.ammo), 320 - SAFE_X, 240 - SAFE_Y - 10, Cyan, 1, 2);
    }
    if (ride.kind == RIDE_TRUCK && game.chapter == 18) text(fmt("ABOARD %d/3", ride.aboard), SAFE_X, SAFE_Y + 34, Cyan, 1, 0);
}

// ---------------------------------------------------------------- screens

static void draw_title(void)
{
    dim(0.25f);
    logo(36);
    portrait(WHO_SPARKY, 104, 80, 3);
    portrait(WHO_LEO, 174, 80, 3);
    text("&", 160, 96, Pink, 2, 1);
    panel(80, 131, 160, 59, 0.7f);
    menu(138);
    // the chapter picked: its records
    extern bool menu_on_chapter(void);
    if (menu_on_chapter()) {
        int c = game.select_chapter - 1;
        text(story_get(game.select_chapter)->title, 160, 194, Pink, 1, 1);
        if (settings.best_time[c]) {
            int s = settings.best_time[c];
            text(fmt("BEST: %d CATNIP%s  %d:%02d", settings.best_catnip[c], settings.all_catnip & (1 << c) ? " (ALL)" : "", s / 60, s % 60), 160, 203, Grey, 1, 1);
        }
    } else if (coop.on) {
        text("YOU'LL CHOOSE WHO'S WHO WHEN YOU START", 160, 196, C3(0.6f, 0.8f, 1), 1, 1);
    } else if (input_plugged_port(1)) {
        text("PAD 2: PRESS START TO JOIN IN", 160, 196, C3(0.6f, 0.8f, 1), 1, 1);
    }
    text("STORY: REID GRAVES & CHATGPT", 160, 214, Grey, 1, 1);
    text_a(input_plugged() ? "A / START TO SELECT" : "PLUG A CONTROLLER INTO PORT 1", 160, 225, Grey, 0.7f, 1, 1);
}

// Two players: who's Sparky, who's Leo?
static void draw_select(void)
{
    static const col3 tag[2] = { { 1, 0.55f, 0.7f }, { 0.45f, 0.85f, 1 } };
    float T = game.real_time;
    dim(0.6f);
    text("WHO'S WHO?", 160, 24, Gold, 2, 1);
    for (int w = 0; w < 2; w++) {
        float x = w ? 228 : 92;
        panel(x - 52, 52, 104, 132, 0.85f);
        portrait(w ? WHO_LEO : WHO_SPARKY, x - 28, 62, 4);
        text(w ? "LEO" : "SPARKY", x, 126, w ? Cyan : Pink, 2, 1);
        // whoever's on this one, player 1 above player 2
        for (int p = 0; p < 2; p++) {
            if (game.pick[p] != w) continue;
            float y = 148 + p * 16;
            bool in = game.picked[p];
            bool clash = game.pick_clash > 0 && !in && fmodf(T, 0.2f) < 0.1f;
            col3 c = clash ? Red : in ? tag[p] : cmul(tag[p], 0.7f + 0.3f * sinf(T * 6 + p));
            if (in) rect(x - 44, y - 3, 88, 13, cmul(tag[p], 0.35f), 0.9f);
            text(fmt(in ? "PLAYER %d OK!" : w ? "< PLAYER %d" : "PLAYER %d >", p + 1), x, y, c, 1, 1);
        }
    }
    text(game.pick_clash > 0 ? "THAT ONE'S TAKEN!" : "LEFT / RIGHT: CHOOSE    A: OK    B: BACK", 160, 198, game.pick_clash > 0 ? Red : White, 1, 1);
    text("SPARKY HAS THE NINE LIVES AND THE CLAWS.", 160, 214, Grey, 1, 1);
    text("LEO HAS THUMBS, AND SOUP.", 160, 224, Grey, 1, 1);
}

static void draw_story(void)
{
    dim(0.72f);
    const story_chapter_t *ch = story_get(game.chapter);
    bool outro = game.after != AFTER_PLAY;
    text(outro ? fmt("CHAPTER %d - EPILOGUE", game.chapter) : fmt("CHAPTER %d", game.chapter), 160, 22, Grey, 1, 1);
    text(ch->title, 160, 34, Gold, text_width(ch->title, 2) < 300 ? 2 : 1, 1);
    text(ch->place, 160, 54, Pink, 1, 1);
    if (game.page >= game.page_count) return;
    const line_t *l = &game.pages[game.page];
    panel(16, 72, 288, 130, 0.88f);
    float tx = 26;
    if (l->who != WHO_NONE) {
        portrait(l->who, 26, 84, 4);
        tx = 26 + 56 + 10;
        text(who_name(l->who), tx, 82, who_color(l->who), 1, 0);
    }
    int len = strlen(l->text), shown = mini(len, (int)(game.state_time * 70));
    int starts[14], lens[14];
    int n = wrap(l->text, (int)((296 - tx) / FONT_ADVANCE), starts, lens, 14);
    for (int i = 0; i < n && i < 12; i++) {
        int vis = clampi(shown - starts[i], 0, lens[i]);
        text_na(l->text + starts[i], vis, tx, (l->who != WHO_NONE ? 94 : 84) + i * 10, l->who == WHO_NONE ? C3(0.95f, 0.9f, 0.8f) : White, 1, 1, 0, true);
    }
    text(fmt("%d / %d", game.page + 1, game.page_count), 296, 192, Grey, 1, 2);
    if (shown >= len && fmodf(game.real_time, 0.8f) < 0.5f) text("PRESS A", 160, 212, Gold, 1, 1);
}

static void draw_question(void)
{
    // the question in a dialog box, the answers in a list above it
    dialog_box(game.q_who, game.q_text, true, 1000);
    int n = game.q_n;
    float h = 12 * n + 10, y0 = 160 - h;
    panel(30, y0, 260, h, 0.9f);
    for (int i = 0; i < n; i++) {
        bool sel = i == game.q_choice;
        col3 c = sel ? cmul(Gold, 0.8f + 0.2f * sinf(game.real_time * 8)) : White;
        float y = y0 + 6 + i * 12;
        if (sel) paw(38, y - 1, Cyan, 1);
        text(game.q_opts[i], 52, y, c, 1, 0);
    }
}

static void draw_clear(void)
{
    dim(0.55f);
    float T = game.state_time;
    text("CHAPTER CLEAR!", 160, 50 + sinf(T * 3) * 2, Gold, 3, 1);
    text(story_get(game.chapter)->title, 160, 78, Pink, 1, 1);
    panel(70, 96, 180, 70, 0.88f);
    int secs = (int)game.chapter_time;
    text(fmt("CATNIP   %d / %d", game.catnip, game.catnip_total), 90, 106, Green, 1, 0);
    text(fmt("TIME     %d:%02d", secs / 60, secs % 60), 90, 120, White, 1, 0);
    text(fmt("LIVES    %d", game.lives), 90, 134, Cyan, 1, 0);
    if (game.catnip_total > 0 && game.catnip == game.catnip_total) text("ALL CATNIP! PURRFECT!", 160, 150, Gold, 1, 1);
    else if (game.new_record) text("NEW RECORD!", 160, 150, Gold, 1, 1);
    if (T > 1.5f && fmodf(T, 0.8f) < 0.5f) text("PRESS A", 160, 190, Gold, 1, 1);
}

static void draw_game_over(void)
{
    dim(0.7f);
    bool air = game.chapter == 4 && game.oxygen <= 0;
    text(air ? "OUT OF OXYGEN" : "GAME OVER", 160, 70, Red, 3, 1);
    text(air ? "SPARKY PASSED OUT IN THE COLD..." : "ALL NINE LIVES USED UP!", 160, 100, Grey, 1, 1);
    panel(100, 120, 120, 44, 0.88f);
    menu(130);
}

static void draw_end(void)
{
    dim(0.85f);
    float T = game.state_time;
    text("THE END", 160, 56, Gold, 3, 1);
    portrait(WHO_SPARKY, 76, 86, 3);
    portrait(WHO_LEO, 139, 86, 3);
    portrait(WHO_FLUFF, 202, 86, 3);
    text("THE ADVENTURE WAS FAR FROM OVER,", 160, 140, Pink, 1, 1);
    text("AND SPARKY, LEO AND FLUFFERNUTTER WERE READY", 160, 152, Grey, 1, 1);
    text("FOR WHATEVER CAME NEXT.", 160, 162, Grey, 1, 1);
    text("THANKS FOR PLAYING!", 160, 190, White, 1, 1);
    if (T > 2 && fmodf(T, 0.8f) < 0.5f) text("PRESS A", 160, 210, Gold, 1, 1);
}

void hud_draw(void)
{
    mode = M_NONE;
    rdpq_set_scissor(0, 0, 320, 240);
    switch (game.state) {
    case GS_TITLE: draw_title(); break;
    case GS_SELECT: draw_select(); break;
    case GS_STORY: draw_story(); break;
    case GS_PLAYING: draw_playing(); break;
    case GS_CUTSCENE:
        if (game.hyper_time >= 0) hyperspace(game.hyper_time);
        if (game.convo_i < game.convo_n) dialog_box(game.convo[game.convo_i].who, game.convo[game.convo_i].text, true, game.convo_time);
        break;
    case GS_QUESTION: draw_question(); break;
    case GS_PAUSED:
        draw_playing();
        dim(0.5f);
        panel(80, 52, 160, 136, 0.88f);
        text("PAUSED", 160, 62, Gold, 2, 1);
        text(fmt("CHAPTER %d", game.chapter), 160, 80, Grey, 1, 1);
        menu(102);
        break;
    case GS_CLEAR: draw_clear(); break;
    case GS_GAMEOVER: draw_game_over(); break;
    case GS_END: draw_end(); break;
    }
}

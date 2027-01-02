/* Slim's Endgame 1.0.6: the Raritanium counter in the Mining Vehicle (the user, 29 Dec: Tabora's and Grelbin's own
 * crystal / moonstone counter, mirrored, the raritanium in it, the game's text; drawn by the port).
 *
 * The game's counter (counter_meter_draw, L08 0x3DB518: two frame shapes of the level's UI, 0xAC tinted 0x60442D00
 * and 0xAD tinted 0x55F0C070, an icon GetIconFrame(0xEAA2, crystal or moonstone) 32 across, the count in the small
 * font, 0x80F0F0F0, centred) can't be drawn from a mod in the vehicle, so it is drawn the same way here:
 *   - the frame: the counter's outline traced from the user's mockup (in HUD units, 512 x 416), mirrored as the
 *     mockup has it, in the vehicle HUD's three bands (a pale rim, a dark band, the blue line, the dark fill), the
 *     game's own tints (the dark 0x002D44 at 75%, the line 0x70C0F0 at 66%, the rim as the vehicle's message bar has
 *     it, sampled from the user's screenshot), built once
 *     as one picture (4 x 4 samples a pixel) and drawn under the game's 2D (on_overlay_phases' UNDER_HUD layer);
 *   - the icon and the count: 1.0.23 (the user: the game itself draws it with its own drawing functions, so texture
 *     packs replace them) drawn by the game's own routines, as counter_meter_draw draws its own: the icon
 *     hud_draw_sprite_gradient(GetIconFrame(0xEAA2, 3), ...) 32 across (frame 3, the raritanium the vehicle's meter
 *     shows), the count text_draw_centered_small(x, y, 0x80F0F0F0, ...): the Items menu's raritanium (the save's,
 *     progress +4), stepping one at a time every 10 frames toward it as the game's counter does (a jump when it is far
 *     off), the icon popping as it rises. They have to be drawn while the game draws its 2D: its UI calls the draw of
 *     each of its four level hook slots there (level_run_callbacks_and_draw: g_ui->hooks[0..3], their answers ORed; the
 *     vehicle's status HUD has slot 1, Tabora's and Grelbin's crystal counter slot 2; 0 and 3 are set by nothing). Slot
 *     3's draw is set (the level's ui_set_hook, by name) to Item_VersionColor's address, a hook point the mod has: its
 *     call there, in play (game mode 0; only the vendor's list, in its own mode, calls it otherwise), draws them and
 *     answers 0, so the game goes on as before. 1.0.6-1.0.22 made pictures of the icon and the font from the game's
 *     texels, which a pack can't replace (a tester, 30 Dec).
 * Only in the Mining Vehicle (class 0xEEF at hero +0x1830) on Tabora and Grelbin, while he plays (not in space, at
 * the Ship Shack, on the glider). Placed where the mockup has it: right of the middle, above the vehicle's message
 * bar. With the setting hud_edges (OpenRAC's Graphics > HUD at Edges, which a mod can't read) it goes out to the
 * right with the bar (1.0.9: all the way, the count drawn here too). */
#define RC_N 9
static const float RC_POLY[4][RC_N * 2] = { /* the outline, then its rim, band and line inside it (HUD units; y down) */
    {28.57f, 7.08f, 62.26f, 7.08f, 69.09f, 0.00f, 103.20f, 0.00f, 110.31f, 7.70f, 110.31f, 36.34f, 103.49f, 45.28f, 7.39f, 45.28f, 0.00f, 35.73f},
    {29.74f, 10.32f, 63.46f, 10.32f, 70.29f, 3.23f, 101.97f, 3.23f, 107.32f, 9.04f, 107.32f, 35.18f, 102.08f, 42.04f, 8.78f, 42.04f, 4.11f, 36.01f},
    {30.58f, 12.63f, 64.32f, 12.63f, 71.14f, 5.54f, 101.08f, 5.54f, 105.19f, 10.00f, 105.19f, 34.35f, 101.08f, 39.73f, 9.78f, 39.73f, 7.05f, 36.21f},
    {31.02f, 13.86f, 64.78f, 13.86f, 71.60f, 6.78f, 100.61f, 6.78f, 104.06f, 10.51f, 104.06f, 33.90f, 100.54f, 38.50f, 10.31f, 38.50f, 8.62f, 36.32f}};
#define RC_W 111.0f   /* the frame's size (HUD units) */
#define RC_H 46.0f
#define RC_RIGHT 55.0f  /* its right end this far left of the screen's right edge */
#define RC_BOTTOM 59.0f /* its bottom this far over the screen's bottom (416 lines) */
#define RC_ICON_X 86.1f /* the icon's middle, the count's middle (frame units; the 2D's units are 1.083 times as tall as wide) */
#define RC_ICON_Y 24.0f
#define RC_ICON 32.0f
#define RC_TEXT_X 43.5f
#define RC_TEXT_Y 29.0f
#define RC_PPU 6 /* the picture's pixels a unit */
static int g_rc_img = -1, g_rc_shown = -1, g_rc_armed = -9, g_rc_drawn = -1;
static float g_rc_a, g_rc_pop = 1.0f, g_rc_side; /* g_rc_side: the move out to the right (HUD units), the last overlay's */

static int rc_in(int k, float x, float y) { /* even-odd */
    const float* p = RC_POLY[k];
    int i, j, in = 0;
    for (i = 0, j = RC_N - 1; i < RC_N; j = i++)
        if ((p[2 * i + 1] > y) != (p[2 * j + 1] > y) &&
            x < p[2 * j] + (y - p[2 * j + 1]) * (p[2 * i] - p[2 * j]) / (p[2 * i + 1] - p[2 * j + 1]))
            in = !in;
    return in;
}
static void rc_over(float* c, float* a, float r, float g, float b, float al) { /* (r, g, b, al) over what is there */
    float o = al + *a * (1.0f - al);
    if (o <= 0.0f) return;
    c[0] = (r * al + c[0] * *a * (1.0f - al)) / o, c[1] = (g * al + c[1] * *a * (1.0f - al)) / o, c[2] = (b * al + c[2] * *a * (1.0f - al)) / o;
    *a = o;
}
static int rc_frame(void) {
    static uint8_t px[(int)RC_W * RC_PPU * (int)RC_H * RC_PPU * 4];
    const int W = (int)RC_W * RC_PPU, H = (int)RC_H * RC_PPU;
    openrac_overlay_image im;
    int x, y, sx, sy;
    if (g_rc_img >= 0) return g_rc_img > 0;
    g_rc_img = 0;
    if (g_api->api_minor < 41 || !g_api->overlay_image_create) return 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            float r = 0, g = 0, b = 0, al = 0;
            uint8_t* q = &px[(y * W + x) * 4];
            for (sy = 0; sy < 4; sy++)
                for (sx = 0; sx < 4; sx++) {
                    float u = ((float)x + ((float)sx + 0.5f) / 4.0f) / (float)RC_PPU, v = ((float)y + ((float)sy + 0.5f) / 4.0f) / (float)RC_PPU;
                    float c[3] = {0, 0, 0}, a = 0;
                    if (!rc_in(0, u, v)) continue;
                    rc_over(c, &a, 0.0f, 45.0f, 68.0f, 0.75f);                       /* the dark: 0x60442D00 */
                    if (!rc_in(1, u, v)) rc_over(c, &a, 186.0f, 243.0f, 255.0f, 0.66f); /* the rim: the vehicle bar's own, sampled */
                    else if (rc_in(2, u, v) && !rc_in(3, u, v)) rc_over(c, &a, 112.0f, 192.0f, 240.0f, 0.66f); /* the line: 0x55F0C070 */
                    r += c[0] * a, g += c[1] * a, b += c[2] * a, al += a;
                }
            q[3] = (uint8_t)(al * 255.0f / 16.0f + 0.5f);
            q[0] = al > 0 ? (uint8_t)(r / al + 0.5f) : 0, q[1] = al > 0 ? (uint8_t)(g / al + 0.5f) : 0, q[2] = al > 0 ? (uint8_t)(b / al + 0.5f) : 0;
        }
    im.size = sizeof im, im.flags = OPENRAC_OVERLAY_IMAGE_SMOOTH, im.width = W, im.height = H, im.rgba = px;
    g_rc_img = g_api->overlay_image_create(g_mod, &im);
    if (g_rc_img < 1) g_rc_img = 0;
    return g_rc_img > 0;
}
static int rc_wanted(void) {
    uint32_t v = rd32(D->hero + 0x1830u);
    return mining_level() >= 0 && (int32_t)rd32(R(D->game_mode)) == 0 && in_ram(hero_moby()) && in_ram(v) && rd16(v + 0xAA) == 0xEEF;
}
/* The game's routines (names in each disc's build): the level's ui_set_hook (Tabora's copy, then Grelbin's), GetIconFrame,
 * hud_draw_sprite_gradient, text_draw_centered_small; and Item_VersionColor's address, slot 3's draw. */
static const char* const RC_FN[3][5] = {
    {"func_L08_00318F90", "func_L19_0030A480", "func_0028E588", "func_0028EA58", "func_0027FAA8"}, /* ntsc */
    {"func_L08_0031A090", "func_L19_0030B458", "func_0028EDF0", "func_0028F2C0", "func_002801B8"}, /* ntsc2 */
    {"func_L08_0031ACF8", "func_L19_0030C020", "func_0028EE08", "func_0028F2D8", "func_00280050"}, /* pal */
};
typedef int32_t (*rc_hook_fn)(uint32_t, uint32_t, uint32_t);
typedef int32_t (*rc_frame_fn)(int32_t, int32_t);
typedef void (*rc_sprite_fn)(int32_t, int32_t, int32_t, int32_t, int32_t, uint32_t);
typedef int32_t (*rc_text_fn)(int32_t, int32_t, uint64_t, uint32_t, int32_t);
static int rc_slot(uint32_t draw) { /* slot 3's draw set (draw) or cleared (0); 1 done */
    const char* const* f = RC_FN[D - DISCS];
    rc_hook_fn set = (rc_hook_fn)g_api->function(f[0]);
    if (!set) set = (rc_hook_fn)g_api->function(f[1]);
    return set && set(0, draw, 3) == 1;
}
/* Each tick, from hud_tick: the fade, the count's steps, slot 3. Returns 1 while the counter is up. */
static int rc_tick(void) {
    int32_t now = raritanium_now();
    int want = g_api->api_minor >= 41 && SE_UP(SED_RARITANIUM_COUNTER) && rc_wanted();
    g_rc_a += want ? 0.1f : -0.1f;
    if (g_rc_a > 1.0f) g_rc_a = 1.0f;
    if (g_rc_a <= 0.0f) {
        g_rc_a = 0.0f, g_rc_shown = -1;
        if (g_rc_armed == g_level && rc_slot(0)) g_rc_armed = -9;
        return 0;
    }
    if (g_rc_armed != g_level && g_version_color_original) { /* the hook answers slot 3 (else the game's would stop the HUD) */
        if (rc_slot(ol_tramp())) g_rc_armed = g_level; /* Item_VersionColor in this level (outlines.h) */
        else if (g_rc_armed != -g_level - 100) g_rc_armed = -g_level - 100, log_("Raritanium counter: the level's ui_set_hook not found (frame only)", 0);
    }
    if (g_rc_shown < 0 || now < g_rc_shown - 50 || now > g_rc_shown + 50) g_rc_shown = now; /* first shown, or far off: at once */
    else if (g_now % 10 == 0 && g_rc_shown != now) {
        if (g_rc_shown < now) g_rc_shown++, g_rc_pop = 0.0f; /* the game's counter: one a step, the icon popping */
        else g_rc_shown--;
    }
    if (g_rc_pop < 1.0f) g_rc_pop += 0.125f;
    return 1;
}
/* Slot 3's draw, in the game's 2D (Item_VersionColor's hook, version_color): the icon and the count by the game's own
 * routines, once a frame, in play. Returns 1 if it was that call: slot 3 is called with no arguments before the HUD is
 * drawn, and only the vendors' lists call Item_VersionColor themselves, so with slot 3 set the frame's first call out
 * of a vendor list is it. Slot 3's answer is 0 each time (version_color), or the game would skip the HUD and menus. */
static int rc_armed(void) { return g_rc_armed == g_level; }
static int rc_game(void) {
    const char* const* f = RC_FN[D - DISCS];
    rc_frame_fn frame = (rc_frame_fn)g_api->function(f[2]);
    rc_sprite_fn sprite = (rc_sprite_fn)g_api->function(f[3]);
    rc_text_fn text = (rc_text_fn)g_api->function(f[4]);
    openrac_gaddr saved = 0, room;
    float sw, sh, x0, y0, w;
    uint32_t a, k;
    char t[12];
    int n = 0, i;
    if (g_rc_armed != g_level || g_rc_drawn == g_now) return 0;
    g_rc_drawn = g_now; /* the frame's first: slot 3 is called before the HUD is drawn */
    if (g_rc_a <= 0.0f || !frame || !sprite || !text || (int32_t)rd32(R(D->game_mode)) != 0) return 1;
    sw = (float)(int32_t)rd32(D->screen), sh = (float)(int32_t)rd32(D->screen + 4u);
    if (sw < 300.0f || sw > 800.0f) sw = 512.0f;
    if (sh < 300.0f || sh > 600.0f) sh = 416.0f;
    x0 = sw - RC_RIGHT - RC_W + g_rc_side, y0 = sh - RC_BOTTOM - RC_H;
    a = (uint32_t)(g_rc_a * 128.0f + 0.5f);
    room = g_api->stack_push(32, &saved);
    for (k = 0; k < 16u; k += 4u) wr32(room + k, a << 24 | 0x808080u); /* the corners: the texture as it is, faded */
    w = RC_ICON * g_rc_pop;
    if (w >= 1.0f) {
        int iw = (int)(w + 0.5f), ih = (int)(w * sh / 416.0f + 0.5f);
        sprite(frame(0xEAA2, 3), (int)(x0 + RC_ICON_X) - iw / 2, (int)(y0 + RC_ICON_Y) - ih / 2, iw, ih, room);
    }
    put_int(t, &n, g_rc_shown > 0 ? g_rc_shown : 0);
    for (i = 0; i < n; i++) wr8(room + 16u + (uint32_t)i, (uint8_t)t[i]);
    wr8(room + 16u + (uint32_t)n, 0);
    text((int)(x0 + RC_TEXT_X), (int)(y0 + RC_TEXT_Y - 8.0f), (uint64_t)a << 24 | 0xF0F0F0u, room + 16u, n);
    g_api->stack_pop(saved);
    return 1;
}
/* Under the game's 2D: the frame (the game draws the icon and the count over it: rc_game), the game's 4:3 screen kept in
 * the middle of the picture. */
static void rc_overlay(const openrac_overlay* o) {
    float xy[8], uv[8], aspect, kx, ky, sh, sw, x0, y0;
    uint32_t a;
    if (g_rc_a <= 0.0f || o->size < offsetof(openrac_overlay, aspect) + sizeof(float) || !o->image_quad || !rc_frame()) return;
    aspect = o->aspect > 0.1f ? o->aspect : 4.0f / 3.0f;
    kx = aspect > 4.0f / 3.0f ? (4.0f / 3.0f) / aspect : 1.0f, ky = aspect < 4.0f / 3.0f ? aspect / (4.0f / 3.0f) : 1.0f;
    sw = (float)(int32_t)rd32(D->screen), sh = (float)(int32_t)rd32(D->screen + 4u);
    if (sw < 300.0f || sw > 800.0f) sw = 512.0f;
    if (sh < 300.0f || sh > 600.0f) sh = 416.0f;
    g_rc_side = 0.0f;
    if (S.hud_edges && aspect > 4.0f / 3.0f) g_rc_side = (float)(int)(256.0f * (aspect / (4.0f / 3.0f) - 1.0f)); /* the bar's move out (the HD HUD's) */
    x0 = sw - RC_RIGHT - RC_W + g_rc_side, y0 = sh - RC_BOTTOM - RC_H;
#define RC_OX(x) (256.0f + ((x) - 256.0f) * kx)
#define RC_OY(y) (224.0f + ((y) / sh * 448.0f - 224.0f) * ky)
    a = 0xFFFFFF00u | (uint32_t)(g_rc_a * 255.0f);
    xy[0] = RC_OX(x0), xy[1] = RC_OY(y0), xy[2] = RC_OX(x0 + RC_W), xy[3] = xy[1];
    xy[4] = xy[0], xy[5] = RC_OY(y0 + RC_H), xy[6] = xy[2], xy[7] = xy[5];
    uv[0] = 0, uv[1] = 0, uv[2] = 1, uv[3] = 0, uv[4] = 0, uv[5] = 1, uv[6] = 1, uv[7] = 1;
    o->image_quad(o->context, g_rc_img, xy, uv, a);
#undef RC_OX
#undef RC_OY
}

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
 *   - the icon: the game's raritanium (0xEAA2's frame 3, the one the vehicle's own meter shows), read from the
 *     level's HUD bank 1 (kept in memory: emblems.h's tables), its palette and pixels made into a picture;
 *   - the count: as text_draw_centered_small draws it (the font of GetEffectTextureDescriptor(1) and g_font_glyphs_small,
 *     centred by text_measure_width_small, scale 1, 0x80F0F0F0): hud_text_set, which the port draws with those same
 *     game functions after the HUD, the Items menu's raritanium (the save's, progress +4), stepping one at a time every 10 frames toward
 *     it as the game's counter does (a jump when it is far off), the icon popping as it rises.
 * Only in the Mining Vehicle (class 0xEEF at hero +0x1830) on Tabora and Grelbin, while he plays (not in space, at
 * the Ship Shack, on the glider). Placed where the mockup has it: right of the middle, above the vehicle's message
 * bar. With the setting hud_edges (OpenRAC's Graphics > HUD at Edges, which a mod can't read) it goes out to the
 * right with the bar, as far as the count can follow (a HUD line is drawn in the game's 4:3 screen only). */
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
static int g_rc_img = -1, g_rc_icon = -1, g_rc_icon_level = -2, g_rc_shown = -1, g_rc_on;
static uint32_t g_rc_icon_from;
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
/* The game's raritanium icon (0xEAA2's frame 3) as a picture, again when the level's HUD bank changes. */
static void rc_icon(void) {
    em_tab t;
    uint32_t r, e, img, pd;
    int k, pair = -1, pal, im, w, h, i;
    static uint8_t px[64 * 64 * 4];
    openrac_overlay_image o;
    if (g_rc_icon_level == g_level && g_rc_icon >= 0) return;
    if (!em_tables(&t)) return;
    for (r = t.elt, k = 0; k < 1024 && rd16(r) != 0xFFFFu; k++, r += 8u)
        if (rd16(r) == 0xEAA2u) { pair = rd16(r + 2u) > 3 ? rd16(r + 4u) + 3 : -1; break; }
    if (pair < 0 || pair >= rd16(t.hdr + 2u)) return;
    pal = em_pal(&t, pair), im = em_img(&t, pair), e = t.ea + 8u * (uint32_t)im, img = rd32(e);
    pd = rd32(t.eb + 8u * (uint32_t)pal), w = 1 << rd8(e + 6u), h = 1 << rd8(e + 7u);
    if (!em_in1(t.hdr + 0x34u, im) || !in_ram(img) || !in_ram(pd) || w > 64 || h > 64) {
        if (g_rc_icon_level != g_level) log_("Raritanium counter: the icon isn't in memory (frame and count only)", 0);
        g_rc_icon_level = g_level;
        return;
    }
    if (g_rc_icon > 0 && g_rc_icon_from == img + pd) { g_rc_icon_level = g_level; return; }
    for (i = 0; i < w * h; i++) {
        uint32_t c = em_col(pd, rd8(img + (uint32_t)i)), a = (c >> 24) * 2u;
        px[4 * i] = (uint8_t)c, px[4 * i + 1] = (uint8_t)(c >> 8), px[4 * i + 2] = (uint8_t)(c >> 16), px[4 * i + 3] = (uint8_t)(a > 255u ? 255u : a);
    }
    if (g_rc_icon > 0 && g_api->overlay_image_destroy) g_api->overlay_image_destroy(g_mod, g_rc_icon);
    o.size = sizeof o, o.flags = OPENRAC_OVERLAY_IMAGE_SMOOTH, o.width = w, o.height = h, o.rgba = px;
    g_rc_icon = g_api->overlay_image_create(g_mod, &o);
    if (g_rc_icon < 1) g_rc_icon = 0;
    g_rc_icon_from = img + pd, g_rc_icon_level = g_level;
}
static int rc_wanted(void) {
    uint32_t v = rd32(D->hero + 0x1830u);
    return mining_level() >= 0 && (int32_t)rd32(R(D->game_mode)) == 0 && in_ram(hero_moby()) && in_ram(v) && rd16(v + 0xAA) == 0xEEF;
}
/* Each tick, from hud_tick: the fade, the count's steps and its line. Returns 1 while the counter has the line. */
static int rc_tick(void) {
    static char line[16];
    int32_t now = raritanium_now();
    int want = g_api->api_minor >= 41 && rc_wanted();
    g_rc_a += want ? 0.1f : -0.1f;
    if (g_rc_a > 1.0f) g_rc_a = 1.0f;
    if (g_rc_a <= 0.0f) {
        g_rc_a = 0.0f, g_rc_shown = -1;
        if (g_rc_on) g_rc_on = 0, g_api->hud_text_set(g_mod, 0, 0);
        return 0;
    }
    rc_icon();
    if (g_rc_shown < 0 || now < g_rc_shown - 50 || now > g_rc_shown + 50) g_rc_shown = now; /* first shown, or far off: at once */
    else if (g_now % 10 == 0 && g_rc_shown != now) {
        if (g_rc_shown < now) g_rc_shown++, g_rc_pop = 0.0f; /* the game's counter: one a step, the icon popping */
        else g_rc_shown--;
    }
    if (g_rc_pop < 1.0f) g_rc_pop += 0.125f;
    if (g_api->hud_text_set) {
        openrac_hud_text t;
        int j, n = 0, sw = (int32_t)rd32(D->screen), sh = (int32_t)rd32(D->screen + 4u);
        float x0 = (float)(sw > 300 && sw < 800 ? sw : 512) - RC_RIGHT - RC_W + g_rc_side, y0 = (float)(sh > 300 && sh < 600 ? sh : 416) - RC_BOTTOM - RC_H;
        for (j = 0; j < (int)sizeof t; j++) ((uint8_t*)&t)[j] = 0;
        put_int(line, &n, g_rc_shown > 0 ? g_rc_shown : 0), line[n] = 0;
        for (j = 0; line[j] && j < 15; j++) t.text[j] = line[j];
        t.x = (x0 + RC_TEXT_X) / 512.0f, t.y = (y0 + RC_TEXT_Y) / 416.0f, t.scale = 1.0f;
        t.rgba[0] = t.rgba[1] = t.rgba[2] = 240, t.rgba[3] = (uint8_t)(g_rc_a * 255.0f);
        t.flags = 0; /* the port's "large" font is the game's texture 1 with g_font_glyphs_small (0x263B50), the font
                      * text_draw_centered_small draws the crystal count in; OPENRAC_HUD_SMALL is the game's medium one */
        g_api->hud_text_set(g_mod, &t, 1);
    }
    g_rc_on = 1;
    return 1;
}
/* Under the game's 2D: the frame and the icon, the game's 4:3 screen kept in the middle of the picture. */
static void rc_overlay(const openrac_overlay* o) {
    float xy[8], uv[8], aspect, kx, ky, sh, sw, x0, y0, s, cx, cy;
    uint32_t a;
    if (g_rc_a <= 0.0f || o->size < offsetof(openrac_overlay, aspect) + sizeof(float) || !o->image_quad || !rc_frame()) return;
    aspect = o->aspect > 0.1f ? o->aspect : 4.0f / 3.0f;
    kx = aspect > 4.0f / 3.0f ? (4.0f / 3.0f) / aspect : 1.0f, ky = aspect < 4.0f / 3.0f ? aspect / (4.0f / 3.0f) : 1.0f;
    sw = (float)(int32_t)rd32(D->screen), sh = (float)(int32_t)rd32(D->screen + 4u);
    if (sw < 300.0f || sw > 800.0f) sw = 512.0f;
    if (sh < 300.0f || sh > 600.0f) sh = 416.0f;
    g_rc_side = 0.0f;
    if (S.hud_edges && aspect > 4.0f / 3.0f) { /* the bar's move out (the HD HUD's), no further than the count can go */
        g_rc_side = (float)(int)(256.0f * (aspect / (4.0f / 3.0f) - 1.0f));
        if (sw - RC_RIGHT - RC_W + RC_TEXT_X + 24.0f + g_rc_side > 512.0f) g_rc_side = 512.0f - (sw - RC_RIGHT - RC_W + RC_TEXT_X + 24.0f);
        if (g_rc_side < 0.0f) g_rc_side = 0.0f;
    }
    x0 = sw - RC_RIGHT - RC_W + g_rc_side, y0 = sh - RC_BOTTOM - RC_H;
#define RC_OX(x) (256.0f + ((x) - 256.0f) * kx)
#define RC_OY(y) (224.0f + ((y) / sh * 448.0f - 224.0f) * ky)
    a = 0xFFFFFF00u | (uint32_t)(g_rc_a * 255.0f);
    xy[0] = RC_OX(x0), xy[1] = RC_OY(y0), xy[2] = RC_OX(x0 + RC_W), xy[3] = xy[1];
    xy[4] = xy[0], xy[5] = RC_OY(y0 + RC_H), xy[6] = xy[2], xy[7] = xy[5];
    uv[0] = 0, uv[1] = 0, uv[2] = 1, uv[3] = 0, uv[4] = 0, uv[5] = 1, uv[6] = 1, uv[7] = 1;
    o->image_quad(o->context, g_rc_img, xy, uv, a);
    if (g_rc_icon > 0) {
        s = RC_ICON * g_rc_pop * 0.5f, cx = x0 + RC_ICON_X, cy = y0 + RC_ICON_Y;
        xy[0] = RC_OX(cx - s), xy[1] = RC_OY(cy - s), xy[2] = RC_OX(cx + s), xy[3] = xy[1];
        xy[4] = xy[0], xy[5] = RC_OY(cy + s), xy[6] = xy[2], xy[7] = xy[5];
        o->image_quad(o->context, g_rc_icon, xy, uv, a);
    }
#undef RC_OX
#undef RC_OY
}

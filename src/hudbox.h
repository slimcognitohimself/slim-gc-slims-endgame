/* Slim's Endgame: the Gold Bolt lines under the bolt counter, and the HelpDesk line of the Mining
 * Vehicle (0.0.19).
 *
 * The line: the game's font (hud_text_set: drawn after its HUD and hidden with it), gold, 0.8, a
 * shadow; right-aligned with the bolt counter (its text element at 440 of 512, right-aligned) and under
 * its panel, in a box of the HUD's blues drawn under the game's 2D (on_overlay_phases' UNDER_HUD layer,
 * 1.41). It fades as the counter does: the counter's own text colour's alpha (its text element at the
 * item HUD + 0x238 v1.01 / 0x248 v2.00 and PAL, the colour through its +0xC; the item HUD at the
 * menu system + 0x36F28 + 0x7A0, DrawBoltCounterPanel's object).
 *   Barlow: "n/5 Gold Bolts", with the counter.
 *   A planet with a Gold Bolt not collected: "A Gadgetron relic has been detected on this planet..."
 *   50 ticks into control of Ratchet, for 350 ticks (in 15, out 30), once a visit. */
#define HUD_RIGHT 480.5f /* the text's right edge, 512 x 448: the box (8 past it) ends with the bolt counter's whole element (the user's screenshot, 13 Dec) */
#define HUD_MID 85.0f    /* the line's middle: the box a little under the counter's lowest tabs */
#define HUD_SCALE 0.8f
static const uint32_t HUD_TEXT_AT[3] = {0x238u, 0x248u, 0x248u};
static float g_box_x, g_box_w, g_box_a; /* the box this frame: left, width, alpha 0-1 */
static int g_relic_level = -2, g_relic_t, g_relic_from;
static float counter_alpha(void) { /* the bolt counter's fade, 0 to 1; 1 where it can't be read */
    uint32_t base = rd32(R(RESIDENT[D - DISCS])), text, c;
    if (!in_ram(base)) return 1.0f;
    text = base + 0x36F28u + 0x7A0u + HUD_TEXT_AT[D - DISCS];
    c = rd32(text + 0xCu);
    if (!in_ram(c)) return 1.0f;
    c = rd32(c) >> 24;
    return c >= 0x80u ? 1.0f : (float)c / 128.0f;
}
static float text_px(const char* t) { /* the game's font: its glyph table's advance (byte 3), 16 px a glyph */
    uint32_t glyphs = font_glyphs(); /* 1.0.11: the level's copy, checked (was the boot address, D->glyphs) */
    float w = 0;
    int ok = glyphs != 0;
    for (; *t; t++) w += ok ? (float)rd8(glyphs + (uint32_t)(uint8_t)*t * 4u + 3u) : 11.0f;
    return w * HUD_SCALE;
}
static void hud_line(const char* text, float a) {
    openrac_hud_text t;
    int j;
    float w;
    if (!g_api->hud_text_set) return;
    if (!text || a <= 0.0f) { g_api->hud_text_set(g_mod, 0, 0), g_box_a = 0; return; }
    for (j = 0; j < (int)sizeof t; j++) ((uint8_t*)&t)[j] = 0;
    for (j = 0; text[j] && j < 63; j++) t.text[j] = text[j];
    w = text_px(text);
    t.x = (HUD_RIGHT - w * 0.5f) / 512.0f, t.y = HUD_MID / 448.0f, t.scale = HUD_SCALE;
    t.rgba[0] = 200, t.rgba[1] = 160, t.rgba[2] = 40, t.rgba[3] = (uint8_t)(a * 255.0f);
    t.flags = OPENRAC_HUD_SHADOW;
    g_api->hud_text_set(g_mod, &t, 1);
    g_box_x = HUD_RIGHT - w - 8.0f, g_box_w = w + 16.0f, g_box_a = a;
}
/* The game's notice box, copied from the user's screenshot (13 Dec, "Activate Cosmetics Station"),
 * measured pixel by pixel there (the dark fill 120.5 of its pixels tall) and checked against it by
 * drawing both side by side. The box is one solid light blue frame with see-through slots cut in it:
 * along the top and bottom (a rim line over a slot), at each end the slot turns down the cut corner
 * into a short side slot, a bar, a long side slot; a lighter joint block above and below each end;
 * the rim runs on past the joint and steps down into the band. Colours sampled from the screenshot
 * (straight alpha). Built once as three pictures (an end, a 1-pixel middle column; the other end is
 * the first mirrored), two of their pixels to one of the screenshot's, 2 x 2 samples a pixel; drawn
 * with image_quad (1.41) at the fill's size. */
#define BOX_H 120.5f
#define BOX_U0 (-56.0f)
#define BOX_U1 210.5f
#define BOX_V0 (-38.0f)
#define BOX_V1 158.5f
#define BOX_CW 533 /* (BOX_U1 - BOX_U0) x 2 */
#define BOX_CH 393 /* (BOX_V1 - BOX_V0) x 2 */
static int g_box_cap = -1, g_box_mid = -1;
static int box_cls(float u, float v) { /* 0 none, 1 light, 2 joint, 3 fill, 4 slot; u from the fill's end, v from its top */
    float xb, xo, xi;
    if (v > BOX_H * 0.5f) v = BOX_H - v;
    if (v < -37.5f || u < -55.75f) return 0;
    xb = -13.25f - (v + 37.5f) * (42.5f / 40.5f);
    if (v < 3.0f && u < xb) return 0;
    if (u >= 0.0f && v >= 0.0f) return 3;
    xo = -9.5f - (v + 30.75f) * (37.5f / 36.25f);
    xi = -4.5f - (v + 16.0f) * (25.75f / 25.25f);
    if (v < -16.0f) {
        if (u >= 90.5f) {
            if (u > 188.0f + (v + 37.4f) * (21.9f / 21.4f)) return 0;
            if (u > 184.9f + (v + 30.75f) * (14.35f / 14.75f) || v < -30.75f) return 1;
            return 4;
        }
        if (u >= 30.5f) return 2;
        if (v >= -30.75f && u >= xo) return 4;
        return 1;
    }
    if (v <= 24.75f && u >= (xo > -47.0f ? xo : -47.0f) && u <= (v < 9.25f ? xi : -30.25f)) return 4;
    if (u >= -47.0f && u <= -30.25f && v >= 31.75f) return 4;
    return 1;
}
static void box_paint(uint8_t* px, int w, int h, float u0, float du) {
    static const uint8_t COL[5][4] = {{0, 0, 0, 0}, {93, 160, 199, 230}, {98, 166, 206, 240}, {7, 47, 65, 217}, {10, 30, 40, 70}};
    int i, j, sx, sy, c;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            float r = 0, g = 0, b = 0, al = 0;
            for (sy = 0; sy < 2; sy++)
                for (sx = 0; sx < 2; sx++) {
                    const uint8_t* k = COL[box_cls(u0 + ((float)i + 0.25f + 0.5f * (float)sx) * du, BOX_V0 + ((float)j + 0.25f + 0.5f * (float)sy) * 0.5f)];
                    float a = (float)k[3] / 255.0f;
                    r += k[0] * a, g += k[1] * a, b += k[2] * a, al += a;
                }
            c = (j * w + i) * 4;
            px[c + 3] = (uint8_t)(al * 255.0f / 4.0f + 0.5f);
            px[c] = al > 0 ? (uint8_t)(r / al + 0.5f) : 0, px[c + 1] = al > 0 ? (uint8_t)(g / al + 0.5f) : 0, px[c + 2] = al > 0 ? (uint8_t)(b / al + 0.5f) : 0;
        }
}
static int box_images(void) {
    static uint8_t cap[BOX_CW * BOX_CH * 4], mid[BOX_CH * 4];
    openrac_overlay_image im;
    if (g_box_cap >= 0) return g_box_cap > 0 && g_box_mid > 0;
    g_box_cap = g_box_mid = 0;
    if (g_api->api_minor < 41 || !g_api->overlay_image_create) return 0;
    box_paint(cap, BOX_CW, BOX_CH, BOX_U0, 0.5f);
    box_paint(mid, 1, BOX_CH, 400.0f, 0.0f);
    im.size = sizeof im, im.flags = OPENRAC_OVERLAY_IMAGE_SMOOTH;
    im.width = BOX_CW, im.height = BOX_CH, im.rgba = cap;
    g_box_cap = g_api->overlay_image_create(g_mod, &im);
    im.width = 1, im.rgba = mid;
    g_box_mid = g_api->overlay_image_create(g_mod, &im);
    if (g_box_cap < 1 || g_box_mid < 1) g_box_cap = g_box_mid = 0;
    return g_box_cap > 0;
}
static void box_quad(const openrac_overlay* o, int img, float x0, float x1, float y0, float y1, int flip, uint32_t rgba) {
    float xy[8], uv[8];
    xy[0] = x0, xy[1] = y0, xy[2] = x1, xy[3] = y0, xy[4] = x0, xy[5] = y1, xy[6] = x1, xy[7] = y1;
    uv[0] = (float)flip, uv[1] = 0, uv[2] = (float)!flip, uv[3] = 0, uv[4] = (float)flip, uv[5] = 1, uv[6] = (float)!flip, uv[7] = 1;
    o->image_quad(o->context, img, xy, uv, rgba);
}
/* The box with its fill at (x, y), w by h (overlay units), alpha a (0-1). Its frame grows with h. */
static void box_draw(const openrac_overlay* o, float x, float y, float w, float h, float a) {
    float k = h / BOX_H, y0, y1;
    uint32_t rgba = 0xFFFFFF00u | (uint32_t)(a * 255.0f);
    if (a <= 0.0f || o->size < offsetof(openrac_overlay, image_quad) + sizeof(void*) || !o->image_quad || !box_images()) return;
    if (w < 2.0f * BOX_U1 * k + 2.0f) x -= (2.0f * BOX_U1 * k + 2.0f - w) * 0.5f, w = 2.0f * BOX_U1 * k + 2.0f; /* room for both ends */
    y0 = y + BOX_V0 * k, y1 = y + BOX_V1 * k;
    box_quad(o, g_box_cap, x + BOX_U0 * k, x + BOX_U1 * k, y0, y1, 0, rgba);
    box_quad(o, g_box_mid, x + BOX_U1 * k, x + w - BOX_U1 * k, y0, y1, 0, rgba);
    box_quad(o, g_box_cap, x + w - BOX_U1 * k, x + w - BOX_U0 * k, y0, y1, 1, rgba);
}
static void hud_box(const openrac_overlay* o) { box_draw(o, g_box_x, HUD_MID - 11.0f, g_box_w, 22.0f, g_box_a); }
static int gold_left_here(void) { /* this level's Gold Bolt, not collected */
    int i;
    if (gold_carry_pending()) return 0; /* 1.0.2: a challenge mode game not saved yet: its bits not known */
    for (i = 0; i < GOLD_COUNT; i++)
        if (g_gb[i].level == g_level && !((g_platinum >> (GOLD_BIT + i)) & 1u)) return 1;
    return 0;
}
/* The relic line is the game's own notice box (TryClaimNotice, as the prompts and the HelpDesk line):
 * "Gadgetron relic" in gold (colour code 15, gold_colour), the rest the game's white (the user, 13 Dec).
 * The Barlow counter stays under the bolt counter. */
static char g_relic_text[80];
/* 0.0.49 (the user, 14 Dec): the counter only in the Gold weapons' room (the displays and the Gadgetron
 * vendor). Barlow's collision (OpenRAC's level_04 collision.glb, sliced 1 and 2.5 units over the floor
 * at 56.48) gives a round room of radius 10 about (357.6, 237.2) with two doorways; inside 10 units of
 * that middle, the doorways' mouths included, and between the floor and 6 units over it. */
static int gold_room(void) {
    float dx = rdf(D->hero + 0x80) - 357.6f, dy = rdf(D->hero + 0x84) - 237.2f, z = rdf(D->hero + 0x88);
    return dx * dx + dy * dy <= 10.0f * 10.0f && z > 55.0f && z < 62.5f;
}

static void hud_tick(void) {
    static char line[64];
    static const char* shown;
    static float shown_a = -1;
    const char* want = 0;
    float a = 0;
    int playing = (int32_t)rd32(R(D->game_mode)) == 0 && in_ram(hero_moby());
    if (g_relic_level != g_level) g_relic_level = g_level, g_relic_t = 0, g_relic_from = -1;
    if (playing && g_relic_from < 0 && SE_UP(SED_GOLD_BOLT_LINES) && gold_left_here() && ++g_relic_t == 50) g_relic_from = g_now;
    g_relic_on = 0;
    if (g_relic_from >= 0 && g_now - g_relic_from < 350 && playing && g_guest_text && !g_gold_prompt) {
        typedef int (*notice_fn)(int, int, int);
        notice_fn notice = g_level >= 0 && g_level <= 30 && LV_NOTICE[D - DISCS][g_level] ? (notice_fn)g_api->function_at(LV_NOTICE[D - DISCS][g_level]) : 0;
        if (notice) {
            int n = 0, gold = colour_table() != 0;
            n = sappend(g_relic_text, n, sizeof g_relic_text, "A ");
            if (gold) g_relic_text[n++] = 15;
            n = sappend(g_relic_text, n, sizeof g_relic_text, "Gadgetron relic");
            if (gold) g_relic_text[n++] = 8;
            sappend(g_relic_text, n, sizeof g_relic_text, " has been\x01" "detected on this planet..."); /* 0.0.49: two lines */
            g_gold_prompt = g_relic_text, g_relic_on = gold;
            notice(1, D->prompt_text, 1);
        }
    }
    if (rc_tick()) { /* 1.0.6: the Raritanium counter has the line (rcounter.h; was 1.0.5's "<n> Raritanium" line) */
        shown = 0, shown_a = -1;
        return;
    }
    if (g_level == GOLD_LEVEL && (int32_t)rd32(R(D->game_mode)) != 5 && SE_UP(SED_GOLD_BOLT_LINES) && gold_room()) { /* not over a vendor's screen (0.0.32) */
        int n = (int)((g_platinum >> GOLD_BIT) & 0x1F), c = 0, m = 0;
        while (n) c += n & 1, n >>= 1;
        put_int(line, &m, c), m = sappend(line, m, sizeof line, "/5 Gold Bolts");
        line[m] = 0;
        want = line, a = counter_alpha();
    }
    a = (float)(int)(a * 32.0f) / 32.0f; /* sent again only as the fade steps */
    if (want == shown && a == shown_a) return;
    shown = want, shown_a = a;
    hud_line(want, a);
}

/* 0.0.49 (the user, 14 Dec): a box over the game for its first 15 seconds when a mod Slim's Endgame can't
 * run beside is on (check_order finds them: Platinum Weapons, its older self, and any NG++). Drawn in
 * every phase (play, menus, scenes), in the copy of the game's notice box, with the port's overlay font. */
static const char* g_clash[2];
static int g_clash_n, g_clash_frames, g_order_msf; /* 1.0.28: Model Swap Framework loaded after this mod (check_order) */
#define CLASH_FRAMES 900
static void clash_overlay(const openrac_overlay* o) {
    char line[3][96];
    int n = 0, i, m;
    float a, h = 13.0f, gap = 4.0f, w = 0.0f, x, y, bh;
    if ((!g_clash_n && !g_order_msf) || g_clash_frames >= CLASH_FRAMES || !o->text || !o->text_width) return;
    g_clash_frames++;
    a = g_clash_frames < 20 ? (float)g_clash_frames / 20.0f : g_clash_frames > CLASH_FRAMES - 40 ? (float)(CLASH_FRAMES - g_clash_frames) / 40.0f : 1.0f;
    if (g_clash_n) {
        m = sappend(line[n], 0, 96, "Slim's Endgame can't run with ");
        for (i = 0; i < g_clash_n; i++) m = sappend(line[n], m, 96, i ? " or " : ""), m = sappend(line[n], m, 96, g_clash[i]);
        line[n][m] = 0, n++;
        m = sappend(line[n], 0, 96, "The two mods are incompatible."), line[n][m] = 0, n++;
        m = sappend(line[n], 0, 96, "Turn one off in the launcher's Mods tab."), line[n][m] = 0, n++;
    } else { /* 1.0.28: the load order with Model Swap Framework */
        m = sappend(line[n], 0, 96, "Model Swap Framework must load before Slim's Endgame."), line[n][m] = 0, n++;
        m = sappend(line[n], 0, 96, "Carbonox's protection depends on it."), line[n][m] = 0, n++;
        m = sappend(line[n], 0, 96, "Switch Slim's Endgame off and on in the Mods tab."), line[n][m] = 0, n++;
    }
    for (i = 0; i < n; i++) { float tw = o->text_width(o->context, h, line[i]); if (tw > w) w = tw; }
    bh = (float)n * h + (float)(n - 1) * gap + 12.0f;
    x = 256.0f - (w + 24.0f) * 0.5f, y = 224.0f - bh * 0.5f;
    box_draw(o, x, y, w + 24.0f, bh, a);
    for (i = 0; i < n; i++)
        o->text(o->context, 256.0f - o->text_width(o->context, h, line[i]) * 0.5f, y + 6.0f + (float)i * (h + gap), h,
                0xF0F0F000u | (uint32_t)(a * 255.0f), line[i]);
}
static void overlays(void* user, const openrac_overlay* o) { /* 1.41: the call under the game's 2D, then the one over it */
    (void)user;
    int under = o->size >= offsetof(openrac_overlay, layer) + sizeof(uint32_t) && o->layer == OPENRAC_OVERLAY_LAYER_UNDER_HUD;
    int playing = o->size < offsetof(openrac_overlay, phase) + sizeof(uint32_t) || o->phase == OPENRAC_OVERLAY_PLAYING;
    if (!under) clash_overlay(o);
    if (!playing) return; /* 0.0.49: menus and scenes are for the warning only */
    if (under) hud_box(o), rc_overlay(o); /* 1.0.6: the Raritanium counter (rcounter.h) */
    else oh_overlay(o); /* 0.0.79: the layers of health past 80 (overhealth.h) */
}

/* --- the weapons screen's name line (the user, 13 Dec) ----------------------------------------- *
 * The weapons screen is the item grid menu (item_grid_menu_init: the resident menu object + 0x39590 on
 * v1.01, found near it on the other discs): its name line is the text element at +0x2A0 (its text the
 * buffer at +0x4B8, UpdateItemGridMenu's sprintf), its ammo line +0x258 (text +0x4A0); both checked, and
 * the menu's origin pointer (+0x498), before anything is touched. The element: +0 its position, +4 its
 * scale (text_label_draw). UpdateItemGridMenu places the line every frame at the origin plus a pair of
 * floats of the level's (g_shop_item_pos_c, D_001AE520 on v1.01: found by value near there), so the move
 * is made in that pair. A Platinum, Gold or Carbonox name: 20% smaller (its own scale; if the scale is
 * shared with the other lines, a private one at the end of the name's buffer), its middle kept, and 43
 * left (10% of the name panel); put back for any other name. 0.0.25's version matched the wrong
 * element (it touched the Platinum vendor's screen): removed. */
#define ITEM_MENU 0x39590u
#define NAME_SHIFT 43.0f
static uint32_t g_nm_menu, g_nm_pair, g_nm_base, g_nm_scl0;
static float g_nm_px, g_nm_py, g_nm_s;
static int g_nm_on, g_nm_level = -2;
static int long_name(uint32_t t) {
    static const char* const PRE[3] = {"Platinum ", "Gold ", "Carbonox"};
    int k, j;
    for (k = 0; k < 3; k++) {
        for (j = 0; PRE[k][j] && rd8(t + (uint32_t)j) == (uint8_t)PRE[k][j]; j++) {}
        if (!PRE[k][j]) return 1;
    }
    return 0;
}
static int item_menu_ok(uint32_t m) {
    return rd32(m + 0x2A0u + 0x40u) == m + 0x4B8u && rd32(m + 0x258u + 0x40u) == m + 0x4A0u && in_ram(rd32(m + 0x498u)) &&
           in_ram(rd32(m + 0x2A0u)) && in_ram(rd32(m + 0x2A0u + 4u));
}
static void name_off(void) {
    uint32_t m = g_nm_menu;
    if (!g_nm_on) return;
    g_nm_on = 0;
    if (g_nm_pair) wrf(g_nm_pair, g_nm_px), wrf(g_nm_pair + 4u, g_nm_py);
    if (!item_menu_ok(m)) return;
    if (g_nm_scl0) wr32(m + 0x2A0u + 4u, g_nm_scl0);   /* its own pointer back */
    else wrf(rd32(m + 0x2A0u + 4u), g_nm_s);           /* its own scale back */
}
static void name_tick(void) {
    uint32_t base = rd32(R(RESIDENT[D - DISCS])), m, el, scl, pos, org;
    int32_t k;
    if (g_level != g_nm_level) { /* a new level: its own pair; the scale (resident) put back */
        g_nm_pair = 0, name_off();
        g_nm_level = g_level, g_nm_menu = 0;
    }
    if (!in_ram(base) || (int32_t)rd32(R(D->game_mode)) == 5) { name_off(); return; }
    if (base != g_nm_base || !g_nm_menu || !item_menu_ok(g_nm_menu)) {
        g_nm_base = base, g_nm_menu = 0, g_nm_on = 0;
        for (k = 0; k <= 0x400 && !g_nm_menu; k += 4) {
            if (item_menu_ok(base + ITEM_MENU + (uint32_t)k)) g_nm_menu = base + ITEM_MENU + (uint32_t)k;
            else if (item_menu_ok(base + ITEM_MENU - (uint32_t)k)) g_nm_menu = base + ITEM_MENU - (uint32_t)k;
        }
        if (!g_nm_menu) return;
    }
    m = g_nm_menu, el = m + 0x2A0u, pos = rd32(el), org = rd32(m + 0x498u);
    if (!long_name(m + 0x4B8u)) { name_off(); return; }
    if (g_nm_on) return;
    if (!g_nm_pair) { /* the level's pair: the line's place less the origin, near D_001AE520 */
        float dx = rdf(pos) - rdf(org), dy = rdf(pos + 4u) - rdf(org + 4u);
        uint32_t c = R(0x1AE520u), a;
        for (a = c - 0x800u; a <= c + 0x800u && !g_nm_pair; a += 4u)
            if (rdf(a) == dx && rdf(a + 4u) == dy) g_nm_pair = a;
        if (!g_nm_pair) return;
    }
    scl = rd32(el + 4u);
    g_nm_px = rdf(g_nm_pair), g_nm_py = rdf(g_nm_pair + 4u);
    g_nm_s = rdf(scl), g_nm_scl0 = 0;
    if (!(g_nm_s > 0.1f && g_nm_s < 4.0f)) return;
    if (scl == rd32(m + 0x258u + 4u) || scl == rd32(m + 0x210u + 4u)) { /* shared: a scale of its own */
        uint32_t own = m + 0x4F8u;                                       /* the name buffer's last word */
        if (rd8(m + 0x4B8u + 0x3Cu)) return;                              /* a name that long: left alone */
        g_nm_scl0 = scl, wrf(own, g_nm_s * 0.8f), wr32(el + 4u, own);
    } else wrf(scl, g_nm_s * 0.8f);
    wrf(g_nm_pair, g_nm_px - NAME_SHIFT), wrf(g_nm_pair + 4u, g_nm_py + 16.0f * g_nm_s * 0.1f);
    g_nm_on = 1;
}

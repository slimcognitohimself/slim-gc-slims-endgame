/* Slim's Endgame 1.0.24: the tier outlines drawn by the game (the user, 30 Dec: "the game itself draws it with its own
 * drawing functions", so a texture pack's icon, HD or not, gets the outline as soon as a weapon is tiered).
 *
 * The emblem is left as it is. Where the game draws an outlined weapon's emblem, the mod has the game draw it first
 * sixteen times in the tier's colour: two pixels out in eight ways at half its alpha, then one pixel out at its
 * alpha, then the game draws the emblem itself over them (hud_draw_sprite_gradient(GetIconFrame(key, frame), ...)).
 * The emblems are grey 0x7F shapes drawn times their colour / 128, so the colour given is the colour seen. Each copy
 * goes after the panel under the emblem and before the emblem:
 *   - the HUD's quick select ring (UiHud.ring_icons[8]) and the Quick Select screen's ring (ring_icons[8]) and its
 *     weapon grid (DrawItemGrid draws its one icon widget per cell) are drawn through their widgets' function tables
 *     (g++ 2.95 entries {s16 delta, s16 index, fn}: entry 1 draws). Those widgets get a copy of their table with the
 *     draw pointing at Item_VersionColor's address, a hook point the mod has (version_color): called with the widget,
 *     it draws the outline, then the widget's own draw (icon_draw by name);
 *   - the HUD's weapon icon (UiHud.weapon_icon, icon_draw called straight after the ammo panel): the ring's first slot
 *     (ring_slots[0], drawn after it through its table) does the same, then draws the emblem again over the game's;
 *   - the Weapons screen's grid (weapon_screen_draw): Item_Colors is asked for each cell with the icon already placed,
 *     before the cell's dark fill and the icon: item_colors draws the fill (sprite_draw by name), the outline, and
 *     clears the fill's alpha so the game's own adds nothing (the next cell sets it again);
 *   - the vendor's row (DrawVendorItemSelectList): Item_VersionColor is asked for each row just before its icon is
 *     drawn: version_color draws the outline at the row's place (x = row_scroll - 47 + 56 x (index - selected + 5) + 4,
 *     y 329, 40 wide, each side's alpha from its distance to the middle, as the row does).
 * The UI's places (rac2-decomp structs/ui.h, offsetof for v1.01, UI_US2 and UI_PAL; g_ui 0x1A8CFC / 0x1A8D04 /
 * 0x1A8DAC) are checked before use: a widget whose table isn't its class's is left alone. */
static const uint32_t OL_GUI[3] = {0x1A8CFCu, 0x1A8D04u, 0x1A8DACu};
static const uint32_t OL_HUD = 0x376C8u; /* UiState.hud.hud, every disc */
static const uint32_t OL_WICON[3] = {0x148u, 0x158u, 0x158u}, OL_SLOTS[3] = {0x358u, 0x378u, 0x378u}, OL_RING[3] = {0x604u, 0x624u, 0x624u};
static const uint32_t OL_QSS[3] = {0x3A388u, 0x3A4C0u, 0x3A570u}; /* UiQuickSelectScreen: ring_icons +0x5EC, icon +0x7D0 */
static const uint32_t OL_WS[3] = {0x39590u, 0x39620u, 0x39620u}, OL_WS_ICON[3] = {0x378u, 0x318u, 0x3C8u}, OL_WS_FILL[3] = {0x3B4u, 0x354u, 0x404u},
                      OL_WS_ON[3] = {0x4F8u, 0x4C0u, 0x570u};
/* Item_VersionColor's copy in each level's program (rac2-decomp config/{levels,us2/levels,pal/levels}/functions.tsv,
 * func_00336EF8's places): a level copies its program over the boot's from 0x1A7C80, so the boot's address can be the
 * start of another function there (level 16 on v1.01, level 1 on v2.00); 0: no level (the boot's own). */
static const uint32_t OL_VC[3][31] = {
    {0x42C820u, 0x42F828u, 0x457C58u, 0x43D790u, 0x46FEF0u, 0x447F18u, 0x47E480u, 0x4283B8u, 0x448710u, 0x43B508u, 0x449AD8u, 0x48E178u, 0x442FC0u, 0x440918u, 0x44AB10u, 0x454B98u, 0x438268u, 0x4392F0u, 0x459FE8u, 0x43DBC8u, 0x463990u, 0, 0x42D220u, 0x442858u, 0x40B708u, 0x438EA0u, 0x41EDB8u, 0, 0, 0, 0x4303F8u},
    {0x42DDB0u, 0x430E38u, 0x459530u, 0x43EEF8u, 0x471730u, 0x449D30u, 0x47FB28u, 0x4297F8u, 0x449E18u, 0x43CA98u, 0x44B8A8u, 0x48FCC0u, 0x4444B8u, 0x441E80u, 0x44C180u, 0x4569E8u, 0x439730u, 0x43AA10u, 0x45B568u, 0x43F100u, 0x464F68u, 0, 0x42E7B0u, 0x443DE8u, 0x40CC90u, 0x43A4D0u, 0x4203E8u, 0, 0, 0, 0x430B08u},
    {0x431E08u, 0x435420u, 0x45DE10u, 0x4433F8u, 0x476210u, 0x44E3D0u, 0x483F70u, 0x42D968u, 0x44E688u, 0x4413F8u, 0x450148u, 0x494CA0u, 0x448CB8u, 0x4461A0u, 0x450C18u, 0x45B188u, 0x43DD40u, 0x43F288u, 0x45FB68u, 0x443AF8u, 0x469D08u, 0, 0x432860u, 0x448418u, 0x410948u, 0x43E7D8u, 0x424490u, 0, 0, 0, 0x435F48u},
};
static uint32_t ol_tramp(void) { /* Item_VersionColor in the program loaded now, 0 when not known */
    return g_level >= 0 && g_level < 31 ? OL_VC[D - DISCS][g_level] : 0;
}
static const char* const OL_FN[3][4] = { /* GetIconFrame, hud_draw_sprite_gradient, icon_draw, sprite_draw */
    {"func_0028E588", "func_0028EA58", "func_00336828", "func_00336320"},
    {"func_0028EDF0", "func_0028F2C0", "func_00337630", "func_00337128"},
    {"func_0028EE08", "func_0028F2D8", "func_00338508", "func_00338000"},
};
typedef int32_t (*ol_frame_fn)(int32_t, int32_t);
typedef void (*ol_sprite_fn)(int32_t, int32_t, int32_t, int32_t, int32_t, uint32_t);
typedef void (*ol_draw_fn)(uint32_t);
typedef openrac_gaddr (*ol_block_fn)(openrac_mod*, const char*, uint32_t, uint32_t);
static ol_block_fn g_ol_block; /* the port's guest_block (1.43), set at load */
#define OL_W 18 /* the widgets: 8 + 8 rings, the Quick Select grid's icon, the HUD ring's first slot */
static uint32_t g_ol_w[OL_W], g_ol_vt[OL_W], g_ol_ui, g_ol_vtab[2]; /* widget, its own table; the copies (icon, sprite class) */
static int g_ol_n, g_ol_said = -9, g_ol_told = -9;
static uint32_t ol_gui(void) { return rd32(R(OL_GUI[D - DISCS])); } /* g_ui: relocated as a level's data (Oozla's 0x40 on) */
static int ol_item(int key) { /* the outlined weapon whose emblem is `key`, or -1 */
    int w;
    for (w = 0; w < TIER_WEAPONS; w++)
        if (g_em_tint[w] && (int)rd16(row_of(TW[w].item) + 0x3Cu) == key) return w;
    return -1;
}
/* The sixteen copies of `tex` round (x, y, w, h): `al`, `ar` the left and right sides' alpha (0-128), `rgb` 0xRRGGBB. */
static void ol_copies(int32_t tex, int x, int y, int w, int h, uint32_t al, uint32_t ar, uint32_t rgb) {
    static const int8_t DX[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, DY[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    ol_sprite_fn sprite = (ol_sprite_fn)g_api->function(OL_FN[D - DISCS][1]);
    openrac_gaddr saved = 0, c;
    uint32_t bgr = (rgb >> 16 & 0xFFu) | (rgb & 0xFF00u) | (rgb & 0xFFu) << 16, ring, k, r; /* 0x00BBGGRR */
    if (!sprite || w <= 0 || h <= 0 || (!al && !ar)) return;
    r = (uint32_t)(w + 16) / 32u;
    if (r < 1u) r = 1u;
    c = g_api->stack_push(16, &saved);
    for (ring = 2; ring >= 1; ring--) {
        uint32_t l = ring == 2 ? al / 2u : al, rr = ring == 2 ? ar / 2u : ar;
        wr32(c, l << 24 | bgr), wr32(c + 4u, rr << 24 | bgr), wr32(c + 8u, l << 24 | bgr), wr32(c + 12u, rr << 24 | bgr);
        for (k = 0; k < 8u; k++) sprite(tex, x + DX[k] * (int)(r * ring), y + DY[k] * (int)(r * ring), w, h, c);
    }
    g_api->stack_pop(saved);
}
static void ol_icon(uint32_t w) { /* an icon widget's outline, if its emblem is an outlined weapon's */
    uint32_t ic = rd32(w + 0x34u), p = rd32(w), s = rd32(w + 4u), col = rd32(w + 0xCu), vis = rd32(w + 0x10u), a;
    ol_frame_fn frame = (ol_frame_fn)g_api->function(OL_FN[D - DISCS][0]);
    int t;
    if (!frame || !in_ram(ic) || !in_ram(p) || !in_ram(s) || !in_ram(col) || !in_ram(vis) || rdf(vis) == 0.0f) return;
    if ((t = ol_item((int)rdf(ic))) < 0) return;
    a = rd32(col) >> 24;
    ol_copies(frame((int)rdf(ic), (int)rdf(ic + 4u)), (int)rdf(p), (int)rdf(p + 4u), (int)rdf(s), (int)rdf(s + 4u), a, a,
              TIER_RGB[g_tier[TW[t].item] - 1]);
}
static void ol_call(uint32_t vt, uint32_t self) { /* a widget's own draw (its table's entry 1), at its address in this level */
    ol_draw_fn f = (ol_draw_fn)g_api->function_at(rd32(vt + 12u));
    if (f) f(self);
}
/* Item_VersionColor called with `a` (version_color): one of the widgets whose draw it stands for? */
static int ol_widget(uint32_t a) {
    int i;
    for (i = 0; i < g_ol_n; i++) {
        uint32_t w = g_ol_w[i], vt = g_ol_vt[i];
        if (a != w + (uint32_t)(int16_t)rd16(vt + 8u)) continue;
        if (w == ol_gui() + OL_HUD + OL_SLOTS[D - DISCS]) { /* the HUD ring's first slot: its own draw, then the weapon icon's outline and the icon again */
            uint32_t wi = ol_gui() + OL_HUD + OL_WICON[D - DISCS];
            ol_draw_fn icon = (ol_draw_fn)g_api->function(OL_FN[D - DISCS][2]);
            ol_call(vt, a);
            if (icon && ol_item(in_ram(rd32(wi + 0x34u)) ? (int)rdf(rd32(wi + 0x34u)) : -1) >= 0) ol_icon(wi), icon(wi);
        } else ol_icon(w), ol_call(vt, a);
        return 1;
    }
    return 0;
}
/* Each tick: the widgets given the table copies (again after a level's UI is made). */
static void ol_tick(void) {
    const int d = (int)(D - DISCS);
    uint32_t ui = ol_gui(), hud, qss, list[OL_W], ivt, svt, vb, tr = ol_tramp();
    int i, n = 0, ok;
    if (!g_version_color_original || !in_ram(ui) || !g_ol_block || !tr || (vb = g_ol_block(g_mod, "se_outline_tables", 256u, 16u)) == 0) return;
    if (ui == g_ol_ui && g_ol_n == OL_W && vb == g_ol_vtab[0] && rd32(vb + 12u) == tr) { /* else again (a widget made later) */
        for (i = 0; i < g_ol_n && (rd32(g_ol_w[i] + 0x30u) == vb || rd32(g_ol_w[i] + 0x30u) == vb + 128u); i++) {}
        if (i == g_ol_n) return; /* all still ours */
    }
    hud = ui + OL_HUD, qss = ui + OL_QSS[d];
    for (i = 0; i < 8; i++) list[n++] = hud + OL_RING[d] + 0x3Cu * (uint32_t)i;
    for (i = 0; i < 8; i++) list[n++] = qss + 0x5ECu + 0x3Cu * (uint32_t)i;
    list[n++] = qss + 0x7D0u;
    list[n++] = hud + OL_SLOTS[d]; /* last: the ring's first slot (a sprite) */
    /* the classes' tables, from widgets never given a copy: the weapon icon, the ring's second slot */
    ivt = rd32(hud + OL_WICON[d] + 0x30u), svt = rd32(hud + OL_SLOTS[d] + 0x4Cu + 0x30u);
    ok = in_ram(ivt) && in_ram(svt) && ivt != svt && ivt != vb && svt != vb + 128u && rd32(ivt + 12u) >= 0x100000u && in_ram(rd32(ivt + 12u)) &&
         rd32(svt + 12u) >= 0x100000u && in_ram(rd32(svt + 12u));
    if (!ok) {
        if (g_ol_said != g_level && (int32_t)rd32(R(D->game_mode)) == 0)
            g_ol_said = g_level, log_("Tier outlines: the HUD's widgets not as expected (no outlines)", 0);
        return;
    }
    for (i = 0; i < 128; i += 4) wr32(vb + (uint32_t)i, rd32(ivt + (uint32_t)i)), wr32(vb + 128u + (uint32_t)i, rd32(svt + (uint32_t)i));
    wr32(vb + 12u, tr), wr32(vb + 128u + 12u, tr);
    g_ol_vtab[0] = vb, g_ol_vtab[1] = vb + 128u, g_ol_n = 0, g_ol_ui = ui;
    for (i = 0; i < n; i++) {
        uint32_t w = list[i], vt = rd32(w + 0x30u), want = i == n - 1 ? svt : ivt;
        if (vt == g_ol_vtab[0] || vt == g_ol_vtab[1]) vt = want; /* ours already */
        if (vt != want) continue;
        g_ol_w[g_ol_n] = w, g_ol_vt[g_ol_n++] = vt;
        wr32(w + 0x30u, i == n - 1 ? g_ol_vtab[1] : g_ol_vtab[0]);
    }
    if (g_ol_told != g_level) { /* once a level: which of the game's icons it draws them round */
        char t[48] = "Tier outlines: ";
        int k = 15;
        if (g_ol_n >= 10) t[k++] = (char)('0' + g_ol_n / 10);
        t[k++] = (char)('0' + g_ol_n % 10), t[k] = 0;
        g_ol_told = g_level, log_(t, " of 18 widgets (HUD ring 8, Quick Select ring 8, its grid, the HUD's weapon icon)");
    }
}
/* item_colors: the Weapons screen asking for a cell's colours as it draws it. */
static void ol_weapons_cell(int item, uint32_t tint) {
    const int d = (int)(D - DISCS);
    uint32_t ui = ol_gui(), ws, icon, fill, ic, fc;
    int empty;
    ol_draw_fn sprite_draw = (ol_draw_fn)g_api->function(OL_FN[d][3]);
    if (!in_ram(ui) || !sprite_draw || (int32_t)rd32(R(D->game_mode)) != 3) return; /* the pause menu (GAME_MODE_MENU) */
    ws = ui + OL_WS[d], icon = ws + OL_WS_ICON[d], fill = ws + OL_WS_FILL[d], ic = rd32(icon + 0x34u), fc = rd32(fill + 0xCu);
    if (!rd32(ws + OL_WS_ON[d]) || !in_ram(ic) || !in_ram(fc) || !in_ram(rd32(icon + 0xCu)) || !in_ram(rd32(icon + 0x10u)) || rdf(rd32(icon + 0x10u)) != 0.0f) return;
    if ((int)rdf(ic) != (int)rd16(row_of(item) + 0x3Cu) || ol_item((int)rdf(ic)) < 0) return;
    empty = rd32(D->ammo + 4u * (uint32_t)item) == 0 && rd16(row_of(item) + 0x88u) != 0; /* the game's red fill comes next */
    if (!empty) sprite_draw(fill); /* the cell's dark fill, now under the outline */
    wr32(rd32(icon + 0xCu), rd32(tint)); /* the icon's colour (the game sets it from this next) */
    wr32(rd32(icon + 0x10u), 0x3F800000u); /* the icon seen for the outline's own check, then hidden again */
    ol_icon(icon);
    wr32(rd32(icon + 0x10u), 0);
    if (!empty) wr32(fc, rd32(fc) & 0x00FFFFFFu); /* the game's dark fill adds nothing this cell (the next sets it again) */
}
/* version_color: the vendor's row `index` (weapon `item`) about to be drawn, where DrawVendorItemSelectList draws its
 * icon: x row_scroll - 47 + 56 per row from the fifth before the cursor, + 4; y screen_y(329); 40 by 40 x the PAL
 * scale (g_is_pal_video, symbol_addrs: 0x1A7B90 / 0x1A7B98 / 0x1A7C18: 448/416 and 4 lower, as gfx_set_scale_mode_values). */
static const uint32_t OL_PAL[3] = {0x1A7B90u, 0x1A7B98u, 0x1A7C18u};
static uint32_t ol_side(int x) { /* the row's alpha at x: 128 less 0.75 of its distance from the middle */
    float d = 256.0f - (float)x;
    int a = 128 - (int)((d < 0.0f ? -d : d) * 0.75f);
    return a > 0 ? (uint32_t)a : 0u;
}
static void ol_vendor_row(int index, int item) {
    ol_frame_fn frame = (ol_frame_fn)g_api->function(OL_FN[D - DISCS][0]);
    uint32_t v = R(D->vendor);
    int t = tw_of(item), x, pal = rd32(OL_PAL[D - DISCS]) != 0;
    float k = pal ? 1.076923f : 1.0f;
    if (!frame || t < 0 || !g_em_tint[t]) return;
    x = (int32_t)rd32(v + 0x6Cu) - 47 + 56 * (index - (int32_t)rd32(v + 0x80u) + 5);
    ol_copies(frame((int)rd16(row_of(item) + 0x3Cu), 0), x + 4, (int)(k * 329.0f + 0.5f) + (pal ? 4 : 0), 40, (int)(k * 40.0f + 0.5f),
              ol_side(x + 2), ol_side(x + 40), TIER_RGB[g_tier[item] - 1]);
}

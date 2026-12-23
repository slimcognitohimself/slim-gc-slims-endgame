/* HARDCORE on the Load and Save pages (0.0.33, the user's 13 Dec): "HARDCORE - " in front of OpenRAC's
 * "MODS" badge on each slot whose save the tier book (tiers.bin) has as a Hardcore game. The badge is
 * OpenRAC's (port/game/rac2/host/save_marks.c, drawn after the game's save_slot_list_draw), copied here
 * as it is: the small font (glyphs and texture 2), scale 0.7, the panels' see-through light blue,
 * on each slot's first line 9 up from its top, its right edge where MODS begins. A mod cannot draw in
 * that call, so the line is printed from the game's own text lookup (Text_ById) while the page draws
 * the slots (as the vendor's Platinum Bolt cost line), once a tick.
 *
 * Which save is Hardcore: the book keeps each game's mode under its clock (the 8 bytes the game stamps
 * as it saves, D->clock); a slot's save (openrac_api.save_read) holding a Hardcore record's clock is
 * that game. */

/* Per disc (ntsc, ntsc2, pal), the port's RAC2_ADDR of save_marks.c's addresses. */
static const uint32_t HC_MENU_SCREEN[3] = {0x1A7420u, 0x1A7420u, 0x1A74A0u}; /* g_save_menu_screen */
static const uint32_t HC_CARD[3] = {0x1393E0u, 0x1393E0u, 0x139460u};        /* g_memcard_state */
static const uint32_t HC_PAUSE[3] = {0x1F2840u, 0x1F27C0u, 0x1F2840u};       /* g_pause_menu_state */
static const uint32_t HC_LINE[3] = {0x1ABBF0u, 0x1ABC58u, 0x1ABCC8u};        /* line height */
static const uint32_t HC_GAP[3] = {0x1ABBF4u, 0x1ABC5Cu, 0x1ABCCCu};         /* slot gap */
static const uint32_t HC_TOP[3] = {0x1ABC08u, 0x1ABC70u, 0x1ABCE0u};         /* the line's top */
#define HC_DISC ((int)(D - DISCS))
#define HC_ROWS (HC_CARD[HC_DISC] + 0x30u) /* the four slots' summaries, 28 bytes each */

static uint8_t g_hc_slot[4];
static int g_hc_ticks, g_hc_drawn = -1, g_hc_look;
static uint8_t g_hc_save[0x40000];

/* 0.0.71 (the user, 19 Dec: HARDCORE over the title's attract movie, "Press START"): left on the Load page,
 * the title plays its movie, and the menu's page (and its slot list) stays as it was, so the checks below
 * all held. The movie runs inside the game's PlayFmvMovie, whose blanks draw "Press START" (below); the
 * port's play phase stays the front end there. (0.0.71's play-phase guard is gone in 0.0.74: the save
 * page's "overwrite?" box took the badge away while OpenRAC's MODS stayed. The badge now shows exactly
 * where MODS does, as save_marks.c's slots_shown, but over the title's movie.) */
/* The title movie's pulsing "Press START" (text_draw_pulsing, 0x0027D4B8: drawn each blank while the title's
 * stream plays, from the movie's own display list): its text, by disc. That lookup is the movie's, and
 * the title's phase is still the front end then: no badge in a tick it is looked up in, or the next. */
static const int32_t HC_PRESS_START[3] = {0x2F20, 0x2DB6, 0xE45};
static int g_hc_movie = -100;
static void hc_text_seen(int32_t id) { if (D && id == HC_PRESS_START[HC_DISC]) g_hc_movie = g_hc_ticks; }
static int hc_slots_shown(void) {
    uint32_t card = HC_CARD[HC_DISC];
    return g_hc_ticks - g_hc_movie > 1 && (int32_t)rd32(HC_MENU_SCREEN[HC_DISC]) != 10 && (int32_t)rd32(card + 0x15C) < 3 && (int32_t)rd32(card + 0x164) < 0 &&
           (int32_t)rd32(HC_PAUSE[HC_DISC] + 0x164) > 10 && (int32_t)rd32(card + 8) == 2;
}
/* The slot list: save_slot_list_draw's panel (func_002DDA10 v1.01, func_US2_002DE768, func_PAL_002DE710). In a level
 * the page draws with the level program's own copy (rac2-decomp config/levels/functions.tsv: one per level, e.g.
 * Tabora's at 0x3653A8 on v1.01): a function counts as the slot list's draw when it is the executable's, or when its
 * first 16 instructions match the executable's (calls, which point at each program's own copies, left out). */
static const uint32_t HC_SLOT_DRAW[3] = {0x2DDA10u, 0x2DE768u, 0x2DE710u};
static uint32_t g_hc_copy, g_hc_not;
static int hc_is_slot_draw(uint32_t f) {
    uint32_t b = HC_SLOT_DRAW[HC_DISC];
    int i;
    if (f == b || (f && f == g_hc_copy)) return 1;
    if (!f || f == g_hc_not || !in_ram(f) || !in_ram(b)) return 0;
    for (i = 0; i < 16; i++) {
        uint32_t x = rd32(f + 4u * (uint32_t)i), y = rd32(b + 4u * (uint32_t)i);
        if (x != y && !((x >> 26) == 3 && (y >> 26) == 3)) { g_hc_not = f; return 0; }
    }
    g_hc_copy = f;
    {
        char t[80];
        int m = sappend(t, 0, sizeof t, "HARDCORE save badge: the level's slot list draw at ");
        put_hex(t, &m, f), t[m] = 0, log_(t, 0);
    }
    return 1;
}
/* 0.0.94 (the user, 23 Dec: HARDCORE stayed on screen after backing out of the Load/Save page, an old bug): the slot
 * list only while it is one of the current page's panels, as the game draws them (g_pause_menu_state +0x14 the page,
 * its 14 panels at +0xEC, a panel's draw at +4: menu_update_pause_widgets, PageCBC58). A box over the page (the
 * save's "overwrite?") is another panel of the same page, so the slot list is still one of them. 0.0.49-0.0.93 took
 * the page's focused panel (+0xE8) and, from 0.0.74, the slot list "as last seen", which outlived the page. */
static uint32_t hc_widget(void) {
    uint32_t page = rd32(HC_PAUSE[HC_DISC] + 0x14), w;
    int k;
    if (!in_ram(page)) return 0;
    for (k = 0; k < 14; k++)
        if (in_ram(w = rd32(page + 0xECu + 4u * (uint32_t)k)) && rd32(w + 0x40) <= 3u && hc_is_slot_draw(rd32(w + 4u))) return w;
    return 0;
}

/* Once a second while the slots show: which saves are Hardcore. */
static void hc_badge_tick(void) {
    int s, k, i;
    g_hc_ticks++;
    if (!g_api->save_read || !hc_slots_shown() || g_hc_look-- > 0) return;
    g_hc_look = 60;
    tbook_read();
    for (s = 0; s < 4; s++) {
        size_t n = g_api->save_read(s, g_hc_save, sizeof g_hc_save), a;
        int was = g_hc_slot[s];
        g_hc_slot[s] = 0;
        if (n > sizeof g_hc_save || (int32_t)rd32(HC_ROWS + 28u * (uint32_t)s) == -1) n = 0;
        for (k = 0; k < g_tbook_n && !g_hc_slot[s]; k++) {
            const uint8_t* c = g_tbook[k];
            if ((g_tbook[k][TREC - 1] & 3) != 2) continue;
            for (i = 0; i < 8 && !c[i]; i++) {}
            if (i == 8) continue; /* 0.0.34: a record kept under an empty clock matches any run of zeroes */
            for (a = 0; a + 8 <= n && !g_hc_slot[s]; a += 1) {
                for (i = 0; i < 8 && g_hc_save[a + (size_t)i] == c[i]; i++) {}
                if (i == 8) g_hc_slot[s] = 1;
            }
        }
        if (g_hc_slot[s] != was) {
            char b[96];
            int m = sappend(b, 0, sizeof b, "save slot ");
            put_int(b, &m, s), m = sappend(b, m, sizeof b, g_hc_slot[s] ? ": a Hardcore game" : ": not Hardcore");
            b[m] = 0, log_(b, 0);
        }
    }
}

/* From the text lookup: the line on each Hardcore slot, once a tick, while the slots show. */
static void hc_badge_draw(void) {
    static int said;
    print_scaled_fn print;
    texture_fn texture;
    measure_fn measure;
    uint32_t w, glyphs, mods, hc;
    float x, mw, hw;
    int y, s, line, gap, top, any = 0;
    if (g_hc_drawn == g_hc_ticks || !hc_slots_shown()) return;
    for (s = 0; s < 4; s++) any |= g_hc_slot[s];
    if (!any) return;
    g_hc_drawn = g_hc_ticks;
    print = (print_scaled_fn)g_api->function_at(D->font[2]);
    texture = (texture_fn)g_api->function_at(D->font[0]);
    /* text_measure_width_medium (0x20 past the small one on every disc: v1.01 0x27F198, v2.00 0x27F818, PAL
     * 0x27F680), as save_marks.c measures MODS: 0.0.33 measured with the small one and stood too far left */
    measure = (measure_fn)g_api->function_at(D->font[1] + 0x20u);
    glyphs = R(D->glyphs + (0x263EF0u - 0x263B50u)); /* FONT_SMALL, the loaded program's copy (save_marks.c's OPENRAC_DATA) */
    if (!in_ram(glyphs)) glyphs = 0;
    w = hc_widget();
    if (!w) return; /* not the slot list's page now */
    mods = g_guest_text ? g_guest_text(g_mod, "MODS") : 0, hc = g_guest_text ? g_guest_text(g_mod, "HARDCORE - ") : 0;
    if (!said) {
        char b[160];
        int m = sappend(b, 0, sizeof b, "HARDCORE save badge: ");
        if (!print || !texture || !measure || !glyphs || !w || !mods || !hc) m = sappend(b, m, sizeof b, "not drawn (the font, the slot list or guest text not found)");
        else {
            m = sappend(b, m, sizeof b, "drawing, slot list x "), put_int(b, &m, (int)rd32(w + 0x18));
            m = sappend(b, m, sizeof b, " y "), put_int(b, &m, (int)rd32(w + 0x1C));
            m = sappend(b, m, sizeof b, " width "), put_int(b, &m, (int)rd32(w + 0x20));
        }
        b[m] = 0, log_(b, 0), said = 1;
    }
    if (!print || !texture || !measure || !glyphs || !w || !mods || !hc) return;
    line = (int32_t)rd32(HC_LINE[HC_DISC]), gap = (int32_t)rd32(HC_GAP[HC_DISC]), top = (int32_t)rd32(HC_TOP[HC_DISC]);
    mw = (float)measure(mods, -1) * 0.7f, hw = (float)measure(hc, -1) * 0.7f;
    x = (float)((int32_t)rd32(w + 0x18) + (int32_t)rd32(w + 0x20) + 10) - mw - hw; /* ends where MODS begins */
    y = (int32_t)rd32(w + 0x1C);
    for (s = 0; s < 4; s++, y += line * 3 + gap)
        if (g_hc_slot[s] && (int32_t)rd32(HC_ROWS + 28u * (uint32_t)s) != -1)
            print(x, (float)(y + top - 9), 0x60E0C890u, hc, -1, 0.7f, texture(2), glyphs);
}

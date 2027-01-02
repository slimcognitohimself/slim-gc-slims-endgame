/* --- the tier outlines on the weapon emblems (0.0.75; 1.0.24 drawn by the game) ---------------- *
 * The user (20 Dec): a Hyper, Seraph, Quantum or Experimental weapon's emblem (the HUD's, the quick
 * select's, the weapon vendors', the Weapons screen's) keeps its own colour (Platinum, Gold or the
 * game's) with a 1.5-pixel border of the tier's colour round it. Carbonox and up keep their solid colour.
 *
 * 0.0.75-1.0.23 drew the border into the emblem's picture (its HUD bank pixels and a palette of its own).
 * That changed the picture, so a texture pack's icon (found by the picture's hash) was never used for a
 * bordered weapon. 1.0.24 (the user, 30 Dec: the game draws it with its own routines) leaves the emblem
 * as it is and has the game draw the outline round it at each place it draws it (outlines.h): the
 * emblem drawn again a pixel and two pixels out in eight ways in the tier's colour, under the emblem.
 * Here: which weapons have one (g_em_tint: the tint their emblem is drawn in, 0 none), and the HUD's
 * tables (still read for the shop's raritanium icon, shop_icon).
 *
 * The tables (g_hud_group_size_table: header, elements, pairs, entries a (pictures), entries b
 * (palettes); v1.01 0x1B1888) are read where the level's own copy of GetFrameTexture reads them (each
 * level program has one: rac2-decomp config/{levels,us2/levels,pal/levels}/functions.tsv, func_0028E640,
 * 0x2EF4C0 to 0x33AA08 on the three discs), found by its first nine instructions (lui/lw of the pairs,
 * the palettes, the pictures) and checked against the header's own offsets. */
typedef struct { uint32_t hdr, elt, pairs, ea, eb; } em_tab;
static int g_em_codes = -1, g_em_tries; /* g_em_codes: GetFrameTexture's copies found in this level, -1 not looked */
static uint32_t g_em_code[4];
static uint32_t g_em_base;
static uint32_t g_em_tint[TIER_WEAPONS]; /* 0x00BBGGRR: an outlined weapon's tint; 0 no outline */

static int em_try(em_tab* t) {
    uint32_t b = g_em_base, h = rd32(b);
    if (!in_ram(h) || !in_ram(h + 0x80u)) return 0;
    t->hdr = h, t->elt = rd32(b + 4u), t->pairs = rd32(b + 8u), t->ea = rd32(b + 12u), t->eb = rd32(b + 16u);
    return t->elt == h + rd32(h + 4u) && t->pairs == h + rd32(h + 8u) && t->eb == h + rd32(h + 12u) && t->ea == h + rd32(h + 16u) &&
           rd16(h + 2u) > 0 && rd16(h + 2u) <= 2048u && rd32(h + 0x78u) != 0; /* bank 1 linked */
}
static const uint32_t EM_SIG[9] = {0x3C020000u, 0x8C420000u, 0x00042080u, 0x3C060000u, 0x8CC60000u, 0x0000502Du, 0x00822021u, 0x3C050000u, 0x8CA50000u};
static int em_tables(em_tab* t) {
    uint32_t a;
    int k, n;
    if (g_em_codes < 0) { /* the level's GetFrameTexture: lui/lw immediates left out */
        for (g_em_codes = 0, a = 0x2C0000u; a < 0x380000u && g_em_codes < 4; a += 4u) {
            for (k = 0; k < 9 && (rd32(a + 4u * (uint32_t)k) & (k == 2 || k == 5 || k == 6 ? ~0u : 0xFFFF0000u)) == EM_SIG[k]; k++) {}
            if (k == 9) g_em_code[g_em_codes++] = a;
        }
        if (!g_em_codes && ++g_em_tries < 5) g_em_codes = -1; /* looked again the next 4 frames */
        else if (!g_em_codes) log_("Ship Shack raritanium icon: this level's GetFrameTexture not found (its Platinum Bolt kept)", 0);
    }
    for (n = 0; n < g_em_codes; n++) { /* lui v0, hi; lw v0, lo(v0): the pairs' word, 8 past the table's start */
        a = g_em_code[n];
        g_em_base = ((rd32(a) & 0xFFFFu) << 16) + (uint32_t)(int32_t)(int16_t)(rd32(a + 4u) & 0xFFFFu) - 8u;
        if (em_try(t)) return 1;
    }
    return 0;
}
static uint32_t white_tint(void); /* slims_endgame.c */
static uint32_t em_tint(int item) { /* the weapon's emblem tint now, 0x00BBGGRR: Platinum or Gold, else the game's */
    uint32_t s, saved, c;
    if (g_effective & bit(item)) return ICON_OF(item) & 0xFFFFFFu;
    if (item == 9 && tiered(9) && white_tint()) return white_tint(); /* 1.0.12 (the user): the tiered Clank Shocker in the
                                                                    * Clank Zapper's white, as the Zodiac and RYNO II keep theirs */
    s = g_api->stack_push(16, &saved);
    wr32(s, 0), wr32(s + 4u, 0), wr32(s + 8u, 0);
    g_colors_original(item, s, s + 4u, s + 8u);
    c = rd32(s + 8u) & 0xFFFFFFu;
    g_api->stack_pop(saved);
    return c;
}
static void em_reset(void) { g_em_codes = -1, g_em_tries = 0; } /* a new level: its HUD tables looked for afresh */
static void em_tick(void) { /* each frame: which weapons are outlined, in what tint (Hyper to Experimental) */
    int w;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item, tier = tiered(item) ? g_tier[item] : 0;
        g_em_tint[w] = tier >= 1 && tier <= 4 && SE_UP(SED_TIER_OUTLINES) ? em_tint(item) | 0x01000000u : 0; /* the top byte marks it (a black tint is 0) */
    }
}

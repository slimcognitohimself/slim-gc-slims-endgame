/* --- the tier borders on the weapon emblems (0.0.75) ------------------------------------------- *
 * The user (20 Dec): a Hyper, Seraph, Quantum or Experimental weapon's emblem (the HUD's, the quick
 * select's, the weapon vendors', the Weapons screen's) keeps its own colour (Platinum, Gold or the
 * game's) with a 1.5-pixel border (1.0.14; 2 before) of the tier's colour round it, corners rounded, in place of the whole
 * emblem in the tier's colour. Carbonox and up keep their solid colour.
 *
 * The border is drawn into the emblem's picture, so every place the game draws the emblem has it. The
 * emblems are 32 x 32 8-bit pictures with 2 clear pixels round the shape, in each level's HUD bank 1
 * (hud_load_banks: kept in memory, LinkHudBank; sent from there each frame: GetFrameTexture,
 * SetupGifPaging). Their 256-colour palettes are shared with pictures of bank 0, which is not kept in
 * memory, so no entry of them is known to be free. A bordered emblem is moved to a palette that only
 * bank 1's pictures use (all the entries those use are known), its colours and the border's put in
 * that palette's unused entries (or one of its own within 3 a channel), its pixels renumbered: the
 * border is the emblem's alpha spread 2 pixels, the emblem over it. The game multiplies an emblem by
 * its tint (texel x tint / 128), so the border's colour is the tier's divided by the weapon's tint
 * (Item_Colors; the vendor's rows are given the same, version_color). All put back before the next
 * change, and the game's own load starts each level afresh.
 *
 * The tables (g_hud_group_size_table: header, elements, pairs, entries a (pictures), entries b
 * (palettes); v1.01 0x1B1888) are read where the level's own copy of GetFrameTexture reads them (each
 * level program has one: rac2-decomp config/{levels,us2/levels,pal/levels}/functions.tsv, func_0028E640,
 * 0x2EF4C0 to 0x33AA08 on the three discs), found by its first nine instructions (lui/lw of the pairs,
 * the palettes, the pictures) and checked against the header's own offsets. 0.0.75 read the executable's
 * copy at 0x28E640, which a level's program has written over ("not as expected" in the 20 Dec log). */
#define EM_MAX 24
#define EM_PALS 96
typedef struct { uint32_t hdr, elt, pairs, ea, eb; } em_tab;
typedef struct { uint32_t img, sum; int pair, pal, now; uint8_t px[1024]; } em_rec;
static em_rec g_em[EM_MAX];
static int g_em_n, g_em_codes = -1, g_em_tries; /* g_em_codes: GetFrameTexture's copies found in this level, -1 not looked */
static uint32_t g_em_code[4];
static uint32_t g_em_base, g_em_sig, g_em_hdr;
static uint32_t g_em_tint[TIER_WEAPONS]; /* 0x00BBGGRR: a bordered weapon's tint; 0 no border */
static uint8_t g_em_ok[EM_PALS], g_em_used[EM_PALS][256], g_em_a[1024], g_em_d[1024], g_em_out[1024];

static int em_sw(int c) { return (c & 0xE7) | ((c & 8) << 1) | ((c & 0x10) >> 1); } /* a texel's palette entry (CSM1) */
static uint32_t em_col(uint32_t pd, int c) { return rd32(pd + 4u * (uint32_t)em_sw(c)); } /* 0xAABBGGRR, alpha 0x80 full */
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
        else if (!g_em_codes) log_("Tier borders: this level's GetFrameTexture not found (solid colours kept)", 0);
    }
    for (n = 0; n < g_em_codes; n++) { /* lui v0, hi; lw v0, lo(v0): the pairs' word, 8 past the table's start */
        a = g_em_code[n];
        g_em_base = ((rd32(a) & 0xFFFFu) << 16) + (uint32_t)(int32_t)(int16_t)(rd32(a + 4u) & 0xFFFFu) - 8u;
        if (em_try(t)) return 1;
    }
    return 0;
}
static int em_pal(const em_tab* t, int p) { return (int16_t)rd16(t->pairs + 4u * (uint32_t)p); }
static int em_img(const em_tab* t, int p) { return (int16_t)rd16(t->pairs + 4u * (uint32_t)p + 2u); }
static int em_in1(uint32_t at, int i) { return i >= (int32_t)rd32(at) && i < (int32_t)rd32(at + 4u); } /* group 1 of a group table */
static int em_close(uint32_t a, uint32_t b) {
    int k, d;
    for (k = 0; k < 32; k += 8)
        if ((d = (int)(a >> k & 0xFFu) - (int)(b >> k & 0xFFu)) < -3 || d > 3) return 0;
    return 1;
}
static int em_index(int x, uint32_t pd, uint32_t v) { /* an entry of palette slot x for colour v, put in a free one if none is close; -1 full */
    int c, f = -1;
    for (c = 0; c < 256; c++)
        if (g_em_used[x][c]) {
            if (em_close(em_col(pd, c), v)) return c;
        } else if (f < 0) f = c;
    if (f >= 0) wr32(pd + 4u * (uint32_t)em_sw(f), v), g_em_used[x][f] = 1;
    return f;
}
/* The emblem's pixels px (palette opd) with the border o (texel colour 0x00BBGGRR) into g_em_out,
 * numbered in palette slot x (data pd). */
static int em_build(int x, uint32_t pd, const uint8_t* px, uint32_t opd, uint32_t o) {
    int i, dx, dy, k;
    for (i = 0; i < 1024; i++) g_em_a[i] = (uint8_t)((k = (int)(em_col(opd, px[i]) >> 24)) > 0x80 ? 0x80 : k);
    for (i = 0; i < 1024; i++) {
        int m = 0, y = i >> 5, xx = i & 31;
        for (dy = -2; dy <= 2; dy++)
            for (dx = -2; dx <= 2; dx++)
                if ((dx * dx != 4 || dy * dy != 4) && y + dy >= 0 && y + dy < 32 && xx + dx >= 0 && xx + dx < 32) {
                    /* 1.0.14 (the user: a touch thinner): 1.5 texels, the second ring at half its alpha (was 2 whole) */
                    int v = g_em_a[(y + dy) * 32 + xx + dx];
                    if (dx * dx == 4 || dy * dy == 4) v /= 2;
                    if (v > m) m = v;
                }
        g_em_d[i] = (uint8_t)m;
    }
    for (i = 0; i < 1024; i++) {
        uint32_t c = em_col(opd, px[i]), v = c;
        int a = g_em_a[i], d = g_em_d[i];
        if (!d) v = o; /* clear: the border's colour, so the picture's smoothing takes no other in at its edge */
        else if (a < 0x80) { /* the emblem (alpha a) over the border (alpha d) */
            int w = d * (128 - a) / 128, s = a + w, ch;
            v = (uint32_t)s << 24;
            for (ch = 0; ch < 24; ch += 8)
                v |= (uint32_t)((((int)(c >> ch & 0xFFu) * a + (int)(o >> ch & 0xFFu) * w) + s / 2) / s) << ch;
        }
        if ((k = em_index(x, pd, v)) < 0) return 0;
        g_em_out[i] = (uint8_t)k;
    }
    return 1;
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
static uint32_t em_sum(uint32_t a) {
    uint32_t s = 0, i;
    for (i = 0; i < 1024u; i++) s = s * 31u + rd8(a + i);
    return s;
}
static void em_restore(const em_tab* t) { /* the last borders back as they were, where they are still this load's */
    int n, i;
    for (n = 0; n < g_em_n; n++)
        if (t->hdr == g_em_hdr && em_pal(t, g_em[n].pair) == g_em[n].now && em_sum(g_em[n].img) == g_em[n].sum) {
            for (i = 0; i < 1024; i++) wr8(g_em[n].img + (uint32_t)i, g_em[n].px[i]);
            wr16(t->pairs + 4u * (uint32_t)g_em[n].pair, (uint16_t)g_em[n].pal);
        }
    g_em_n = 0;
}
static void em_apply(const em_tab* t) {
    uint32_t h = t->hdr, pa = h + 0x14u, ia = h + 0x34u;
    int np = rd16(h + 2u), p0 = (int32_t)rd32(pa), w, p, x, done = 0, room = 0, k;
    char b[300];
    int m = sappend(b, 0, sizeof b, "Tier borders:");
    em_restore(t);
    g_em_hdr = h;
    for (w = 0; w < TIER_WEAPONS; w++) g_em_tint[w] = 0;
    if (S.pack_icons) { /* 1.0.14 (the user): a texture pack's weapon icons. OpenRAC finds a pack's picture by the hash of the
                         * emblem's own texels (texture_pack::image_hash), which a border changes: with the setting on, no
                         * border is drawn in, so the pack's icons show; Hyper to Experimental take their tier's solid colour
                         * (item_colors), as Carbonox and up do */
        log_("Tier borders: off (Texture Pack Weapon Icons on): tiers shown by their solid colour", 0);
        return;
    }
    /* the palettes only bank 1's pictures use, and the entries they use */
    for (x = 0; x < EM_PALS; x++) {
        g_em_ok[x] = em_in1(pa, p0 + x);
        for (k = 0; k < 256; k++) g_em_used[x][k] = 0;
    }
    for (p = 0; p < np; p++) {
        int pl = em_pal(t, p) - p0, im = em_img(t, p);
        uint32_t e = t->ea + 8u * (uint32_t)im, d = rd32(e), n;
        if (pl < 0 || pl >= EM_PALS || !g_em_ok[pl]) continue;
        if (!em_in1(ia, im) || !in_ram(d) || rd8(e + 6u) > 8 || rd8(e + 7u) > 8) { g_em_ok[pl] = 0; continue; }
        for (n = 1u << (rd8(e + 6u) + rd8(e + 7u)); n--;) g_em_used[pl][rd8(d + n)] = 1;
    }
    for (w = 0; w < TIER_WEAPONS && g_em_n < EM_MAX; w++) {
        int item = TW[w].item, tier = tiered(item) ? g_tier[item] : 0, key, pair = -1, pal, im, shared = 0;
        uint32_t r, e, img, opd, tint, rgb, o = 0;
        if (tier < 1 || tier > 4) continue;
        for (r = t->elt, key = rd16(row_of(item) + 0x3Cu), k = 0; k < 1024 && rd16(r) != 0xFFFFu; k++, r += 8u)
            if (rd16(r) == key) { pair = rd16(r + 2u) ? rd16(r + 4u) : -1; break; }
        if (pair < 0 || pair >= np) { m = sappend(b, m, sizeof b, " no emblem for "), m = sappend(b, m, sizeof b, TW[w].name); continue; }
        pal = em_pal(t, pair), im = em_img(t, pair), e = t->ea + 8u * (uint32_t)im, img = rd32(e);
        opd = rd32(t->eb + 8u * (uint32_t)pal);
        for (p = 0; p < np; p++) shared |= p != pair && em_img(t, p) == im;
        if (shared || !em_in1(ia, im) || !em_in1(pa, pal) || !in_ram(img) || !in_ram(opd) || rd8(e + 6u) != 5 || rd8(e + 7u) != 5) {
            m = sappend(b, m, sizeof b, " not a bank-1 32x32 emblem: "), m = sappend(b, m, sizeof b, TW[w].name);
            continue;
        }
        tint = em_tint(item), rgb = TIER_RGB[tier - 1];
        for (k = 0; k < 3; k++) { /* the tier's colour (0xRRGGBB) over the tint (0x00BBGGRR), as a texel (0x00BBGGRR) */
            uint32_t tc = rgb >> (16 - 8 * k) & 0xFFu, tn = tint >> (8 * k) & 0xFFu, v = tn ? tc * 128u / tn : 255u;
            o |= (v > 255u ? 255u : v) << (8 * k);
        }
        g_em[g_em_n].img = img, g_em[g_em_n].pair = pair, g_em[g_em_n].pal = pal;
        for (k = 0; k < 1024; k++) g_em[g_em_n].px[k] = rd8(img + (uint32_t)k);
        for (x = 0; x < EM_PALS; x++) {
            uint32_t pd = rd32(t->eb + 8u * (uint32_t)(p0 + x));
            if (!g_em_ok[x] || !in_ram(pd) || !em_build(x, pd, g_em[g_em_n].px, opd, o)) continue;
            for (k = 0; k < 1024; k++) wr8(img + (uint32_t)k, g_em_out[k]);
            wr16(t->pairs + 4u * (uint32_t)pair, (uint16_t)(p0 + x));
            g_em[g_em_n].sum = em_sum(img);
            g_em[g_em_n++].now = p0 + x, g_em_tint[w] = tint, done++;
            break;
        }
        if (x == EM_PALS) room++, m = sappend(b, m, sizeof b, " no palette room for "), m = sappend(b, m, sizeof b, TW[w].name);
    }
    m = sappend(b, m, sizeof b, " "), put_int(b, &m, done), m = sappend(b, m, sizeof b, " emblems bordered");
    if (room) m = sappend(b, m, sizeof b, " (those without room keep their solid colour)");
    b[m] = 0, log_(b, 0);
}
static void em_reset(void) { g_em_n = 0, g_em_sig = 0, g_em_codes = -1, g_em_tries = 0; } /* a new level: its HUD loaded afresh, nothing to put back */
static void em_tick(void) { /* each frame: again when a tier, a tint's cause or the HUD's load changed */
    em_tab t;
    uint32_t sig = 2166136261u;
    int w, n;
    if (!em_tables(&t)) return;
    for (w = 0; w < TIER_WEAPONS; w++) {
        int item = TW[w].item;
        sig = (sig ^ (uint32_t)(tiered(item) ? g_tier[item] : 0) ^ (g_effective & bit(item) ? 0x100u : 0u)) * 16777619u;
        sig = (sig ^ rd8(row_of(item) + ROW_VERSION)) * 16777619u;
    }
    sig = (sig ^ t.hdr) * 16777619u;
    for (n = 0; n < g_em_n && em_pal(&t, g_em[n].pair) == g_em[n].now; n++) {}
    if (sig == g_em_sig && n == g_em_n) return;
    g_em_sig = sig;
    em_apply(&t);
}

/* The weapons menu's pictures for Platinum, Gold and Carbonox weapons (0.0.20).
 *
 * The menu streams each weapon's 256x256 picture from HUD.WAD: its record's +0x06 (the menu's
 * "material", g_selected_item_material) indexes the picture list, which starts at the header's word
 * 1410 (every picture of v1.01, v2.00 and PAL sits at the same word). The user's pictures ship as
 * assets/pictures/<p|g|c><word>.png (Platinum, Gold, Carbonox; 8-bit RGB). For each weapon with a
 * flag (Carbonox, tier 5 and up, over Gold or Platinum) every picture of its record chain is given a
 * sharper page (openrac_api.sharp_cells): the game's own picture (read from the player's HUD.WAD) to
 * know it by, the user's picture in its place. A picture of the chain without its own file takes the
 * weapon's (the Sheepinator never shows its upgraded picture). Nothing of the game's is shipped. */
#define PIC_FIRST 1410
#define PIC_LAST 1562
#define PIC_PX (256 * 256)
#define PIC_MAX 32
#define HUD_HDR 6256

static uint8_t g_pic_orig[PIC_MAX][PIC_PX * 3], g_pic_new[PIC_MAX][PIC_PX * 3];
static uint8_t g_pic_io[256 * 1024], g_pic_out[200 * 1024];
static uint32_t g_hud_hdr[HUD_HDR / 4];
static int g_hud_state; /* 0 unread, 1 read, -1 none */
static char g_hud_path[600];
static int8_t g_pic_has[3][(PIC_LAST - PIC_FIRST) / 2 + 1]; /* 0 unknown, 1 a file, -1 none */
static uint32_t g_pic_sig = 1u, g_pic_tick;
static int g_pic_pages;

static uint32_t rd_le32(const uint8_t* p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int same4(const uint8_t* a, const char* b) { return a[0] == (uint8_t)b[0] && a[1] == (uint8_t)b[1] && a[2] == (uint8_t)b[2] && a[3] == (uint8_t)b[3]; }
static void pic_log(const char* what, int item, int w, int v, int own) {
    char buf[96];
    int n = 0;
    put_int(buf, &n, item); n = sappend(buf, n, sizeof buf, " "); put_int(buf, &n, w); n = sappend(buf, n, sizeof buf, " ");
    if (v >= 0) { buf[n++] = "pgc"[v]; put_int(buf, &n, own); }
    buf[n] = 0;
    log_(what, buf);
}

/* --- inflate (RFC 1951), for the PNGs ----------------------------------------------------- */
typedef struct { const uint8_t* s; uint32_t n, at, bits, nb; uint8_t* o; uint32_t on, oat; } infl;
typedef struct { uint16_t count[16], sym[288]; } huff;
static int ibits(infl* d, int k) {
    uint32_t v;
    while (d->nb < (uint32_t)k) { if (d->at >= d->n) return -1; d->bits |= (uint32_t)d->s[d->at++] << d->nb; d->nb += 8; }
    v = d->bits & ((1u << k) - 1u); d->bits >>= k; d->nb -= k;
    return (int)v;
}
static void hbuild(huff* h, const uint8_t* len, int n) {
    uint16_t off[16];
    int i;
    for (i = 0; i < 16; i++) h->count[i] = 0;
    for (i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    for (off[1] = 0, i = 1; i < 15; i++) off[i + 1] = (uint16_t)(off[i] + h->count[i]);
    for (i = 0; i < n; i++) if (len[i]) h->sym[off[len[i]]++] = (uint16_t)i;
}
static int hdecode(infl* d, const huff* h) {
    int code = 0, first = 0, index = 0, len, b;
    for (len = 1; len < 16; len++) {
        if ((b = ibits(d, 1)) < 0) return -1;
        code |= b;
        if (code - h->count[len] < first) return h->sym[index + (code - first)];
        index += h->count[len]; first += h->count[len]; first <<= 1; code <<= 1;
    }
    return -1;
}
static int inflate_block(infl* d, const huff* lit, const huff* dist) {
    static const uint16_t LB[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const uint8_t LE[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static const uint16_t DB[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t DE[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
    for (;;) {
        int s = hdecode(d, lit), len, ds, e, dd;
        if (s < 0) return -1;
        if (s < 256) { if (d->oat >= d->on) return -1; d->o[d->oat++] = (uint8_t)s; continue; }
        if (s == 256) return 0;
        s -= 257;
        if (s >= 29 || (e = ibits(d, LE[s])) < 0) return -1;
        len = LB[s] + e;
        if ((ds = hdecode(d, dist)) < 0 || ds >= 30 || (e = ibits(d, DE[ds])) < 0) return -1;
        dd = DB[ds] + e;
        if ((uint32_t)dd > d->oat || d->oat + (uint32_t)len > d->on) return -1;
        while (len--) { d->o[d->oat] = d->o[d->oat - dd]; d->oat++; }
    }
}
static int inflate_all(infl* d) {
    static const uint8_t ORD[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    huff lit, dist;
    uint8_t len[320];
    int last, type, i;
    do {
        if ((last = ibits(d, 1)) < 0 || (type = ibits(d, 2)) < 0) return -1;
        if (type == 0) {
            uint32_t n;
            d->bits = 0, d->nb = 0;
            if (d->at + 4 > d->n) return -1;
            n = d->s[d->at] | (uint32_t)d->s[d->at + 1] << 8; d->at += 4;
            if (d->at + n > d->n || d->oat + n > d->on) return -1;
            while (n--) d->o[d->oat++] = d->s[d->at++];
            continue;
        }
        if (type == 1) {
            for (i = 0; i < 288; i++) len[i] = (uint8_t)(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
            hbuild(&lit, len, 288);
            for (i = 0; i < 30; i++) len[i] = 5;
            hbuild(&dist, len, 30);
        } else if (type == 2) {
            int hl = ibits(d, 5) + 257, hd = ibits(d, 5) + 1, hc = ibits(d, 4) + 4, n = 0;
            huff code;
            if (hc < 4) return -1;
            for (i = 0; i < 19; i++) len[ORD[i]] = 0;
            for (i = 0; i < hc; i++) { int v = ibits(d, 3); if (v < 0) return -1; len[ORD[i]] = (uint8_t)v; }
            hbuild(&code, len, 19);
            while (n < hl + hd) {
                int s = hdecode(d, &code), rep = 0, v = 0;
                if (s < 0) return -1;
                if (s < 16) { len[n++] = (uint8_t)s; continue; }
                if (s == 16) { if (!n) return -1; v = len[n - 1]; rep = 3 + ibits(d, 2); }
                else if (s == 17) rep = 3 + ibits(d, 3);
                else rep = 11 + ibits(d, 7);
                if (rep < 3 || n + rep > hl + hd) return -1;
                while (rep--) len[n++] = (uint8_t)v;
            }
            hbuild(&lit, len, hl);
            hbuild(&dist, len + hl, hd);
        } else return -1;
        if (inflate_block(d, &lit, &dist) < 0) return -1;
    } while (!last);
    return 0;
}

static int read_file(const char* path, uint8_t* buf, uint32_t max) {
    FILE* f = fopen(path, "rb");
    size_t n;
    if (!f) return -1;
    n = fread(buf, 1, max, f);
    fclose(f);
    return (int)n;
}
static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* A 256x256 8-bit RGB PNG (no interlace) into out; 0 when it is not one. */
static int png_rgb(const char* path, uint8_t* out) {
    int n = read_file(path, g_pic_io, sizeof g_pic_io), at = 8, y, x;
    uint32_t z = 0;
    infl d;
    if (n < 33 || g_pic_io[1] != 'P' || be32(g_pic_io + 16) != 256 || be32(g_pic_io + 20) != 256 ||
        g_pic_io[24] != 8 || g_pic_io[25] != 2 || g_pic_io[28] != 0) return 0;
    while (at + 12 <= n) { /* the IDAT chunks joined in place */
        uint32_t len = be32(g_pic_io + at);
        if (len > (uint32_t)(n - at - 12)) return 0;
        if (same4(g_pic_io + at + 4, "IDAT")) { uint32_t k; for (k = 0; k < len; k++) g_pic_io[z + k] = g_pic_io[at + 8 + k]; z += len; }
        at += 12 + (int)len;
    }
    if (z < 3) return 0;
    d.s = g_pic_io + 2, d.n = z - 2, d.at = 0, d.bits = 0, d.nb = 0, d.o = g_pic_out, d.on = 256u * 769u, d.oat = 0;
    if (inflate_all(&d) < 0 || d.oat != 256u * 769u) return 0;
    for (y = 0; y < 256; y++) {
        const uint8_t* r = g_pic_out + y * 769 + 1;
        uint8_t *o = out + y * 768, *up = y ? o - 768 : 0;
        int f = r[-1];
        for (x = 0; x < 768; x++) {
            int a = x >= 3 ? o[x - 3] : 0, b = up ? up[x] : 0, c = (up && x >= 3) ? up[x - 3] : 0, v = r[x];
            if (f == 1) v += a;
            else if (f == 2) v += b;
            else if (f == 3) v += (a + b) >> 1;
            else if (f == 4) {
                int p = a + b - c, pa = p > a ? p - a : a - p, pb = p > b ? p - b : b - p, pc = p > c ? p - c : c - p;
                v += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : c;
            } else if (f) return 0;
            o[x] = (uint8_t)v;
        }
    }
    return 1;
}

/* --- the game's picture, from the player's HUD.WAD ---------------------------------------- */
/* Its WAD packing (func_0020C468, as OpenRAC's extractor reads it): out's length or -1. */
static int wad_unpack(const uint8_t* s, uint32_t n, uint8_t* o, uint32_t on) {
    uint32_t end, at = 16, oat = 0;
    int need_match;
    if (n < 16 || s[0] != 'W' || s[1] != 'A' || s[2] != 'D') return -1;
    end = s[3] | (uint32_t)s[4] << 8 | (uint32_t)s[5] << 16 | (uint32_t)s[6] << 24;
    if (end < 16 || end > n) return -1;
    if (at < end && s[at] > 0x11) {
        uint32_t c = s[at++] - 0x11u;
        if (at + c > end || oat + c > on) return -1;
        while (c--) o[oat++] = s[at++];
    }
    need_match = oat != 0;
    while (at < end) {
        uint32_t tag = s[at++], count, dist, t;
        if (tag < 0x10) {
            if (need_match) return -1;
            if (tag) count = tag + 3;
            else { if (at >= end) return -1; count = s[at++] + 18u; }
            if (at + count > end || oat + count > on) return -1;
            while (count--) o[oat++] = s[at++];
            need_match = 1;
            continue;
        }
        if (tag >= 0x40) {
            if (at >= end) return -1;
            dist = 1 + ((tag >> 2) & 7) + s[at++] * 8u;
            count = (tag >> 5) + 1;
        } else {
            uint32_t lo, hi;
            count = tag >= 0x20 ? tag & 31 : tag & 7;
            if (!count) { if (at >= end) return -1; count = s[at++] + (tag >= 0x20 ? 31u : 7u); }
            if (at + 2 > end) return -1;
            lo = s[at], hi = s[at + 1]; at += 2;
            if (tag >= 0x20) { count += 2; dist = 1 + (lo >> 2) + hi * 64; }
            else {
                dist = (tag & 8) * 2048 + (lo >> 2) + hi * 64;
                if (dist) { dist += 0x4000; count += 2; }
                else if (count == 1) count = 0;
                else { at = 16 + (at - 16 + 0x1FFF) / 0x2000 * 0x2000; if (at > end) return -1; need_match = 0; continue; }
            }
        }
        if (dist > oat || oat + count > on) return -1;
        while (count--) { o[oat] = o[oat - dist]; oat++; }
        t = s[at - 2] & 3;
        if (t) { uint32_t k = t; if (at + k > end || oat + k > on) return -1; while (k--) o[oat++] = s[at++]; }
        need_match = t != 0;
    }
    return (int)oat;
}

static int hud_open(void) {
    char dir[512];
    int n;
    FILE* f;
    if (g_hud_state) return g_hud_state > 0;
    g_hud_state = -1;
    if (g_api->api_minor < 33 || !g_api->game_data_dir) return 0;
    n = g_api->game_data_dir(g_mod, "rac2", dir, sizeof dir);
    if (n <= 0 || n >= (int)sizeof dir) return 0;
    n = sappend(g_hud_path, 0, sizeof g_hud_path, dir);
    sappend(g_hud_path, n, sizeof g_hud_path, "/iso_data/rac2/G/HUD.WAD");
    if (!(f = fopen(g_hud_path, "rb"))) { log_("Pictures: no HUD.WAD at ", g_hud_path); return 0; }
    n = (int)fread(g_hud_hdr, 1, sizeof g_hud_hdr, f);
    fclose(f);
    if (n != HUD_HDR || g_hud_hdr[0] != HUD_HDR) { log_("Pictures: HUD.WAD's header unexpected", 0); return 0; }
    g_hud_state = 1;
    return 1;
}

/* The game's picture at header word w, as its texels show it (palette applied, RGB). */
static int hud_picture(int w, uint8_t* out) {
        uint32_t sector, count, i;
    int n, o;
    FILE* f;
    const uint8_t *pal, *px;
    if (!hud_open() || w < 2 || w + 1 >= HUD_HDR / 4) return 0;
    sector = g_hud_hdr[w], count = g_hud_hdr[w + 1];
    if (!count || count * 2048u > sizeof g_pic_io || !(f = fopen(g_hud_path, "rb"))) return 0;
    n = fseek(f, (long)(sector * 2048u), 0) ? 0 : (int)fread(g_pic_io, 1, count * 2048u, f);
    fclose(f);
    if (n <= 0 || (n = wad_unpack(g_pic_io, (uint32_t)n, g_pic_out, sizeof g_pic_out)) < 0x420 + PIC_PX) return 0;
    for (o = 0; o + 0x420 + PIC_PX <= n && !same4(g_pic_out + o, "2FIP"); o += 4) {}
    if (o + 0x420 + PIC_PX > n || rd_le32(g_pic_out + o + 8) != 256 || rd_le32(g_pic_out + o + 12) != 256 ||
        rd_le32(g_pic_out + o + 16) != 0x13) return 0;
    pal = g_pic_out + o + 0x20, px = g_pic_out + o + 0x420;
    for (i = 0; i < PIC_PX; i++) {
        uint32_t c = px[i], k = (c & 0xE7u) | ((c & 8u) << 1) | ((c & 0x10u) >> 1);
        out[3 * i] = pal[4 * k], out[3 * i + 1] = pal[4 * k + 1], out[3 * i + 2] = pal[4 * k + 2];
    }
    return 1;
}

/* --- which pictures ------------------------------------------------------------------------ */
static const char PIC_KIND[3] = {'p', 'g', 'c'};
static int pic_path(int v, int w, char* p) {
    int n = mod_root();
    if (!n) return 0;
    n = sappend(p, sappend(p, 0, 600, g_root), 600, "assets/pictures/");
    p[n++] = PIC_KIND[v];
    p[n++] = (char)('0' + w / 1000), p[n++] = (char)('0' + w / 100 % 10), p[n++] = (char)('0' + w / 10 % 10), p[n++] = (char)('0' + w % 10);
    sappend(p, n, 600, ".png");
    return 1;
}
static int pic_has(int v, int w) {
    int8_t* h = &g_pic_has[v][(w - PIC_FIRST) / 2];
    if (!*h) {
        char p[600];
        FILE* f = pic_path(v, w, p) ? fopen(p, "rb") : 0;
        *h = f ? 1 : -1;
        if (f) fclose(f);
    }
    return *h > 0;
}
/* 0 Platinum, 1 Gold, 2 Carbonox; -1 none. */
static int pic_variant(int item) {
    if (tiered(item) && g_tier[item] >= 5) return 2;
    if (g_effective & bit(item)) return IS_GOLD(item) ? 1 : 0;
    return -1;
}
/* The weapons menu's picture stream (g_menu_cursor_object, a MenuStream: its entries indexed by the
 * record's +0x06; rac2-decomp 002D5E98-stream.c, 002C7748.c) starts two words before the first
 * picture: index m is HUD.WAD's header word 1432 + 2m (0.0.25's log, v1.01: the stream's entries at
 * 0x14CEA8; the Heavy Lancer's record 2 is picture 013, word 1436, and the Blitz Cannon's 12 is
 * picture 023, word 1456, as the user's screenshots show them). The pictures' words are the same on
 * every disc (their HUD.WAD headers compared). */
static uint32_t pic_entries(void) { return 1; }
static int pic_word(int m) {
    int w = 1432 + 2 * m;
    return m >= 0 && w >= PIC_FIRST && w <= PIC_LAST ? w : 0;
}
/* The header words of the item's record chain's pictures; how many. */
static int pic_words(int item, int* ws) {
    int r = rd8(g_slot + (uint32_t)item), guard, n = 0, i;
    for (guard = 0; guard < 8 && (int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x4C) > 0; guard++)
        r = (int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x4C);
    for (guard = 0; guard < 8 && r > 0; guard++) {
        int w = pic_word((int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x06));
        if (w) {
            for (i = 0; i < n && ws[i] != w; i++) {}
            if (i == n) ws[n++] = w;
        }
        r = (int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x4A);
    }
    return n;
}

static void pictures_tick(void) {
    int item, v, n, i, ws[8], got = 0, fall;
    uint32_t sig = 2166136261u ^ (pic_entries() ? 1u : 0u);
    static openrac_sharp_page pages[PIC_MAX];
    static openrac_sharp_cell cells[PIC_MAX];
    if (!g_table || g_api->api_minor < 36 || !g_api->sharp_cells || g_api->loaded_level() < 0 || (++g_pic_tick % 15u)) return;
    for (item = 1; item < ITEM_COUNT; item++)
        if (owns(item) && (v = pic_variant(item)) >= 0) {
            n = pic_words(item, ws);
            sig = (sig ^ (uint32_t)(item * 4 + v)) * 16777619u;
            for (i = 0; i < n; i++) sig = (sig ^ (uint32_t)ws[i]) * 16777619u;
        }
    if (sig == g_pic_sig) return;
    g_pic_sig = sig;
    for (item = 1; item < ITEM_COUNT && got < PIC_MAX; item++) {
        if (!owns(item) || (v = pic_variant(item)) < 0) continue;
        n = pic_words(item, ws);
        for (fall = -1, i = n - 1; i >= 0; i--) if (pic_has(v, ws[i])) { fall = ws[i]; break; }
        if (fall < 0) continue;
        for (i = 0; i < n && got < PIC_MAX; i++) {
            char p[600];
            int own = pic_has(v, ws[i]) ? ws[i] : fall;
            if (!hud_picture(ws[i], g_pic_orig[got]) || !pic_path(v, own, p) || !png_rgb(p, g_pic_new[got])) {
                pic_log("Pictures: not read: item/word ", item, ws[i], v, own);
                continue;
            }
            cells[got].size = sizeof cells[got], cells[got].x = 0, cells[got].y = 0, cells[got].w = 256, cells[got].h = 256;
            cells[got].rgb = g_pic_orig[got], cells[got].sharp = g_pic_new[got];
            pages[got].size = sizeof pages[got], pages[got].width = 256, pages[got].height = 256, pages[got].scale = 1;
            pages[got].cells = &cells[got], pages[got].count = 1;
            pic_log("Pictures: item/word ", item, ws[i], v, own);
            got++;
        }
    }
    if (!got) { /* why: once a change */
        char b[120];
        int n = sappend(b, 0, sizeof b, "Pictures: none; entries ");
        uint32_t e = pic_entries();
        put_int(b, &n, (int)(e & 0x7FFFFFFF));
        for (item = 1; item < ITEM_COUNT && n < 100; item++)
            if (owns(item) && pic_variant(item) >= 0) {
                n = sappend(b, n, sizeof b, " "), put_int(b, &n, item), n = sappend(b, n, sizeof b, ":");
                put_int(b, &n, (int16_t)rd16(row_of(item) + 0x06));
            }
        b[n] = 0, log_(b, 0);
    }
    if (got || g_pic_pages) g_api->sharp_cells(g_mod, pages, got);
    g_pic_pages = got;
}

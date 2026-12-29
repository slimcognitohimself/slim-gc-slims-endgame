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
/* --- a texture pack's weapon icons with the tier borders (1.0.15) --------------------------------- *
 * OpenRAC finds a pack's picture by the hash of the texture's texels as it decodes them
 * (texture_pack::image_hash: FNV-1a 64 over the width, the height, 4 bytes each, low first, then
 * each texel's R, G, B, A, the alpha the GS's 0-128). A border changes the texels, so the pack's
 * picture of the emblem is not found. With Texture Pack Weapon Icons on, each bordered emblem's
 * picture is written into the user's own pack (<data>/texture_packs/rac2-<disc>/Endgame borders/,
 * named by the bordered emblem's hash): the pack's own picture of the plain emblem (its SVG as it
 * is, or its PNG) with the tier's border traced around the pack's own shape (pk_write). The game reads the pack
 * as it starts: a picture written now shows from the next start. Only pictures named by a hash
 * (16 hex digits, .svg or .png) are looked for; a KTX2 one keeps the game's bordered emblem. */
#if defined(_WIN32)
typedef struct { unsigned long attr, t[6], hi, lo, r0, r1; char name[260], alt[14]; } pk_find;
__declspec(dllimport) void* __stdcall FindFirstFileA(const char*, pk_find*);
__declspec(dllimport) int __stdcall FindNextFileA(void*, pk_find*);
__declspec(dllimport) int __stdcall FindClose(void*);
#else
#include <dirent.h>
#endif
#define PK_MAX 24
static uint64_t g_pk_want[PK_MAX];       /* the plain emblems' hashes asked for */
static char g_pk_src[PK_MAX][400];       /* their pictures in the pack ("" not found) */
static int g_pk_n, g_pk_walked = -1;      /* g_pk_walked: g_pk_n when the pack was last walked */
static char g_pk_dir[400];
static int g_pk_dn = -1;
static uint8_t g_pk_buf[1u << 20];
static void pk_put(FILE* f, const char* s);
static int pk_hex(const char* s, uint64_t* h) { /* "0123456789abcdef.svg" / ".png": 1 svg, 2 png */
    int i;
    uint64_t v = 0;
    for (i = 0; i < 16; i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') v = v << 4 | (uint64_t)(c - '0');
        else if (c >= 'a' && c <= 'f') v = v << 4 | (uint64_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v = v << 4 | (uint64_t)(c - 'A' + 10);
        else return 0;
    }
    *h = v;
    if ((s[16] == '.') && (s[17] | 32) == 's' && (s[18] | 32) == 'v' && (s[19] | 32) == 'g' && !s[20]) return 1;
    if ((s[16] == '.') && (s[17] | 32) == 'p' && (s[18] | 32) == 'n' && (s[19] | 32) == 'g' && !s[20]) return 2;
    return 0;
}
static int pk_pack(void) { /* the own pack's folder, with its separator; 0 none */
    if (g_pk_dn >= 0) return g_pk_dn;
    g_pk_dn = 0;
    if (!g_api->plugins_folder) return 0;
    {
        int n = g_api->plugins_folder(g_pk_dir, 300);
        while (n > 0 && (g_pk_dir[n - 1] == '/' || g_pk_dir[n - 1] == '\\')) n--;
        while (n > 0 && g_pk_dir[n - 1] != '/' && g_pk_dir[n - 1] != '\\') n--; /* <data>/ */
        if (n <= 0) return 0;
        n = sappend(g_pk_dir, n, sizeof g_pk_dir, "texture_packs/rac2-");
        n = sappend(g_pk_dir, n, sizeof g_pk_dir, D->version), n = sappend(g_pk_dir, n, sizeof g_pk_dir, "/");
        g_pk_dir[n] = 0;
        return g_pk_dn = n;
    }
}
static void pk_found(const char* dir, int n, const char* name) {
    uint64_t h;
    int i;
    if (!pk_hex(name, &h)) return;
    for (i = 0; i < g_pk_n; i++)
        if (g_pk_want[i] == h && !g_pk_src[i][0]) {
            int m = sappend(g_pk_src[i], 0, sizeof g_pk_src[i], dir);
            m = sappend(g_pk_src[i], n < m ? n : m, sizeof g_pk_src[i], name);
            g_pk_src[i][m] = 0;
        }
}
static void pk_walk(char* dir, int n, int depth) { /* dir: n chars ending in a separator */
    if (depth > 6 || n > 330) return;
#if defined(_WIN32)
    {
        pk_find f;
        void* h;
        dir[n] = '*', dir[n + 1] = 0;
        h = FindFirstFileA(dir, &f);
        dir[n] = 0;
        if (h == (void*)(intptr_t)-1) return;
        do {
            if (f.name[0] == '.') continue;
            if (f.attr & 0x10u) {
                int m = sappend(dir, n, 400, f.name);
                if (m < 398) dir[m] = '/', dir[m + 1] = 0, pk_walk(dir, m + 1, depth + 1);
                dir[n] = 0;
            } else pk_found(dir, n, f.name);
        } while (FindNextFileA(h, &f));
        FindClose(h);
    }
#else
    {
        DIR* d = opendir(dir);
        struct dirent* e;
        if (!d) return;
        while ((e = readdir(d)) != 0) {
            DIR* sub;
            int m;
            if (e->d_name[0] == '.') continue;
            if (pk_hex(e->d_name, &(uint64_t){0})) { pk_found(dir, n, e->d_name); continue; }
            m = sappend(dir, n, 400, e->d_name);
            dir[m] = 0;
            if (m < 398 && (sub = opendir(dir)) != 0) closedir(sub), dir[m] = '/', dir[m + 1] = 0, pk_walk(dir, m + 1, depth + 1);
            dir[n] = 0;
        }
        closedir(d);
    }
#endif
}
static uint64_t pk_hash(const uint8_t* px, uint32_t pd) { /* image_hash of a 32 x 32 emblem: pixels px, palette pd */
    uint64_t h = 1469598103934665603ull;
    int i, k;
    for (i = 0; i < 8; i++) h = (h ^ (i == 0 || i == 4 ? 32u : 0u)) * 1099511628211ull;
    for (i = 0; i < 1024; i++) {
        uint32_t c = em_col(pd, px[i]);
        for (k = 0; k < 32; k += 8) h = (h ^ (c >> k & 0xFFu)) * 1099511628211ull;
    }
    return h;
}
static void pk_b64(FILE* f, const uint8_t* p, int n) {
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char q[4];
    int i;
    for (i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)p[i] << 16 | (i + 1 < n ? (uint32_t)p[i + 1] << 8 : 0u) | (i + 2 < n ? p[i + 2] : 0u);
        q[0] = T[v >> 18], q[1] = T[v >> 12 & 63], q[2] = i + 1 < n ? T[v >> 6 & 63] : '=', q[3] = i + 2 < n ? T[v & 63] : '=';
        fwrite(q, 1, 4, f);
    }
}
static const char* pk_attr(const char* tag, const char* end, const char* name, int* len) { /* an attribute's value in a tag */
    int n = 0, k;
    while (name[n]) n++;
    for (; tag + n + 2 < end; tag++)
        if ((tag[0] == ' ' || tag[0] == '\n' || tag[0] == '\t' || tag[0] == '\r')) {
            for (k = 0; k < n && tag[1 + k] == name[k]; k++) {}
            if (k == n && tag[1 + n] == '=' && (tag[2 + n] == '"' || tag[2 + n] == '\'')) {
                const char* v = tag + 3 + n;
                for (*len = 0; v + *len < end && v[*len] != tag[2 + n]; (*len)++) {}
                return v;
            }
        }
    return 0;
}
static void pk_put(FILE* f, const char* s) { int n = 0; while (s[n]) n++; fwrite(s, 1, (size_t)n, f); }
/* The pack's picture `src` of the plain emblem with the border (colour o) traced around it, into the pack as `h`'s.
 * 1.0.21 (the user: the outline must be around the pack's picture, not the game's): the picture is kept once (<g
 * id="se_icon">) and used as an alpha mask, moved 1 texel (the picture's width / 32) in 16 directions and, at half its
 * opacity, 2 texels in 24: the emblem's own border (em_build: 1.5 texels, the second ring at half alpha), but of the
 * pack's shape. The mask cuts a rectangle of the border's colour; the picture goes over it. ThorVG (the port's SVG
 * renderer) reads <use>, <mask mask-type="alpha"> and nested <svg>. A file without the marker id (1.0.15's, the border
 * from the game's 32 x 32 texels) is written again. */
static void pk_num(FILE* f, float v) { /* a number to 2 places */
    char b[24];
    int n = 0, i = v < 0.0f ? (int)(-v * 100.0f + 0.5f) : (int)(v * 100.0f + 0.5f);
    if (v < 0.0f) b[n++] = '-';
    put_int(b, &n, i / 100), b[n++] = '.', b[n++] = (char)('0' + i / 10 % 10), b[n++] = (char)('0' + i % 10), b[n] = 0;
    pk_put(f, b);
}
#define PK_MARK "se-outline-2"
static int pk_write(const char* src, uint64_t h, uint32_t o) {
    char out[440], wv[24], hv[24], col[8];
    const char *svg = 0, *tag = 0, *v;
    int n, k, len = 0, kind, wl = 0, hl = 0, i, ring;
    uint64_t dummy;
    float w = 0.0f, f10 = 1.0f;
    FILE* f;
    for (k = 0; src[k]; k++) {}
    while (k > 0 && src[k - 1] != '/') k--;
    kind = pk_hex(src + k, &dummy);
    n = sappend(out, 0, sizeof out, g_pk_dir);
    n = sappend(out, n, sizeof out, "Endgame borders"), out[n] = 0, MAKE_DIR(out);
    n = sappend(out, n, sizeof out, "/");
    for (i = 60; i >= 0; i -= 4) out[n++] = "0123456789abcdef"[h >> i & 15u];
    n = sappend(out, n, sizeof out, ".svg"), out[n] = 0;
    if ((f = fopen(out, "rb")) != 0) { /* written before: kept if it is this way's */
        char head[256];
        int got = (int)fread(head, 1, sizeof head - 1, f), j, marked = 0;
        fclose(f);
        for (j = 0; j + 12 <= got && !marked; j++) marked = head[j] == 's' && head[j + 1] == 'e' && head[j + 2] == '-' && head[j + 3] == 'o' && head[j + 10] == '-' && head[j + 11] == '2';
        if (marked) return 2;
    }
    if (!(f = fopen(src, "rb"))) return 0;
    len = (int)fread(g_pk_buf, 1, sizeof g_pk_buf - 1, f);
    fclose(f);
    if (len <= 0 || len >= (int)sizeof g_pk_buf - 1) return 0;
    g_pk_buf[len] = 0;
    if (kind == 1) { /* the SVG's root tag: its size, and the rest as it is, inside ours */
        for (k = 0; k + 4 < len; k++) {
            if (g_pk_buf[k] == '<' && g_pk_buf[k + 1] == '!' && g_pk_buf[k + 2] == '-' && g_pk_buf[k + 3] == '-') { /* a comment */
                for (k += 4; k + 2 < len && !(g_pk_buf[k] == '-' && g_pk_buf[k + 1] == '-' && g_pk_buf[k + 2] == '>'); k++) {}
                continue;
            }
            if (g_pk_buf[k] == '<' && g_pk_buf[k + 1] == 's' && g_pk_buf[k + 2] == 'v' && g_pk_buf[k + 3] == 'g' && g_pk_buf[k + 4] <= ' ') break;
        }
        if (k + 4 >= len) return 0;
        svg = (const char*)g_pk_buf + k;
        for (tag = svg; *tag && *tag != '>'; tag++) {}
        if (!*tag) return 0;
        if ((v = pk_attr(svg, tag, "width", &k)) && k < 20) for (wl = 0; wl < k && ((v[wl] >= '0' && v[wl] <= '9') || v[wl] == '.'); wl++) wv[wl] = v[wl];
        if ((v = pk_attr(svg, tag, "height", &k)) && k < 20) for (hl = 0; hl < k && ((v[hl] >= '0' && v[hl] <= '9') || v[hl] == '.'); hl++) hv[hl] = v[hl];
        if ((!wl || !hl) && (v = pk_attr(svg, tag, "viewBox", &k)) != 0) { /* its third and fourth numbers */
            int s2 = 0, j = 0;
            for (wl = hl = 0; j < k; s2++) {
                while (j < k && (v[j] == ' ' || v[j] == ',')) j++;
                for (i = 0; j < k && v[j] != ' ' && v[j] != ',' && i < 20; j++, i++)
                    if (s2 == 2) wv[wl++] = v[j];
                    else if (s2 == 3) hv[hl++] = v[j];
            }
        }
        if (!wl || !hl) return 0;
    } else wv[0] = '3', wv[1] = '2', hv[0] = '3', hv[1] = '2', wl = hl = 2;
    wv[wl] = 0, hv[hl] = 0;
    for (i = 0; i < wl; i++) /* its width as a number: a texel is a 32nd of it */
        if (wv[i] == '.') f10 = 0.1f;
        else if (f10 < 1.0f) w += (float)(wv[i] - '0') * f10, f10 *= 0.1f;
        else w = w * 10.0f + (float)(wv[i] - '0');
    if (w <= 0.0f) return 0;
    col[0] = '#';
    for (i = 0; i < 3; i++) col[1 + 2 * i] = "0123456789abcdef"[o >> (8 * i + 4) & 15u], col[2 + 2 * i] = "0123456789abcdef"[o >> (8 * i) & 15u];
    col[7] = 0;
    if (!(f = fopen(out, "wb"))) return 0;
    pk_put(f, "<svg id=\"" PK_MARK "\" xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" width=\"");
    pk_put(f, wv), pk_put(f, "\" height=\""), pk_put(f, hv), pk_put(f, "\" viewBox=\"0 0 "), pk_put(f, wv), pk_put(f, " "), pk_put(f, hv), pk_put(f, "\"");
    if (svg && (v = pk_attr(svg, tag, "data-max-alpha", &k)) != 0 && k < 4) pk_put(f, " data-max-alpha=\""), fwrite(v, 1, (size_t)k, f), pk_put(f, "\"");
    pk_put(f, "><defs><g id=\"se_icon\">");
    if (svg) fwrite(svg, 1, (size_t)(len - (int)(svg - (const char*)g_pk_buf)), f);
    else pk_put(f, "<image width=\"32\" height=\"32\" xlink:href=\"data:image/png;base64,"), pk_b64(f, g_pk_buf, len), pk_put(f, "\"/>");
    pk_put(f, "</g><mask id=\"se_m\" mask-type=\"alpha\" maskUnits=\"userSpaceOnUse\" x=\"-"), pk_put(f, wv), pk_put(f, "\" y=\"-"), pk_put(f, hv);
    pk_put(f, "\" width=\""), pk_num(f, w * 3.0f), pk_put(f, "\" height=\""), pk_num(f, w * 3.0f), pk_put(f, "\">");
    for (ring = 2; ring >= 1; ring--) { /* the half ring first, under the whole one */
        static const float C[24][2] = {{1, 0}, {.966f, .259f}, {.866f, .5f}, {.707f, .707f}, {.5f, .866f}, {.259f, .966f}, {0, 1}, {-.259f, .966f},
                                       {-.5f, .866f}, {-.707f, .707f}, {-.866f, .5f}, {-.966f, .259f}, {-1, 0}, {-.966f, -.259f}, {-.866f, -.5f},
                                       {-.707f, -.707f}, {-.5f, -.866f}, {-.259f, -.966f}, {0, -1}, {.259f, -.966f}, {.5f, -.866f}, {.707f, -.707f},
                                       {.866f, -.5f}, {.966f, -.259f}}; /* every 15 degrees */
        const float r = w / 32.0f * (float)ring;
        if (ring == 2) pk_put(f, "<g opacity=\"0.5\">");
        for (i = 0; i < 24; i++) {
            if (ring == 1 && (i % 3) == 2) continue; /* 16 directions for the whole ring */
            pk_put(f, "<use xlink:href=\"#se_icon\" transform=\"translate("), pk_num(f, r * C[i][0]), pk_put(f, " "), pk_num(f, r * C[i][1]), pk_put(f, ")\"/>");
        }
        if (ring == 2) pk_put(f, "</g>");
    }
    pk_put(f, "</mask></defs><rect x=\"-"), pk_put(f, wv), pk_put(f, "\" y=\"-"), pk_put(f, hv), pk_put(f, "\" width=\""), pk_num(f, w * 3.0f);
    pk_put(f, "\" height=\""), pk_num(f, w * 3.0f), pk_put(f, "\" fill=\""), pk_put(f, col), pk_put(f, "\" mask=\"url(#se_m)\"/><use xlink:href=\"#se_icon\"/></svg>\n");
    fclose(f);
    return 1;
}
/* Emblem w bordered (its plain pixels px, palette opd; now g_em_out in pd, border o): its pack picture. */
static int pk_emblem(const uint8_t* px, uint32_t opd, uint32_t pd, uint32_t o) {
    uint64_t plain = pk_hash(px, opd), now = pk_hash(g_em_out, pd);
    int i;
    if (!pk_pack()) return 0;
    for (i = 0; i < g_pk_n && g_pk_want[i] != plain; i++) {}
    if (i == g_pk_n) {
        if (g_pk_n == PK_MAX) return 0;
        g_pk_want[g_pk_n] = plain, g_pk_src[g_pk_n++][0] = 0;
    }
    if (!g_pk_src[i][0] && g_pk_walked != g_pk_n) { /* the pack walked again only for an emblem not asked for before */
        static char dir[400];
        int n = sappend(dir, 0, sizeof dir, g_pk_dir);
        dir[n] = 0, g_pk_walked = g_pk_n, pk_walk(dir, n, 0);
    }
    return g_pk_src[i][0] ? pk_write(g_pk_src[i], now, o) : -1;
}
static void em_apply(const em_tab* t) {
    uint32_t h = t->hdr, pa = h + 0x14u, ia = h + 0x34u;
    int np = rd16(h + 2u), p0 = (int32_t)rd32(pa), w, p, x, done = 0, room = 0, k, pk_new = 0, pk_had = 0, pk_none = 0;
    char b[300];
    int m = sappend(b, 0, sizeof b, "Tier borders:");
    em_restore(t);
    g_em_hdr = h;
    for (w = 0; w < TIER_WEAPONS; w++) g_em_tint[w] = 0;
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
            if (S.pack_icons) { /* 1.0.15: the pack's picture of it, bordered */
                int r = pk_emblem(g_em[g_em_n].px, opd, pd, o);
                pk_new += r == 1, pk_had += r == 2, pk_none += r <= 0;
            }
            g_em[g_em_n].sum = em_sum(img);
            g_em[g_em_n++].now = p0 + x, g_em_tint[w] = tint, done++;
            break;
        }
        if (x == EM_PALS) room++, m = sappend(b, m, sizeof b, " no palette room for "), m = sappend(b, m, sizeof b, TW[w].name);
    }
    m = sappend(b, m, sizeof b, " "), put_int(b, &m, done), m = sappend(b, m, sizeof b, " emblems bordered");
    if (room) m = sappend(b, m, sizeof b, " (those without room keep their solid colour)");
    if (S.pack_icons && (pk_new | pk_had | pk_none)) {
        m = sappend(b, m, sizeof b, "; texture pack: "), put_int(b, &m, pk_new), m = sappend(b, m, sizeof b, " bordered pictures written (shown from the next start), ");
        put_int(b, &m, pk_had), m = sappend(b, m, sizeof b, " there already, "), put_int(b, &m, pk_none), m = sappend(b, m, sizeof b, " without a pack picture (svg/png) of the plain emblem");
    }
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

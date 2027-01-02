/* Slim's Endgame (was Platinum Weapons, to 0.12.4): a native OpenRAC mod for Ratchet & Clank: Going Commando
 * (NTSC-U v1.01, NTSC-U v2.00 Greatest Hits, PAL).
 *
 *   - Platinum flag: one bit per weapon item, kept per save by its clock in the mod's data folder
 *     (NG++'s way; the book of saves below). A weapon is Platinum while it is owned, at its second
 *     version or later, and its bit is set. The Platinum Weapons Vendor on Todano sets the bits
 *     (vendor()).
 *   - Platinum look: weapon_look (interface 1.29) for the weapon's shots, blasts and effects, and
 *     moby_material (1.23) on its gun, bots and turrets, re-sent every tick so it is the last one set
 *     on each moby: Platinum wins over NG++'s colours. Platinum Weapons goes below NG++ in the Mods
 *     tab (loaded after it).
 *   - Platinum names: the name fields of a Platinum weapon's row (+0x08, +0x48) get "Platinum " in
 *     front of whatever the text chain gives (NG++'s tier name included), as guest_text (1.22); in
 *     the quick select the mod draws the name on two lines with the game's own scaled font call.
 *   - Each Platinum weapon's effect (the effects section), and per weapon two settings: its effects
 *     off, its visuals off.
 *   - Slim Cognito's weapon mods in raritanium (shop()), and the Platinum Bolt Slim Refund setting.
 *   - Raritanium x3 on Tabora (8) and Grelbin (19), and a slower, tougher Mining Vehicle.
 *
 * Sources: rac2-decomp, NG++'s discs.h for the per-disc globals, the level data read from each disc.
 */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* dladdr: the mod's folder */
#endif
#include <stddef.h>
#include <stdint.h>

#ifndef OPENRAC_MOD_TARGET_MINOR /* the build sets it from the manifest's "api" */
#define OPENRAC_MOD_TARGET_MINOR 16
#endif
#include "openrac/openrac_mod.h"
#include "openrac/games/rac2.h"
#include "../include/slims_endgame_api.h" /* 1.1.1: the service other mods use (api.h) */

#define SE_VERSION "1.1.2"
OPENRAC_MOD_DEFINE("rac2-slims-endgame", SE_VERSION)
#define VERSION_LINE "Slim's Endgame " SE_VERSION " loaded"
/* 0.0.94: the version as a number ((major x 100 + minor) x 100 + patch, never 0): the version a save's difficulty
 * was last asked in is kept in the book (tiers.h TASKED) */
static uint16_t se_ver(void) {
    const char* v = SE_VERSION;
    uint32_t n = 0, part = 0;
    for (;; v++) {
        if (*v >= '0' && *v <= '9') part = part * 10u + (uint32_t)(*v - '0');
        else { n = n * 100u + part, part = 0; if (*v != '.') break; }
    }
    return (uint16_t)(n ? n : 1);
}

/* --- interface 1.22-1.35 entries: each read only when the port's table has it (entry()); 0.0.91: their places
 * from the header (offsetof) instead of numbers written in --------------------------------------------------- */

typedef openrac_gaddr (*guest_text_fn)(openrac_mod*, const char*);
typedef int (*moby_material_fn)(openrac_mod*, openrac_gaddr, uint32_t, uint32_t);
typedef int (*material_class_fn)(openrac_mod*, int, uint32_t, uint32_t, uint32_t);
typedef int (*weapon_look_fn)(openrac_mod*, int32_t, uint32_t, uint32_t);
#define OFF_GUEST_TEXT (uint32_t)offsetof(openrac_api, guest_text)          /* 1.22 */
#define OFF_MOBY_MATERIAL (uint32_t)offsetof(openrac_api, moby_material)    /* 1.23 */
#define OFF_MOBY_MATERIAL_CLASS (uint32_t)offsetof(openrac_api, moby_material_class) /* 1.34 */
#define MODEL_MENU 2u /* OPENRAC_MODEL_MENU */
#define OFF_WEAPON_LOOK (uint32_t)offsetof(openrac_api, weapon_look)        /* 1.29 */
#define MATERIAL_NONE 0u
#define MATERIAL_PLATINUM 2u
#define MATERIAL_ENERGY_PURPLE (4u | 10u << 8) /* energy (1.25) at level 10: the Tesla Barrier's shield */
#define PURPLE 0x5010A0u
#define GOLD_RGB 0x00D9A122u /* the Gold Devastator's gold */
/* Gold and Carbonox weapons painted (OPENRAC_MOBY_MATERIAL_PAINT_AT(level), 1.34): each texel keeps its
 * brightness and shading and takes the colour, so the weapon's own colours are subdued as Platinum's
 * are (0.0.29, the user: the gold tint showed the colours under it). A low rim glow. Tint on an older port. */
#define MATERIAL_PAINT_RIM (5u | 3u << 8)
/* The 5 Gold weapons by item (RaC1's, as the vendor gives them for its save): Visibomb Gun, Tesla
 * Claw, Decoy Glove, Bomb Glove, Walloper. Their bits are the save's bits at their items, as the
 * Platinum weapons'. */
#define IS_GOLD(item) ((item) == 14 || (item) == 18 || (item) == 17 || (item) == 12 || (item) == 53)
#define LOOK_OF(item) ((item) == 45 ? MATERIAL_ENERGY_PURPLE : IS_GOLD(item) ? 1u /* tint: the Gold Bolts' gold */ : MATERIAL_PLATINUM)
#define RGB_OF(item) ((item) == 45 ? PURPLE : IS_GOLD(item) ? GOLD_RGB : NO_TINT)
#define NO_TINT 0xFFFFFFu

static void* entry(const openrac_api* api, uint32_t offset, uint32_t minor) {
    if (api->api_minor < minor || api->size < offset + sizeof(void*)) return 0;
    return *(void* const*)((const uint8_t*)api + offset);
}

/* --- each disc's addresses ------------------------------------------------------------------ */

typedef struct {
    const char* version;
    const char* name;
    uint32_t map;      /* s32 current level */
    uint32_t hero;     /* the hero; his vehicle's moby at +0x1830 */
    uint32_t table;    /* item rows, 0xE0 each */
    uint32_t slot;     /* u8 per item: its row */
    uint32_t owned;    /* u8 per item */
    uint32_t progress; /* the save block: raritanium at +4 */
    uint32_t mobys;    /* the moby table: first at +0, past the last at +8 */
    uint32_t vehicle[2]; /* the Mining Vehicle's max health floats, Tabora / Grelbin (level data) */
    uint32_t hud;        /* the HUD's elements (g_hud_elements), 0x90 each */
    uint32_t font[3];    /* GetEffectTextureDescriptor, text_measure_width_small, FontPrintScaled */
    uint32_t glyphs;     /* g_font_glyphs_small */
    uint32_t screen;     /* s32 width, height (g_screen_width) */
    uint32_t game_mode;  /* s32: 5 a vendor or shop open; the boot program's address (D_001A8BB0, NG++), read through R(): Oozla keeps its copy 0x40 further on */
    uint32_t vendor;     /* the vendor's state (g_vendorUi): mode +0x50, 1 Slim's weapon mods */
    uint32_t mods;       /* u8 per item: its weapon mods' bits (g_movie_seen_flags) */
    int32_t texts[3];    /* the mods' price line: its label, the unit, "you have" */
    int32_t mega_text;   /* the vendor's label under an upgrade entry ("Mega") */
    uint32_t pb_flags;   /* the Platinum Bolts collected: non-zero bytes of 28 x 4 */
    uint32_t pb_spent;   /* u8: the Platinum Bolts spent (g_game_flag_table +0x90) */
    uint32_t pad_press;  /* the buttons pressed this tick (g_pad_state +0x1C4) */
    uint32_t ammo;       /* s32 per item (g_item_ammo_counts) */
    uint32_t request;    /* request_begin_slot's copy in Todano's code (Armor Overhaul's level_addrs.h) */
    uint32_t notice;     /* TryClaimNotice's copy in Todano's code (functions.tsv, func_002B0C28) */
    int32_t prompt_text; /* the vendor's notice text (its Triangle prompt) */
    uint32_t exp;        /* s32 per item: its experience (g_weaponXp) */
    uint32_t clock;      /* u8[8]: the save's clock, stamped when it saves (NG++'s discs.h) */
} disc;

static const disc DISCS[3] = {
    {"ntsc", "NTSC-U disc (v1.01)", 0x1A79F0u, 0x189E20u, 0x239BA0u, 0x139568u, 0x1A7AF8u, 0x1A79F8u,
     0x1B1B5Cu, {0x1B19D0u, 0x1B19F0u}, 0x255330u, {0x27C878u, 0x27F178u, 0x27F640u}, 0x263B50u, 0x1A7340u, 0x1A8BB0u, 0x21F240u, 0x1A7A80u, {0x114E, 0x3262, 0x2F2D}, 0x325F, 0x19B278u, 0x139648u, 0x138344u, 0x139688u, 0x32F210u, 0x32A110u, 0x2799, 0x139868u, 0x1A7360u},
    {"ntsc2", "NTSC-U Greatest Hits disc (v2.00)", 0x1A79F8u, 0x189E20u, 0x239B20u, 0x139568u,
     0x1A7B00u, 0x1A7A00u, 0x1B1ADCu, {0x1B1980u, 0x1B1990u}, 0x2552B0u, {0x27CED8u, 0x27F7F8u, 0x27FCB0u}, 0x263B10u, 0x1A7340u, 0x1A8BB0u, 0x21F1C0u, 0x1A7A88u, {0x31DA, 0x30F8, 0x2DC3}, 0x30F5, 0x19B278u, 0x139648u, 0x138344u, 0x139688u, 0x3303C8u, 0x32B218u, 0x12EB, 0x139868u, 0x1A7360u},
    {"pal", "PAL disc (SCES_516.07)", 0x1A7A78u, 0x189EA0u, 0x239BA0u, 0x1395E8u, 0x1A7B80u,
     0x1A7A80u, 0x1B1B5Cu, {0x1B19F0u, 0x1B1A00u}, 0x255330u, {0x27CD60u, 0x27F660u, 0x27FB48u}, 0x2638D0u, 0x1A73C0u, 0x1A8C60u, 0x21F240u, 0x1A7B08u, {0x114E, 0x1B30, 0xE52}, 0x1B2D, 0x19B2F8u, 0x1396C8u, 0x1383C4u, 0x139708u, 0x3311B8u, 0x32C080u, 0x12EB, 0x1398E8u, 0x1A73E0u},
};

/* request_begin_slot and TryClaimNotice in each level's code, per disc (ntsc, ntsc2, pal; Model Swap
 * Framework's level_addrs.h, from rac2-decomp's functions.tsv); 0: none */
static const uint32_t LV_REQUEST[3][31] = {
    {0x32B2C8u, 0x320B40u, 0x330DB0u, 0x32C868u, 0x34E170u, 0x33EE70u, 0x36BB20u, 0x321358u, 0x3394B0u, 0x327758u, 0x340BD0u, 0x33DDB8u, 0x32F210u, 0x333D80u, 0x334218u, 0x342B80u, 0x323228u, 0x32E130u, 0x345E98u, 0x3280C0u, 0x340208u, 0, 0x32EBF0u, 0x333308u, 0x3240E8u, 0x339018u, 0x32A028u, 0, 0, 0, 0x32D1F8u},
    {0x32C5F0u, 0x321E10u, 0x332158u, 0x32DC90u, 0x34F440u, 0x3401A0u, 0x36CF48u, 0x322520u, 0x33A7E0u, 0x3289A8u, 0x341F00u, 0x33F080u, 0x3303C8u, 0x335120u, 0x3355C0u, 0x343EB8u, 0x324550u, 0x32F4D0u, 0x347198u, 0x3291C0u, 0x341528u, 0, 0x32FF18u, 0x334630u, 0x325408u, 0x33A348u, 0x32B3D0u, 0, 0, 0, 0x32E360u},
    {0x32D3B8u, 0x322A28u, 0x332FA0u, 0x32E9D0u, 0x350248u, 0x340E90u, 0x36DC70u, 0x323270u, 0x33B5E0u, 0x3297B0u, 0x342BF0u, 0x33FE28u, 0x3311B8u, 0x335E40u, 0x336308u, 0x344C70u, 0x325200u, 0x330268u, 0x347F00u, 0x329F00u, 0x342428u, 0, 0x330C18u, 0x335330u, 0x3260D8u, 0x33B038u, 0x32C1B8u, 0, 0, 0, 0x32F208u},
};
static const uint32_t LV_NOTICE[3][31] = {
    {0x3267B0u, 0x31C4A0u, 0x32B890u, 0x3273D8u, 0x348D78u, 0x33D040u, 0x366B18u, 0x31CEA8u, 0x335488u, 0x322FE0u, 0x33EDA0u, 0x338BB0u, 0x32A110u, 0x32F620u, 0x32E5E8u, 0x33E740u, 0x31ED78u, 0x328A60u, 0x340FF8u, 0x323C48u, 0x33BBD0u, 0, 0x32B160u, 0x32F878u, 0x3222B8u, 0x3371E8u, 0x325BE8u, 0, 0, 0, 0x32B0F8u},
    {0x327A28u, 0x31D6C0u, 0x32CB88u, 0x328750u, 0x349F98u, 0x33E2C0u, 0x367E90u, 0x31DFC0u, 0x336708u, 0x324180u, 0x340020u, 0x339DC8u, 0x32B218u, 0x330910u, 0x32F8E0u, 0x33F9C8u, 0x31FFF0u, 0x329D50u, 0x342248u, 0x324C98u, 0x33CE40u, 0, 0x32C3D8u, 0x330AF0u, 0x323528u, 0x338468u, 0x326EE0u, 0, 0, 0, 0x32C1B0u},
    {0x328868u, 0x31E350u, 0x32DA48u, 0x329508u, 0x34AE18u, 0x33F048u, 0x368C30u, 0x31ED88u, 0x337580u, 0x325000u, 0x340DA8u, 0x33ABE8u, 0x32C080u, 0x3316A8u, 0x3306A0u, 0x3407F8u, 0x320D18u, 0x32AB60u, 0x343028u, 0x325A50u, 0x33DDB8u, 0, 0x32D150u, 0x331868u, 0x324290u, 0x3391F0u, 0x327D40u, 0, 0, 0, 0x32D0F0u},
};

/* --- the weapons ---------------------------------------------------------------------------- */

/* The 16 Platinum weapons by item: Lancer, Gravity Bomb, Chopper, Seeker Gun, Pulse Rifle,
 * Miniturret Glove, Blitz Gun, Synthenoid, Lava Gun, Bouncer, Minirocket Tube, Plasma Coil,
 * Hoverbomb Gun, Spiderbot Glove, Sheepinator, Shield Charger. */
static const uint8_t ITEMS[16] = {30, 42, 22, 24, 23, 41, 26, 31, 29, 37, 27, 28, 25, 32, 16, 45};
static const uint8_t GOLD_ITEMS[5] = {14, 18, 17, 12, 53};
#define LOOKED(i) ((i) < 16 ? ITEMS[i] : GOLD_ITEMS[(i) - 16]) /* the 21 weapons with a look */

/* Each weapon's mobys (class, item): guns, shots, blasts, bots, turrets, the shield. */
static const uint16_t CLASSES[][2] = {
    {1490, 30}, {3077, 30}, {4927, 30},                                         /* Lancer (4927: 1.1.1, the Heavy Lancer of Siberius' and Snivelak's scene 1) */
    {3300, 42}, {3299, 42}, {2650, 42}, {3079, 42}, {3070, 42}, {3301, 42},     /* Gravity Bomb */
    {2169, 22}, {2806, 22},                                                     /* Chopper */
    {1486, 24}, {3310, 24}, {1497, 24}, {3329, 24},                                         /* Seeker Gun */
    {1483, 23}, {3076, 23},                                                     /* Pulse Rifle */
    {3162, 41}, {2661, 41}, {4966, 41}, {4967, 41},                             /* Miniturret */
    {1489, 26}, {2801, 26},                                                     /* Blitz Gun */
    {3250, 31}, {2818, 31},                                                     /* Synthenoid */
    {1481, 29}, {3161, 29}, {4406, 29},                                         /* Lava Gun */
    {3604, 37}, {3742, 37}, {3684, 37}, {3790, 37},                             /* Bouncer */
    {1487, 27}, {4100, 27}, {1498, 27},                                         /* Minirocket */
    {3146, 28}, {1482, 28},                                                     /* Plasma Coil */
    {2651, 25}, {3631, 25}, {1496, 25},                                         /* Hoverbomb */
    {2311, 32}, {3706, 32}, {2904, 32}, {3705, 32}, {3755, 32},                 /* Spiderbot */
    {2653, 16}, {3757, 16},                                                     /* Sheepinator */
    {2652, 45}, {4498, 45},                                                     /* Shield Charger */
    {163, 14}, {172, 14}, {177, 18}, {562, 17}, {203, 17}, {192, 12}, {180, 53}, /* the Gold weapons */
    {3784, 43}, {2663, 44}, {3800, 9}, {601, 9},                                /* Zodiac, RYNO II, Clank Zapper/Shocker */
};
#define CLASS_COUNT (sizeof CLASSES / sizeof CLASSES[0])

#define ROW_BYTES 0xE0u
#define ROW_VERSION 0x04u /* u8, from 0 */
#define ROW_LABEL 0x08u   /* s32 text id: menus, vendor, weapons screen */
#define ROW_NAME 0x48u    /* s16 text id: the weapon wheel */
#define ITEM_COUNT 56

/* --- state ---------------------------------------------------------------------------------- */

static const openrac_api* g_api;
static openrac_mod* g_mod;
static const disc* D;
static openrac_rac2_Text_ById g_text_original;
static openrac_rac2_Level_Load g_load_original;
static openrac_rac2_Moby_GetHitMessage g_get_hit_original;
static openrac_rac2_Item_Colors g_colors_original;
static guest_text_fn g_guest_text;
static moby_material_fn g_material;
static material_class_fn g_material_class; /* 1.34: the vendor's previews */
static weapon_look_fn g_weapon_look;

static struct { int rar, vehicle, refund, hud_edges, blitz_flash, zodiac_flash, hk22_flash, vaporizer_flash, nano_flash, nuke_flash; } S;
/* 1.1.1 (the user, 2 Jan): other mods' asks, filters and listeners (the service "rac2-slims-endgame/api": api.h and
 * include/slims_endgame_api.h). The features with no setting that another mod can stand down, by bit: */
enum { SED_ENEMY_HEALTH, SED_ENEMY_DAMAGE, SED_BOSS_HEALTH, SED_PROMPT, SED_XP_HARDCORE, SED_XP_CATCHUP, SED_XP_RUN_KILLS,
       SED_HEALTH_PAST_80, SED_CRYSTALS, SED_TIER_OUTLINES, SED_RARITANIUM_COUNTER, SED_GOLD_BOLT_LINES, SED_RUN_STATS,
       SED_SHOCKER_TURRET, SED_WRENCH_CATCHUP, SED_MAKTAR, SED_COUNT };
static uint32_t g_se_down; /* a bit a feature another mod has stood down */
#define SE_UP(f) (!(g_se_down >> (f) & 1u))
static int se_setting(const char* key);                           /* a setting, as stood down or not */
static int se_filtered(int what);                                 /* filters on that number */
static double se_filter(int what, uint32_t a, int32_t b, double v); /* its value through them */
static void se_event(int what, int32_t a, int32_t b);             /* told to the listeners */
static int32_t se_i32(double v);                                  /* a filter's answer as a whole number, held in range */
static int g_ice_dirty = 1; /* look again at item 29's name (NG++'s Ice Gun) */
static uint64_t g_fx_off, g_look_off; /* items whose Platinum effects / visuals the player turned off */

static uint64_t g_platinum;   /* the save's bits, by item */
static uint64_t g_effective;  /* Platinum now (owned, second version on, bit set) */
static uint64_t g_looked;     /* items weapon_look has platinum on */
static int g_level = -2;
static uint32_t g_vehicle_at; /* this level's vehicle health floats, 0 not found */

#define DRAWN_MAX 256
static uint32_t g_drawn[DRAWN_MAX][2]; /* moby, class: platinum sent last tick */
static int g_drawn_n;
#define CLEAR_MAX 64
static uint32_t g_clear[CLEAR_MAX][2]; /* moby, ticks left to send NONE */

/* --- memory --------------------------------------------------------------------------------- */

static int in_ram(uint32_t a) { return a >= 0x100000u && a < 0x2000000u; }
static uint8_t rd8(uint32_t a) { return *(volatile uint8_t*)(g_api->memory + a); }
static void wr8(uint32_t a, uint8_t v) { *(volatile uint8_t*)(g_api->memory + a) = v; }
static uint16_t rd16(uint32_t a) { return *(volatile uint16_t*)(g_api->memory + a); }
static void wr16(uint32_t a, uint16_t v) { *(volatile uint16_t*)(g_api->memory + a) = v; }
static uint32_t rd32(uint32_t a) { return *(volatile uint32_t*)(g_api->memory + a); }
static void wr32(uint32_t a, uint32_t v) { *(volatile uint32_t*)(g_api->memory + a) = v; }
static float rdf(uint32_t a) { return *(volatile float*)(g_api->memory + a); }
static void wrf(uint32_t a, float v) { *(volatile float*)(g_api->memory + a) = v; }
static uint32_t R(uint32_t a) { return g_api->relocate_data(a); }

static void log_(const char* a, const char* b) {
    char buf[400];
    int n = 0;
    while (*a && n < 340) buf[n++] = *a++;
    while (b && *b && n < 398) buf[n++] = *b++;
    buf[n] = 0;
    g_api->log(g_mod, OPENRAC_LOG_INFO, buf);
}

static void put_int_(char* buf, int cap, int* n, int v);
static void put_hex_(char* b, int cap, int* n, uint32_t v);
/* 1.0.1: number writers bounded by the buffer (b must be an array here: its size is the cap) */
#define put_int(b, n, v) put_int_((b), (int)sizeof(b), (n), (v))
#define put_hex(b, n, v) put_hex_((b), (int)sizeof(b), (n), (v))
/* --- the weapons' state --------------------------------------------------------------------- */

static uint32_t g_table, g_slot, g_owned; /* this level's item rows, slots, owned bytes */

static uint32_t row_of(int item) {
    return g_table + (uint32_t)rd8(g_slot + (uint32_t)item) * ROW_BYTES;
}

static int owns(int item) { return rd8(g_owned + (uint32_t)item) != 0; }

/* Platinum: owned at its second version on; Gold (the Gadgetron weapons): owned at any version, the
 * Mega upgrade after it ("Gold Mega Tesla Claw"). */
static int eligible(int item) { return owns(item) && (IS_GOLD(item) || rd8(row_of(item) + ROW_VERSION) >= 1); }

static uint64_t bit(int item) { return (uint64_t)1 << item; }

/* --- the book of saves ------------------------------------------------------------------------ *
 * NG++'s way (save_book.h): the Platinum bits kept per save in the mod's data folder
 * (platinum.bin), by the save's clock, the 8 bytes the game stamps when it saves, at an autosave and
 * as a loaded save's level starts. Nothing is written to the memory card or the save. A clock the
 * book has brings its bits back (a save loaded); a clock it has not keeps the bits only when the
 * save's data didn't change that tick (the same game saved), else none (a save never seen); zeros
 * (the title, a new game) clear them, kept aside for challenge mode's next game. The book is
 * written only when the clock moves, so a purchase is kept only once the game saves after it. */
#ifdef OPENRAC_FREESTANDING /* the local build without the C runtime's headers: ucrtbase's */
typedef struct FILE FILE;
FILE* fopen(const char*, const char*);
size_t fread(void*, size_t, size_t, FILE*);
size_t fwrite(const void*, size_t, size_t, FILE*);
int fclose(FILE*);
int fseek(FILE*, long, int);
#else
#include <stdio.h>
#endif
#define BOOK_MAX 64
static uint8_t g_book[BOOK_MAX][16]; /* clock, bits (little-endian) */
static int g_book_n;
static char g_book_path[512];
static uint8_t g_clock[8];
static uint8_t g_load_clock[8]; /* 0.0.62: the clock of the save as it was loaded (the game stamps a new one as its level starts) */
static int g_clock_seen, g_from_nothing = 1, g_carried;
static uint64_t g_carry_bits;
typedef struct {
    int32_t bolts, exp[ITEM_COUNT];
    uint8_t row[ITEM_COUNT];
} save_print;
static save_print g_print, g_carry_print;
static int g_print_seen;

/* A file of the mod's data folder for reading: Platinum Weapons' own (the mod's name to 0.12.4, its data
 * folder named by its id) when Slim's Endgame has none yet, so the Platinum, Gold and tier records carry
 * over. Written files are always Slim's Endgame's. */
/* `path` (in this mod's data folder) with this mod's id swapped for `id`: the same file in another
 * mod's data folder (Platinum Weapons', NG++'s). 0 when the path has no id. */
static int other_mods_path(const char* path, const char* id, char* out, int max) {
    static const char NEW_ID[] = "rac2-slims-endgame";
    int i, j, n = 0, at = -1;
    for (i = 0; path[i]; i++) {
        for (j = 0; NEW_ID[j] && path[i + j] == NEW_ID[j]; j++) {}
        if (!NEW_ID[j]) at = i;
    }
    if (at < 0) return 0;
    for (i = 0; i < at && n < max - 64; i++) out[n++] = path[i];
    for (j = 0; id[j] && n < max - 32; j++) out[n++] = id[j];
    for (i = at + (int)sizeof NEW_ID - 1; path[i] && n < max - 1; i++) out[n++] = path[i];
    out[n] = 0;
    return 1;
}
static FILE* open_carried(const char* path, const char* mode) {
    char old[560];
    FILE* f = fopen(path, mode);
    if (f || mode[0] != 'r' || !other_mods_path(path, "rac2-platinum-weapons", old, sizeof old)) return f;
    f = fopen(old, mode);
    if (f) log_("carried over from Platinum Weapons' data: ", old);
    return f;
}
/* 0.0.61: Platinum Weapons' book (its released 0.8.2's platinum.bin: the same 16-byte records) read
 * as well when this mod has its own: each save of it this book hasn't is added, while there is room. */
static void book_merge_pw(const char* path) {
    char old[560];
    uint8_t rec[16];
    FILE* f;
    int added = 0, i, k;
    if (!other_mods_path(path, "rac2-platinum-weapons", old, sizeof old) || !(f = fopen(old, "rb"))) return;
    while (g_book_n < BOOK_MAX && fread(rec, 16, 1, f) == 1) {
        for (i = 0; i < g_book_n; i++) {
            for (k = 0; k < 8 && g_book[i][k] == rec[k]; k++) {}
            if (k == 8) break;
        }
        if (i < g_book_n) continue;
        for (k = 0; k < 16; k++) g_book[g_book_n][k] = rec[k];
        g_book_n++, added++;
    }
    fclose(f);
    if (added) log_("Platinum Weapons' saves added to the book of saves", 0);
}
static void book_file(int write) {
    FILE* f;
    if (!g_book_path[0]) {
        const char *dir = g_api->data_dir ? g_api->data_dir(g_mod) : 0, *c = "/platinum.bin";
        int n = 0;
        if (!dir) return;
        while (*dir && n < 480) g_book_path[n++] = *dir++;
        while (*c) g_book_path[n++] = *c++;
        g_book_path[n] = 0;
    }
    f = fopen(g_book_path, write ? "wb" : "rb");
    if (!f && !write) { /* none of its own: Platinum Weapons' (open_carried) */
        if ((f = open_carried(g_book_path, "rb")) != 0) g_book_n = (int)fread(g_book, 16, BOOK_MAX, f), fclose(f);
        return;
    }
    if (!f) {
        if (write) log_("cannot write the book of saves", 0);
        return;
    }
    if (write) fwrite(g_book, 16, (size_t)g_book_n, f);
    else g_book_n = (int)fread(g_book, 16, BOOK_MAX, f);
    fclose(f);
    if (!write) book_merge_pw(g_book_path);
}

static void copy_bytes(void* to, const void* from, uint32_t n) {
    volatile uint8_t* t = (volatile uint8_t*)to;
    const uint8_t* f = (const uint8_t*)from;
    while (n--) *t++ = *f++;
}

static int book_find(const uint8_t* clock) {
    int i, k;
    for (i = g_book_n - 1; i >= 0; i--) {
        for (k = 0; k < 8 && g_book[i][k] == clock[k]; k++) {}
        if (k == 8) return i;
    }
    return -1;
}

static uint64_t book_bits(int i) {
    uint64_t b = 0;
    int k;
    for (k = 0; k < 8; k++) b |= (uint64_t)g_book[i][8 + k] << (8 * k);
    return b;
}

/* The bits in play kept under `clock`: none for a clock without a record and no bits; no write when
 * the record holds them already. */
static void book_keep(const uint8_t* clock) {
    int i = book_find(clock), k;
    if (i < 0 ? !g_platinum : book_bits(i) == g_platinum) return;
    if (i < 0) {
        if (g_book_n == BOOK_MAX) {
            for (k = 1; k < BOOK_MAX; k++) copy_bytes(g_book[k - 1], g_book[k], 16);
            g_book_n--;
        }
        i = g_book_n++;
    }
    for (k = 0; k < 8; k++) {
        g_book[i][k] = clock[k];
        g_book[i][8 + k] = (uint8_t)(g_platinum >> (8 * k));
    }
    book_file(1);
}

/* Slim's Endgame's difficulty (endgame.h, near the end): what the earlier parts call */
static void post_scaled(uint32_t victim, uint32_t request);
static void hit_divide(uint32_t moby, uint32_t hit);
static void xp_before(void);
static int enemy(uint32_t m);
static void posted_note(uint32_t victim, int item); /* 1.0.22: the Walloper's punch, for its kill's XP */
static void xp_after(uint32_t moby, int item);
static void rk_before(uint32_t moby); /* runkills.h: weapon XP by this run's kills */
static void rk_raise(int64_t* w);
static void rk_after(uint32_t moby);
static void endgame_pad(uint8_t* report, int size);
static int g_prompt_on;
static int refund_due(void);
static void refund_ask(void);
static openrac_gaddr endgame_text(void);
static int g_enemy_hit = -1; /* the tick Ratchet read a hit another moby sent */
static int g_arm, g_ctrl;    /* a save loaded or a new game: frames of play counted to 300 */
static int g_arm_load;       /* 0.0.94: armed by a save loaded (its clock not zero), not a new game (endgame.h) */
static int g_xp_grelbin, g_xp_slow, g_xp_arena, g_xp_mech, g_xp_barlow, g_xp_half; /* the XP settings (endgame.h) */
static int g_bronze_on, g_cobalt_on; /* the settings bronze_bolts, cobalt_bolts (bronze.h) */
static int bronze_percent(uint32_t moby);
static int g_bronze_percent;
static void take_damage(int32_t amount);
static int g_mk_nohit, g_mk_was_hit; /* 1.0.7: a no-hit Maktar challenge running, and a hit in it (maktar.h) */
static float crystal_taken(uint32_t m);
static float crystal_dealt(uint32_t m);
static uint32_t g_enemy_hit_by; /* the moby whose hit Ratchet read (crystals.h) */
static openrac_rac2_Hero_TakeDamage g_damage_original;
#include "tiers.h"
static openrac_rac2_Moby_NanotechBall_Update g_nano_original;
static void nano_update(uint32_t m); /* overhealth.h */
static void pool_damage(int32_t amount);

static void read_print(save_print* p) {
    uint32_t prog = R(D->progress), exp = R(D->exp), slot = R(D->slot);
    int i;
    p->bolts = (int32_t)rd32(prog);
    for (i = 0; i < ITEM_COUNT; i++) {
        p->exp[i] = (int32_t)rd32(exp + 4u * (uint32_t)i);
        p->row[i] = rd8(slot + (uint32_t)i);
    }
}

static int print_changes(const save_print* a, const save_print* b) {
    int i, n = a->bolts != b->bolts;
    for (i = 0; i < ITEM_COUNT; i++) n += a->exp[i] != b->exp[i] || a->row[i] != b->row[i];
    return n;
}

/* Platinum Bolt Slim Refund (setting): as a save is loaded (or the game saves), the Platinum Bolts
 * it spent are brought down to what its Platinum weapons cost, so those spent on Slim Cognito's
 * weapon mods come back (the mods stay; the mod sells them for raritanium). The game counts spent
 * Platinum Bolts in one byte (g_save_baseline_count), which the Platinum purchases add to as well. */
static int pb_cost(int item);
static void slim_refund_now(void) { /* the setting's refund, run now (its state in the launcher kept) */
    int i, platinum = 0;
    for (i = 0; i < 16; i++) if (g_platinum & bit(ITEMS[i])) platinum += pb_cost(ITEMS[i]);
    if (rd8(D->pb_spent) > platinum) wr8(D->pb_spent, (uint8_t)platinum);
}
static void slim_refund(void) { if (S.refund) slim_refund_now(); }

/* Each tick, at the title too (NG++'s SaveTiers::watch and clock_case_of). */
static void watch_clock(void) {
    uint8_t clock[8];
    uint32_t at = D->clock;
    save_print now;
    int k, zero = 1, i, changes, how = 2;
    for (k = 0; k < 8; k++) zero &= (clock[k] = rd8(at + (uint32_t)k)) == 0;
    read_print(&now);
    for (k = 0; k < 8 && g_clock_seen && clock[k] == g_clock[k]; k++) {}
    if (k < 8 || !g_clock_seen) {
        changes = g_print_seen ? print_changes(&g_print, &now) : ITEM_COUNT + 1;
        g_clock_seen = 1;
        for (k = 0; k < 8; k++) g_clock[k] = clock[k];
        if (zero) {
            /* the title or a new game: a save's bits kept aside for challenge mode's next game */
            if (!g_from_nothing) {
                g_carried = 1;
                g_carry_bits = g_platinum;
                copy_bytes(&g_carry_print, &now, sizeof now);
            }
            g_platinum = 0;
            g_from_nothing = 1;
            how = 0;
        } else if ((i = book_find(clock)) >= 0 || (tbook_read(), tbook_find(clock)) >= 0) {
            g_platinum = i >= 0 ? book_bits(i) : 0;
            how = 1;
        } else if (!g_from_nothing) {
            if (changes >= 2) g_platinum = 0, how = 4;
        } else if (g_carried && rd8(R(D->progress) + 0x12u) > 0 &&
                   print_changes(&g_carry_print, &now) < 2) {
            g_platinum = g_carry_bits;
            how = 3;
        } else {
            g_platinum = 0;
            how = 4;
        }
        tiers_clock(how, clock, zero);
        if (how != 2) g_arm = 1, g_ctrl = 0, g_arm_load = !zero; /* another game than the one saved: its 300 frames */
        if (!zero) {
            if (g_from_nothing) copy_bytes(g_load_clock, clock, 8);
            g_from_nothing = 0;
            g_carried = 0;
            book_keep(clock);
            slim_refund();
            g_ice_dirty = 1;
        }
    }
    copy_bytes(&g_print, &now, sizeof now);
    g_print_seen = 1;
}

static void update_effective(void) {
    uint64_t e = 0;
    int i;
    for (i = 0; i < 21; i++) {
        int item = LOOKED(i);
        if ((g_platinum & bit(item)) && eligible(item)) e |= bit(item);
    }
    g_effective = e;
}

/* --- the look ------------------------------------------------------------------------------- */

static int item_of_class(int oclass) {
    unsigned i;
    for (i = 0; i < CLASS_COUNT; i++)
        if (CLASSES[i][0] == oclass) return CLASSES[i][1];
    return -1;
}

static int g_pv; /* the vendor is the Platinum one: 1 asked, 2 open (below) */
static int for_platinum(int item);

/* A class the Platinum vendor's list previews (its entries' +0x08). */
static int preview_class(int oclass) {
    uint32_t v = R(D->vendor);
    int i, count = (int32_t)rd32(v + 0x740);
    for (i = 0; i < count && i < 64; i++)
        if ((int32_t)rd32(v + 0x140u + 0x18u * (uint32_t)i + 8) == oclass) return 1;
    return 0;
}

/* The vendor's preview models are its own objects (g_vendor_menu_state +0x2C, their count +0x34,
 * 0x100 bytes each, class +0xAA), outside the level's list, so moby_material can't reach them. With
 * interface 1.34, moby_material_class in the menus' scope (OPENRAC_MODEL_MENU) draws a class's
 * menu pictures with a material: while the Platinum vendor is open, each class it previews is drawn
 * platinum (the Tesla Barrier purple) in the menus only, and taken off once it has closed. In a
 * normal weapon vendor (mode 0) only a weapon already owned as Platinum (its Mega and tier
 * upgrades, its ammo). Called from the text hook (the Platinum vendor) and vendor() (the others). */
static int vendor_item(void);
static uint32_t look_of(int item);
static uint32_t rgb_of(int item);
#define PREVIEW_MAX 16
static int32_t g_preview[PREVIEW_MAX]; /* classes given the look */
static int g_preview_n;
static void preview_looks(void) {
    uint32_t v = R(D->vendor), objects = rd32(v + 0x2C), m;
    int count = (int32_t)rd32(v + 0x34), i, j, item = vendor_item();
    if (!g_material_class || !in_ram(objects) || count <= 0 || count > 8) return;
    if (item < 0 || item >= ITEM_COUNT || (g_look_off & bit(item))) return;
    if (g_pv != 2 && !(g_effective & bit(item))) return; /* a normal vendor: only a weapon owned as Platinum */
    for (i = 0; i < count; i++) {
        int32_t c;
        m = objects + 0x100u * (uint32_t)i;
        c = rd16(m + 0xAA);
        if (!preview_class(c)) continue;
        for (j = 0; j < g_preview_n && g_preview[j] != c; j++) {}
        if (j < g_preview_n || g_preview_n == PREVIEW_MAX) continue;
        if (g_material_class(g_mod, c, MODEL_MENU, look_of(item), rgb_of(item)) == OPENRAC_HOOK_OK)
            g_preview[g_preview_n++] = c;
    }
}

static uint32_t look_of(int item) {
    int paint = g_api->api_minor >= 34;
    if (obsidian(item)) return paint ? MATERIAL_PAINT_RIM : 1u;
    return IS_GOLD(item) && paint ? MATERIAL_PAINT_RIM : LOOK_OF(item);
}
static uint32_t rgb_of(int item) { return obsidian(item) ? (g_api->api_minor >= 34 ? CARBONOX_PAINT : OBSIDIAN_RGB) : RGB_OF(item); }
static int looked24(int i) { static const int EXTRA[3] = {43, 44, 9}; return i < 21 ? LOOKED(i) : EXTRA[i - 21]; }
static void looks(void) {
    uint64_t on = g_effective & ~g_look_off;
    {
        int w;
        for (w = 0; w < TIER_WEAPONS; w++) if (obsidian(TW[w].item)) on |= bit(TW[w].item);
    }
    uint32_t drawn[DRAWN_MAX][2];
    int n = 0, i, held = (int32_t)rd32(D->hero + 0x1248u); /* the item in hand */
    /* The shots' look (weapon_look) only while a Platinum weapon is in hand: the port also gives it to
     * the hand's moby, which the wrench takes over when Ratchet swaps to it. */
    uint64_t shots = (held > 0 && held < ITEM_COUNT && (on & bit(held))) ? on : 0;
    if (g_weapon_look) {
        for (i = 0; i < 24; i++) {
            int item = looked24(i);
            if (shots & bit(item))
                g_weapon_look(g_mod, item, look_of(item), rgb_of(item));
            else if (g_looked & bit(item))
                g_weapon_look(g_mod, item, MATERIAL_NONE, NO_TINT);
        }
        g_looked = shots;
    }
    if ((int32_t)rd32(R(D->game_mode)) != 5 && g_material_class) /* the vendor closed: its previews' classes as they were */
        for (; g_preview_n > 0; g_preview_n--) g_material_class(g_mod, g_preview[g_preview_n - 1], MODEL_MENU, MATERIAL_NONE, NO_TINT);
    if (!g_material) return;

    if (on || g_pv == 2) {
        uint32_t table = R(D->mobys);
        uint32_t first = rd32(table), end = rd32(table + 8), m;
        if (in_ram(first) && end > first && (end - first) / 0x100u <= 8192u && in_ram(end)) {
            for (m = first; m + 0x100u <= end && n < DRAWN_MAX; m += 0x100u) {
                int oclass, item;
                oclass = rd16(m + 0xAA);
                if (rd8(m + 0x20) >= 0x80 && !(g_pv == 2 && preview_class(oclass))) continue;
                item = item_of_class(oclass);
                if (g_pv == 2 && preview_class(oclass)) item = -2; /* the vendor's preview */
                else if (item < 0 || !(on & bit(item))) continue;
                if (g_material(g_mod, m, item >= 0 ? look_of(item) : MATERIAL_PLATINUM, item >= 0 ? rgb_of(item) : NO_TINT) == OPENRAC_HOOK_OK) {
                    drawn[n][0] = m;
                    drawn[n][1] = (uint32_t)oclass;
                    n++;
                }
            }
        }
    }
    /* Mobys drawn last tick and not now: the weapon is no longer Platinum, or the slot now holds
     * another class (the hand's moby becomes the wrench or a gadget, whatever its state byte says).
     * The look is taken off at once and again for half a second after. */
    for (i = 0; i < g_drawn_n; i++) {
        int j, kept = 0;
        uint32_t m = g_drawn[i][0];
        for (j = 0; j < n && !kept; j++) kept = drawn[j][0] == m;
        if (!kept) {
            for (j = 0; j < CLEAR_MAX && g_clear[j][1]; j++) {}
            if (j < CLEAR_MAX) {
                g_clear[j][0] = m;
                g_clear[j][1] = 30;
            }
        }
    }
    for (i = 0; i < CLEAR_MAX; i++) {
        int j, kept = 0;
        if (!g_clear[i][1]) continue;
        for (j = 0; j < n && !kept; j++) kept = drawn[j][0] == g_clear[i][0];
        if (kept) g_clear[i][1] = 0;
        else {
            g_material(g_mod, g_clear[i][0], MATERIAL_NONE, NO_TINT);
            g_clear[i][1]--;
        }
    }
    for (i = 0; i < n; i++) {
        g_drawn[i][0] = drawn[i][0];
        g_drawn[i][1] = drawn[i][1];
    }
    g_drawn_n = n;
}

/* --- names ---------------------------------------------------------------------------------- */

/* The item whose current row names text `id` (its label +0x08, or its quick-select name +0x48 when
 * `wheel`), if that weapon is Platinum and no other owned weapon's row has the same text; else -1. */
static int platinum_name(int32_t id, int* wheel) {
    int item, found = -1;
    for (item = 1; item < ITEM_COUNT; item++) {
        uint32_t row;
        int label, name;
        if (!owns(item)) continue;
        row = row_of(item);
        label = (int32_t)rd32(row + ROW_LABEL) == id;
        name = (int16_t)rd16(row + ROW_NAME) == id;
        if (!label && !name) continue;
        if (!(g_effective & bit(item)) && !tiered(item)) return -1;
        found = item;
        *wheel = name;
    }
    return found;
}

/* The quick select (weapon_wheel_draw, func_0028C6D0): its HUD element is slot 3 of the HUD's table
 * (0x90 each; hud_set_slot_contents(0x23, ...) puts the draw at +0x38); x, y +0x50, +0x54, w, h,
 * flags +0x58-+0x60, fades +0x70, +0x71 (8 is full). It prints the name in two lines split at the
 * first space, centred at x + 105: lines at y + 75 / + 91 with an ammo count, y + 85 / + 101
 * without; one line at y + 75, or y + 100. For a Platinum weapon the mod gives it an empty name and
 * draws its own with OpenRAC's HUD text: a new line after the second word, 20% smaller, centred
 * where the game's lines are. */
#define WHEEL_SCALE 0.8f
static int sappend(char* b, int n, int max, const char* s);

typedef uint64_t (*texture_fn)(int32_t);
typedef int32_t (*measure_fn)(uint32_t, int32_t);
typedef void (*print_scaled_fn)(float, float, uint64_t, uint32_t, int32_t, float, uint64_t, uint32_t);

/* The small font's glyph table: the disc's address (raw: the level's copy), else through R(), else
 * OpenRAC's own name for it (save_marks.c: 0x263EF0 v1.01), the one whose ' ' advances 5 and whose 'A'
 * is the cell at 0, 0 advancing 14 (0.0.28: the vendor's cost line found none at the first). */
static uint32_t font_glyphs(void) {
    uint32_t c[4];
    int k;
    c[0] = D->glyphs, c[1] = R(D->glyphs), c[2] = D->glyphs + (0x263EF0u - 0x263B50u), c[3] = R(c[2]);
    for (k = 0; k < 4; k++)
        if (in_ram(c[k]) && rd8(c[k] + 0x20u * 4u + 3u) == 5 && rd32(c[k] + 0x41u * 4u) == 0x0E000000u) return c[k];
    return 0;
}
/* 0.0.91: the quick select's element is the one the game is drawing: Hud_QuickSelect_Draw (rac2.hud.quick_select.draw,
 * weapon_wheel_draw(menu), the SDK's hook points of 1.42.5) hands it over, and the text lookups for its name come inside
 * that draw. 0.0.48-0.0.90 found it by the address of each level's copy of weapon_wheel_draw (3 x 31 addresses) at its
 * +0x38, looked for in three places. */
static uint32_t g_qs_panel;
static openrac_rac2_Hud_QuickSelect_Draw g_qs_draw_original;
static int32_t qs_draw(uint32_t panel) {
    uint32_t was = g_qs_panel;
    int32_t r;
    g_qs_panel = panel;
    r = g_qs_draw_original(panel);
    g_qs_panel = was;
    return r;
}
static uint32_t wheel_element(void) { return in_ram(g_qs_panel) ? g_qs_panel : 0; }

/* Draws "Platinum Mega Meteor Gun" (game address `name`) in the quick select element `e`: a new line
 * after the second word, 20% smaller, each line centred where the game's would be. Called from the
 * text hook while the quick select draws (as Armor Overhaul's arena prompt), with the game's own
 * FontPrintScaled (func_0027F640: x, y, colour, text, length, scale, the font's texture, its glyphs),
 * the small font's texture (GetEffectTextureDescriptor(1)) and glyphs (g_font_glyphs_small). */
static int wheel_draw(uint32_t e, uint32_t name, int ammo) {
    texture_fn texture = (texture_fn)g_api->function_at(D->font[0]);
    measure_fn measure = (measure_fn)g_api->function_at(D->font[1]);
    print_scaled_fn print = (print_scaled_fn)g_api->function_at(D->font[2]);
    int x, y, w, h, flags, i, n = 0, len[4] = {0, 0, 0, 0};
    uint32_t start[4] = {0, 0, 0, 0};
    float fade, sel, mid, step = 16.0f * WHEEL_SCALE;
    uint64_t colour, font;
    uint32_t glyphs = font_glyphs(); /* the small font's table */
    if (!texture || !measure || !print || !glyphs) return 0;
    /* the lines (the user, 13 Dec): the first word ("Platinum", "Gold", "Carbonox"), then the version
     * words after it (Mega, Ultra, NG++'s tiers; "Carbonox II" keeps its numeral), then the rest:
     * "Platinum" / "Ultra" / "Heavy Lancer", "Platinum" / "Tetrabomb Gun" */
    {
        static const char* const PREFIXES[] = {"Mega", "Ultra", "Alpha", "Beta", "Gamma", "Delta",
                                               "Epsilon", "Zeta", "Eta", "Omega", "Hyper", "Seraph", "Quantum",
                                               "Experimental", "Carbonox", "II", "III", "IV", "X"};
        uint32_t p = name, end, word0 = 0, word1 = 0;
        int k, idx = 0;
        for (;;) {
            int wl = 0, match = 0;
            while (rd8(p) == ' ') p++;
            for (end = p; rd8(end) && rd8(end) != ' '; end++) wl++;
            if (!wl) break;
            for (k = 0; k < (int)(sizeof PREFIXES / sizeof PREFIXES[0]) && !match; k++) {
                const char* q = PREFIXES[k];
                int j = 0;
                while (q[j] && j < wl && rd8(p + (uint32_t)j) == (uint8_t)q[j]) j++;
                match = !q[j] && j == wl;
            }
            if (idx == 0) word0 = end; /* the first word's end */
            else if (!match) break;
            /* "Carbonox II": the numeral (II, III, IV, X) stays on the first line */
            if (idx == 1 && wl <= 3 && (rd8(p) == 'I' || rd8(p) == 'X')) word0 = end;
            else if (idx >= 1) word1 = end;
            idx++;
            p = end;
        }
        start[0] = name, len[0] = (int)(word0 - name), n = 1;
        if (word1 > word0) {
            uint32_t q = word0;
            while (rd8(q) == ' ') q++;
            start[n] = q, len[n] = (int)(word1 - q), n++;
        }
        {
            uint32_t q = word1 > word0 ? word1 : word0;
            while (rd8(q) == ' ') q++;
            start[n] = q;
            for (len[n] = 0; rd8(q + (uint32_t)len[n]); len[n]++) {}
            /* 1.0.3 (the user, for Jordo24's cut-off "Bl"): "Black Sheepinator" on two lines once prefixed */
            if (len[n] > 6 && rd8(q) == 'B' && rd8(q + 1) == 'l' && rd8(q + 2) == 'a' && rd8(q + 3) == 'c' &&
                rd8(q + 4) == 'k' && rd8(q + 5) == ' ' && rd8(q + 6) == 'S') {
                start[n + 1] = q + 6, len[n + 1] = len[n] - 6, len[n] = 5, n++;
            }
            if (len[n]) n++;
        }
    }
    x = (int32_t)rd32(e + 0x50);
    y = (int32_t)rd32(e + 0x54);
    w = (int32_t)rd32(e + 0x58);
    h = (int32_t)rd32(e + 0x5C);
    flags = (int32_t)rd32(e + 0x60);
    if (!(flags & 1) && !(flags & 2)) y -= h >> 1;
    if (!(flags & 4)) x -= (flags & 8) ? w : w >> 1;
    fade = rd8(e + 0x70) / 8.0f;
    sel = rd8(e + 0x71) / 8.0f;
    if (fade > 1.0f) fade = 1.0f;
    if (sel > 1.0f) sel = 1.0f;
    colour = ((uint64_t)(uint32_t)(int)(128.0f * fade * sel) << 24) | 0xF0F0F0u;
    /* the middle of the game's two lines (y + 75 / + 85 at the top, 16 each), the lines around it */
    mid = (float)(y + (ammo ? 75 : 85)) + 16.0f;
    font = texture(1);
    for (i = 0; i < n; i++) {
        float width = (float)measure(start[i], len[i]) * WHEEL_SCALE;
        float lx = (float)(x + 105) - width * 0.5f;
        float ly = mid - step * (float)n * 0.5f + step * (float)i;
        print(lx, ly, colour, start[i], len[i], WHEEL_SCALE, font, glyphs);
    }
    return 1;
}

/* --- the Platinum Weapons Vendors (Todano, Grelbin) -------------------------------------------- *
 * At either Platinum vendor (pvs_near, below), Triangle opens
 * the game's weapon vendor (request_begin_slot(5, 1, 0, 0, 0), as its own Square) with the mod's list:
 * each of the 16 weapons owned at its second version on and not Platinum yet, as an upgrade entry
 * (Vendor_BuildList, not passed on), then each Platinum weapon's ammo (the game's own ammo entry,
 * price and purchase). An upgrade's price (Vendor_Price) is 100,000 bolts + 2 Platinum Bolts, or
 * 150,000 + 3 for the stronger eight, at any version or tier: when they aren't there the price is
 * out of reach, so the game refuses. The purchase (Item_Upgrade, after the
 * game took the bolts) sets the Platinum bit and spends the Platinum Bolts. Triangle at the vendor is
 * kept from the game (it would open the quick select). Todano's sells the 2-Platinum-Bolt weapons only
 * (g_pv_all 0), Grelbin's all 16. */
static int g_pv_near; /* Ratchet at a Platinum vendor (Triangle kept from the game there) */
static int g_pv_all; /* the vendor at hand sells all 16 (Grelbin's), else not the stronger eight */
static int g_pv_kind; /* the vendor at hand: 0 Todano's, 1 Grelbin's, 2 the Carbonox vendor (Yeedil) */
/* 0.0.64 (the user, 17 Dec): the Carbonox vendor stands in every playthrough; it sells from Challenge Mode 3
 * (CARBONOX_CM) to a player with a weapon at Experimental, and till then says so (carbonox_testers) */
static int pvs_near(void);
static void* pvs_fn(int which);
#define TRIANGLE 0x10u /* report[1]: bit 12 */
static int g_pv_wait;
static int g_in_room;
static int g_tri_down, g_tri_was;
static openrac_rac2_Vendor_BuildList g_build_original;
static openrac_rac2_Vendor_Price g_price_original;
static openrac_rac2_Item_Upgrade g_upgrade_original;
typedef int (*request_fn)(int, int, int, int, int);

static int strong(int item) {
    return item == 42 || item == 41 || item == 31 || item == 45 || item == 28 || item == 37 || item == 25 ||
           item == 29;
}
static int pb_cost(int item) { return strong(item) ? 3 : 2; }
/* 100,000, or 150,000 for the stronger eight (Grelbin only), at any version or tier. */
static int32_t bolt_price(int item) { return strong(item) ? 150000 : 100000; }
static int pb_available(void) {
    int i, n = 0;
    for (i = 0; i < 28 * 4; i++) n += rd8(D->pb_flags + (uint32_t)i) != 0;
    n -= rd8(D->pb_spent);
    return n < 0 ? 0 : (n > 40 ? 40 : n);
}
static int g_cbx_close; /* ticks left pressing Triangle to close the Carbonox vendor (the run's last bought) */
static int for_carbonox(int item) { return g_pv_kind == 2 && tier_for_sale(item, 1) == 5; }
static int g_tier_from = -1; /* a weapon vendor's list: its tier entries from here (the mod's), -1 none */
static int32_t g_tier_ammo[ITEM_COUNT];
static int for_platinum(int item) {
    if (g_pv_kind == 2) return 0;
    return item > 0 && item < ITEM_COUNT && !(g_platinum & bit(item)) && eligible(item) && (g_pv_all || !strong(item)) &&
           (strong(item) || item == 30 || item == 22 || item == 24 || item == 23 || item == 26 || item == 27 ||
            item == 32 || item == 16);
}
static int vendor_item(void) {
    uint32_t v = R(D->vendor);
    int cursor = (int32_t)rd32(v + 0x80), count = (int32_t)rd32(v + 0x740);
    if (cursor < 0 || cursor >= count) return -1;
    return (int32_t)rd32(v + 0x140u + 0x18u * (uint32_t)cursor);
}

static int vendor_kind(void) { /* the entry under the cursor: 1 ammo, 0 an upgrade */
    uint32_t v = R(D->vendor);
    int cursor = (int32_t)rd32(v + 0x80), count = (int32_t)rd32(v + 0x740);
    if (cursor < 0 || cursor >= count) return -1;
    return (int32_t)rd32(v + 0x144u + 0x18u * (uint32_t)cursor);
}
/* A Platinum weapon whose ammo the vendor sells (the game's own ammo entry and price). */
static int for_ammo(int item) {
    uint32_t row = row_of(item);
    if (g_pv_kind == 2) return 0;
    return (g_platinum & bit(item)) && eligible(item) && (g_pv_all || !strong(item)) && in_ram(row) &&
           rd16(row + 0x88) > 0; /* its ammo price, as the game's test */
}
/* 0.0.64: a Carbonox customer: Challenge Mode 3 on, with a weapon at Experimental */
static int carbonox_testers(void) {
    int i;
    if (cycle() < CARBONOX_CM) return 0;
    for (i = 0; i < TIER_WEAPONS; i++) if (tiered(TW[i].item) && g_tier[TW[i].item] == 4) return 1;
    return 0;
}
/* 0.0.73: the Carbonox Starship Power Core (space.h), at the Carbonox vendor once every Mega space weapon is
 * Experimental: an entry of the Mini-Nuke's (owned from the start: the vendor's picture and model), named as the
 * Power Core, after the Carbonox ones (g_pc_at) */
#define PC_ITEM 42
#define PC_PRICE 10000000
static int g_pc_at = -1;
static int for_power_core(void) {
    int w;
    if (g_pv_kind != 2 || g_power_core) return 0;
    for (w = 0; w < SW_N; w++) if (g_sw_tier[w] < 6) return 0;
    return 1;
}
static int vendor_has_any(void) {
    int i, any = for_power_core();
    for (i = 0; i < 16; i++) any |= for_platinum(ITEMS[i]) || for_ammo(ITEMS[i]);
    for (i = 0; i < TIER_WEAPONS; i++) any |= for_carbonox(TW[i].item);
    return any;
}
/* The list (shop_build_vendor_weapon_list's entries, 0x18 each: item, kind, class, price text,
 * marked, upgrade): each weapon to make Platinum, then each Platinum weapon's ammo. */
static void build_list(int32_t hide_unowned) {
    uint32_t v, e;
    int i, n = 0, pass;
    v = R(D->vendor);
    if (!g_pv) { /* a weapon vendor: the game's list, then Hyper and Quantum for those ready */
        g_build_original(hide_unowned);
        g_tier_from = -1;
        if (rd32(v + 0x50) != 0) return; /* not the weapon half */
        n = (int32_t)rd32(v + 0x740);
        if (n < 0 || n > 60) return;
        g_tier_from = n;
        for (i = 0; i < TIER_WEAPONS && n < 64; i++) {
            int item = TW[i].item;
            if (!tier_for_sale(item, 0)) continue;
            /* Barlow's Gadgetron vendor (the user, 13 Dec): only the RYNO II and the five Gadgetron weapons */
            if (g_level == 4 && item != 44 && item != 18 && item != 12 && item != 17 && item != 53 && item != 14) continue;
            e = v + 0x140u + 0x18u * (uint32_t)n++;
            wr32(e + 0x00, (uint32_t)item), wr32(e + 0x04, 0), wr32(e + 0x08, rd32(row_of(item) + 0x14));
            wr32(e + 0x0C, 0xCDBu), wr32(e + 0x10, 0), wr32(e + 0x14, 1);
        }
        wr32(v + 0x740, (uint32_t)n);
        return;
    }
    if (g_pv_kind == 2) { /* the Carbonox vendor: Carbonox for weapons at Experimental */
        if (g_cbx_close) return; /* the run's last bought: the list as it was till the vendor closes */
        for (i = 0; i < TIER_WEAPONS && n < 64; i++) {
            int item = TW[i].item;
            if (!for_carbonox(item)) continue;
            e = v + 0x140u + 0x18u * (uint32_t)n++;
            wr32(e + 0x00, (uint32_t)item), wr32(e + 0x04, 0), wr32(e + 0x08, rd32(row_of(item) + 0x14));
            wr32(e + 0x0C, 0xCDBu), wr32(e + 0x10, 0), wr32(e + 0x14, 1);
        }
        g_pc_at = -1;
        if (for_power_core() && n < 64) { /* 0.0.73 */
            e = v + 0x140u + 0x18u * (uint32_t)(g_pc_at = n++);
            wr32(e + 0x00, PC_ITEM), wr32(e + 0x04, 0), wr32(e + 0x08, rd32(row_of(PC_ITEM) + 0x14));
            wr32(e + 0x0C, 0xCDBu), wr32(e + 0x10, 0), wr32(e + 0x14, 1);
        }
        wr32(v + 0x740, (uint32_t)n);
        return;
    }
    for (pass = 0; pass < 2; pass++)
        for (i = 0; i < 16 && n < 64; i++) {
            int item = ITEMS[i];
            if (pass ? !for_ammo(item) : !for_platinum(item)) continue;
            e = v + 0x140u + 0x18u * (uint32_t)n++;
            wr32(e + 0x00, (uint32_t)item);
            wr32(e + 0x04, (uint32_t)pass);            /* 0 an upgrade, 1 ammo */
            wr32(e + 0x08, rd32(row_of(item) + 0x14)); /* the preview model */
            wr32(e + 0x0C, 0xCDBu);                    /* the price's text, as the game's entries */
            wr32(e + 0x10, 0);
            wr32(e + 0x14, pass ? 0u : 1u);
        }
    wr32(v + 0x740, (uint32_t)n);
}

static int pc_entry(void) { /* 0.0.73: the cursor on the Power Core's entry */
    return g_pv && g_pv_kind == 2 && g_pc_at >= 0 && (int32_t)rd32(R(D->vendor) + 0x80) == g_pc_at && vendor_item() == PC_ITEM &&
           vendor_kind() == 0 && for_power_core();
}
static int tier_entry(void) { /* the cursor on a tier entry: the tier it sells, else 0 */
    uint32_t v = R(D->vendor);
    int cursor = (int32_t)rd32(v + 0x80), item = vendor_item();
    if (vendor_kind() != 0 || pc_entry()) return 0;
    if (g_pv) return g_pv_kind == 2 && for_carbonox(item) ? 5 : 0;
    return g_tier_from >= 0 && cursor >= g_tier_from ? tier_for_sale(item, 0) : 0;
}
/* Hardcore's prices (the user, 13 Dec): item, the weapon's, its Mega's (0 the game's own) */
static const int32_t HC_PRICE[][3] = {
    {12, 0, 75000}, {53, 0, 75000}, {17, 0, 75000}, {18, 0, 200000}, {14, 0, 300000}, {30, 0, 500000},
    {42, 0, 2000000}, {22, 7500, 300000}, {26, 17500, 500000}, {24, 10000, 500000}, {23, 25000, 500000},
    {41, 30000, 650000}, {31, 70000, 650000}, {29, 50000, 1000000}, {37, 150000, 1000000},
    {27, 200000, 850000}, {32, 30000, 500000}, {28, 200000, 1000000}, {25, 200000, 2500000},
    {45, 150000, 500000}, {44, 1500000, 0}, {43, 2000000, 0}, {9, 1500000, 0}};
static int32_t hc_price(int32_t game) { /* a weapon vendor's weapon or Mega in Hardcore */
    int item = vendor_item(), i;
    if (g_mode != 2 || vendor_kind() != 0 || item < 0 || item >= ITEM_COUNT) return game;
    for (i = 0; i < (int)(sizeof HC_PRICE / sizeof HC_PRICE[0]); i++)
        if (HC_PRICE[i][0] == item) {
            int32_t v = HC_PRICE[i][owns(item) ? 2 : 1];
            return v ? v : game;
        }
    return game;
}
static int32_t vendor_price_se(void) {
    int item, t = tier_entry(), hc = g_mode == 2;
    if (t) { /* Hardcore: Hyper and on +25%, Carbonox +2,500,000 */
        int32_t c = tier_cost(vendor_item(), t);
        /* rounded down to 25,000 (the user, 13 Dec: 562,500 -> 550,000) */
        if (!hc) return c;
        c = t == 5 ? c + 2500000 : c / 4 * 5;
        return c >= 25000 ? c / 25000 * 25000 : c; /* 0.0.63: under 25,000 as it is (the Clank Shocker's 1,250 was 0) */
    }
    if (!g_pv) return hc_price(g_price_original());
    if (pc_entry()) return hc ? PC_PRICE + 2500000 : PC_PRICE; /* 0.0.73 (the user: Hardcore +2,500,000, as Carbonox) */
    if (g_pv_kind == 2) return 999999999; /* nothing else is sold there */
    item = vendor_item();
    if (vendor_kind() != 0 || !for_platinum(item)) return g_price_original();
    if (pb_available() < pb_cost(item)) return 999999999; /* out of reach: the game refuses */
    return hc ? bolt_price(item) / 4 * 5 : bolt_price(item);
}
/* 1.1.1: the price through other mods' filters (api.h) */
static int32_t vendor_price(void) {
    int32_t p = vendor_price_se();
    return se_filtered(SE_FILTER_PRICE) ? se_i32(se_filter(SE_FILTER_PRICE, (uint32_t)vendor_item(), g_price_original(), (double)p)) : p;
}

static int32_t g_ammo_before[ITEM_COUNT];

static int32_t item_upgrade(int32_t id) {
    int t = id == vendor_item() ? tier_entry() : 0;
    if (id == PC_ITEM && pc_entry()) { /* 0.0.73: the Power Core bought; the Mini-Nuke as it was */
        wr32(D->ammo + 4u * (uint32_t)id, (uint32_t)g_tier_ammo[id]);
        g_power_core = 1;
        log_("the Carbonox Starship Power Core bought: space combat as the base game's from now on", 0);
        if (!vendor_has_any()) g_cbx_close = 180; /* nothing left: the vendor closed, as after a run's last Carbonox */
        return 1;
    }
    if (t) { /* a tier bought: the mod's, no version or damage of the game's changes; its experience from 0 */
        wr32(D->ammo + 4u * (uint32_t)id, (uint32_t)g_tier_ammo[id]);
        g_tier[id] = (uint8_t)t;
        wr32(R(D->exp) + 4u * (uint32_t)id, 0);
        se_event(SE_EVENT_TIER, id, t);
        if (t == 5 && ++g_cbx_n >= CARBONOX_RUN && !for_power_core()) g_cbx_close = 180; /* the run's last: the vendor closed (0.0.73: unless the Power Core is still sold) */
        return 1;
    }
    if (!g_pv || id != vendor_item() || vendor_kind() != 0 || !for_platinum(id) || pb_available() < pb_cost(id))
        return g_pv ? 0 : g_upgrade_original(id);
    /* The vendor's upgrade purchase set the ammo to the next version's capacity before this call:
     * the ammo as it was (Platinum changes no version, ammo or damage). */
    wr32(D->ammo + 4u * (uint32_t)id, (uint32_t)g_ammo_before[id]);
    *(volatile uint8_t*)(g_api->memory + D->pb_spent) = (uint8_t)(rd8(D->pb_spent) + pb_cost(id));
    g_platinum |= bit(id); /* kept in the book when the game next saves (its clock moves) */
    se_event(SE_EVENT_PLATINUM, id, 0);
    return 1;
}

/* Whether text `id` is the label (+0x08) of a version of `item` other than its current one: the
 * vendor names an upgrade entry by another version's row ("Mega HK22 Gun"). Versions are the rows
 * chained by +0x4A (the next version's row) through the current one. */
static int linked(int from, int to) {
    int step, r = from;
    for (step = 0; step < 8 && r >= 0 && r < 128; step++) {
        r = (int16_t)rd16(g_table + (uint32_t)r * ROW_BYTES + 0x4A);
        if (r == to) return 1;
    }
    return 0;
}

/* Whether text `id` is a text at `field` (+0x08 label, +0x46 description) of a version of `item`:
 * any row chained to its current row by +0x4A (the next version's row), before or after it (the
 * vendor names an upgrade entry by another version's row, "Mega HK22 Gun"). Every row is looked
 * at: challenge mode's versions are rows of their own, away from the first ones. */
static int version_text(int item, int32_t id, uint32_t field) {
    int cur = rd8(g_slot + (uint32_t)item), k;
    for (k = 0; k < 120; k++) {
        uint32_t row = g_table + (uint32_t)k * ROW_BYTES;
        int32_t t = field == ROW_LABEL ? (int32_t)rd32(row + field) : (int16_t)rd16(row + field);
        if (t != id) continue;
        if (k == cur || linked(k, cur) || linked(cur, k)) return 1;
    }
    return 0;
}

static const char TICKER[] = "Platinum Weapons! Infuse your Megacorp weaponry with rare metals to access unique "
                             "abilities and show off to your friends!";

/* The vendor's texts while it is the Platinum one: "Platinum" under each entry, the weapon's name as
 * "Platinum" + its name now (NG++'s tier included), the ticker's line. 0 for another text. */
static openrac_gaddr vendor_text(int32_t id, uint32_t original) {
    char buf[256];
    if (g_pv_near && id == D->prompt_text && g_guest_text) /* also the vendor's own notice, facing it */
        return g_guest_text(g_mod, g_pv_kind == 2 ? (g_in_room ? "\x12 Activate Carbonox Vendor" : !carbonox_testers() ? "Megacorp Experimental Weapons testers only."
                                                                                  : "Carbonox Vendor: this run's four are bought")
                                   : g_in_room ? "\x12 Activate Platinum Weapons Vendor" : "Platinum Weapons Vendor: nothing for you yet");
    int n = 0, item;
    if (g_guest_text && g_table && (int32_t)rd32(R(D->game_mode)) == 5 && pc_entry()) { /* 0.0.73 */
        if (id == D->mega_text) return g_guest_text(g_mod, "Carbonox");
        if (version_text(PC_ITEM, id, ROW_LABEL)) return g_guest_text(g_mod, "Carbonox Starship Power Core");
        if (version_text(PC_ITEM, id, 0x46))
            return g_guest_text(g_mod, "Evens out your ship's damage to the difficulty of the run: from now on space combat plays as "
                                       "the base game's Challenge Mode does with a fully upgraded ship, in any playthrough.");
        return 0;
    }
    if (g_guest_text && g_table && (int32_t)rd32(R(D->game_mode)) == 5 && (g_pv == 2 || !g_pv)) {
        int t = tier_entry();
        item = vendor_item();
        if (t) { /* a tier entry: its name as bought, "Carbonox" under it */
            uint8_t was = g_tier[item];
            if (id == D->mega_text) return g_guest_text(g_mod, TIER_WORD[t - 1]);
            if (version_text(item, id, ROW_LABEL)) {
                g_tier[item] = (uint8_t)t, tier_name(item, buf, 200), g_tier[item] = was;
                return g_guest_text(g_mod, buf);
            }
            if (version_text(item, id, 0x46))
                return g_guest_text(g_mod, t >= 5 ? "Authorized Megacorp personnel only. Purchasing a Carbonox Weapon is punishable by 37 "
                                                    "different fates worse than death across all known galaxies. Especially if you're a Lombax."
                                           : t >= 3 ? "Quantum Weapons! Take on bleeding-edge Megacorp science to improve your weapons beyond "
                                                    "what was once thought possible!"
                                                    : "Hyper Weapons! Overclock your weapons beyond their limits and upgrade them to even higher tiers!");
                /* the user's lines (13 Dec) */
            return 0;
        }
    }
    uint32_t a, row;
    const char* c;
    (void)original;
    if (g_pv != 2 || !g_guest_text || !g_table) return 0;
    preview_looks();
    if (id == D->mega_text) return g_guest_text(g_mod, "Platinum");
    item = vendor_item();
    if (!for_platinum(item)) return 0;
    row = row_of(item);
    if (version_text(item, id, 0x46)) return g_guest_text(g_mod, TICKER);
    if (version_text(item, id, ROW_LABEL)) {
        for (c = "Platinum "; *c; c++) buf[n++] = *c;
        a = (uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL));
        while (n < 250 && a >= 0x100000u && rd8(a)) buf[n++] = (char)rd8(a++);
        buf[n] = 0;
        return g_guest_text(g_mod, buf);
    }
    /* "Cost:": the mod draws "+ N Platinum Bolts" centred at the top of the preview's box (the game's
     * own call, as the quick select's names; the bolt price and its icon stay the game's) */
    if (id == D->texts[0]) {
        print_scaled_fn print = (print_scaled_fn)g_api->function_at(D->font[2]);
        texture_fn texture = (texture_fn)g_api->function_at(D->font[0]);
        uint32_t glyphs = font_glyphs();
        float aspect = (float)(int32_t)rd32(D->screen + 4) / 448.0f;
        if (!(aspect > 0.5f && aspect < 2.0f)) aspect = 1.0f;
        { static int said; if (!said) said = 1, log_(!print || !texture ? "Platinum Bolt cost line: the font's functions not found" : !glyphs ? "Platinum Bolt cost line: the glyph table not found" : "Platinum Bolt cost line: drawing", 0); }
        if (print && texture && glyphs) {
            uint32_t t;
            for (c = "+ "; *c; c++) buf[n++] = *c;
            put_int(buf, &n, pb_cost(item));
            for (c = " Platinum Bolts"; *c; c++) buf[n++] = *c;
            buf[n] = 0;
            t = g_guest_text(g_mod, buf);
            if (!t) { static int said; if (!said) said = 1, log_("guest text refused (its 64 KB full?): the Platinum Bolt cost line", 0); }
            if (t) {
                measure_fn measure = (measure_fn)g_api->function_at(D->font[1]);
                float sw = (float)(int32_t)rd32(D->screen), width = measure ? (float)measure(t, n) : 0.0f;
                if (!(sw > 100.0f)) sw = 512.0f;
                print(sw * 0.5f - width * 0.5f, 126.0f * aspect,
                      pb_available() < pb_cost(item) ? 0x802020F0u : 0x80F0F0F0u, t, n, 1.0f, texture(1), glyphs);
            }
        }
        return 0;
    }
    return 0;
}

static int g_circle_at = -1000;
static uint32_t g_bot;
static uint8_t g_bot_state;
static uint32_t g_barrier;
static float g_barrier_tally;
/* Multi-Star, thrown the Miniturret Glove's way. On the ground and not standing (+0x2294 1) or
 * strafing (29), the game's item input (ProcessHeroEquippedItemInput, case 22) roots Ratchet in 131
 * to throw; the Miniturret Glove (megaturret_glove_update) instead only starts the item animation
 * (start_equipped_item_animation) and he keeps moving. With a Platinum Multi-Star the mod keeps that
 * Circle from the game there, and does what chopper_update itself does for a throw in the air: the
 * item animation, the weapon to state 2, its cooldown and 8 ticks; the game then fires the shot. */
static const uint32_t ITEM_ANIM_NTSC[31] = {0x2AF568, 0x2B0020, 0x2B2868, 0x2B4E28, 0x2D5A50, 0x2C7DE8, 0x2EEB68, 0x2AE388, 0x2C0C18, 0x2B1FB8, 0x2CA2E8, 0x2C78F0, 0x2B4DA0, 0x2BA370, 0x2B6CE8, 0x2C83E8, 0x2AFA48, 0x2B08F0, 0x2CC890, 0x2B2370, 0x2C22F8, 0, 0x2B3C20, 0x2B8320, 0x2AE668, 0x2C2768, 0x2AFB68, 0, 0, 0, 0x2B6368};
static const uint32_t ITEM_ANIM_NTSC2[31] = {0x2AF5E0, 0x2B0198, 0x2B2960, 0x2B4FA0, 0x2D5BC8, 0x2C7E60, 0x2EECE0, 0x2AE400, 0x2C0D90, 0x2B20B0, 0x2CA360, 0x2C7A68, 0x2B4E18, 0x2BA468, 0x2B6DE0, 0x2C8460, 0x2AFAC0, 0x2B09E8, 0x2CC908, 0x2B23E8, 0x2C2370, 0, 0x2B3C98, 0x2B8398, 0x2AE6E0, 0x2C27E0, 0x2AFC60, 0, 0, 0, 0x2B62E0};
static const uint32_t ITEM_ANIM_PAL[31] = {0x2AF458, 0x2AFF10, 0x2B2758, 0x2B4D18, 0x2D59C0, 0x2C7C58, 0x2EEAD8, 0x2AE2F8, 0x2C0B88, 0x2B1F28, 0x2CA158, 0x2C7860, 0x2B4C10, 0x2BA260, 0x2B6BD8, 0x2C82D8, 0x2AF8B8, 0x2B07E0, 0x2CC750, 0x2B2230, 0x2C2238, 0, 0x2B3A90, 0x2B8190, 0x2AE4D8, 0x2C25D8, 0x2AFAD8, 0, 0, 0, 0x2B6258};
static volatile int g_ms_press;
static int g_ms_let_go = -100; /* 1.0.3: the tick the held Circle was let go for the game */
static int g_gold_near;
static void multistar_throw(void);
static void discs_tick(void);
static int multistar_rooted(void) {
    uint32_t hero = D->hero, act, st;
    /* 0.0.74 (the user, 20 Dec: the save's "overwrite?" box took no Circle): in play only, never a menu's
     * Circle (pause, save, dialogs), whatever the hero's stance under it */
    if (!D || (int32_t)rd32(R(D->game_mode)) != 0) return 0;
    if (!(g_effective & ~g_fx_off & bit(22)) || (int32_t)rd32(hero + 0x1248u) != 22 || rd32(hero + 0x1500u)) return 0;
    act = rd32(hero + 0x2294u);
    st = rd32(hero + 0x229Cu);
    if (act == 1 || act == 29 || act == 0x83) return 0;
    return st < 2 || st == 12 || (st == 4 && rd8(hero + 0x49Cu));
}
/* 1.0.3: the Platinum Multi-Star in hand in play; its gun (class 2806 / 2169) ready to throw (state 1, no cooldown) */
static int multistar_in_hand(void) {
    return D && (int32_t)rd32(R(D->game_mode)) == 0 && (g_effective & ~g_fx_off & bit(22)) && (int32_t)rd32(D->hero + 0x1248u) == 22 &&
           !rd32(D->hero + 0x1500u);
}
static uint32_t moby_base(void);
static uint32_t moby_end(void);
static int live(uint32_t m);
static int multistar_ready(void) {
    uint32_t m, end = moby_end(), ctx;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && (rd16(m + 0xAA) == 2806 || rd16(m + 0xAA) == 2169)) {
            ctx = rd32(m + 0x68);
            return in_ram(ctx) && rd8(m + 0x20) == 1 && rdf(ctx + 0xC) == 0.0f && (int32_t)rd32(D->ammo + 4u * 22u) > 0;
        }
    return 0;
}
static void maktar_pad(uint8_t* report, int size);
static void rs_pad(const uint8_t* report);
/* 1.0.2 (testers: the Platinum Multi-Star wouldn't throw on the move for one player): Dead Aim (rac2-dead-aim) turns the
 * player's own buttons into the game's in its pad callback (Fire on another button becomes Circle). Pad callbacks run in
 * load order, so a Slim's Endgame before it saw no Circle and the game rooted him to throw (and a bot's detonate went
 * unseen). The manifest now loads it after Dead Aim ("load": {"after"}), so this sees the report as the game will. */
static void pad(void* user, int port, uint8_t* report, int size) {
    (void)user;
    if (port != 0 || size < 2) return;
    rs_pad(report); /* 0.0.84: gadget uses (runstats.h) */
    /* the buttons are report[0..1], a clear bit held (SDK native-c.md: Cross is report[1] 0x40) */
    g_tri_down = !(report[1] & TRIANGLE);
    if (!(report[1] & 0x20)) {
        int held = g_circle_at == g_now - 1 || g_circle_at == g_now;
        if (!held && multistar_rooted()) g_ms_press = 12; /* a new press, kept 12 ticks */
        else if (held && multistar_rooted() && g_ms_press < 2) g_ms_press = 2; /* 1.0.3: held, thrown again as it's ready */
        g_circle_at = g_now; /* Circle down: the bot's detonate (held 0x20) */
        if (multistar_rooted()) report[1] |= 0x20; /* the game doesn't see it: no rooted throw */
        /* 1.0.3 (the user): Platinum Multi-Star held where the game throws (standing, in the air): let go for a tick
         * once it's ready again, so the game sees a new press and throws at its own rate */
        else if (held && multistar_in_hand() && g_ms_let_go != g_now - 1 && multistar_ready()) report[1] |= 0x20, g_ms_let_go = g_now;
    }
    if (g_pv_near && g_tri_down) report[1] |= TRIANGLE; /* the game doesn't see it: no quick select */
    if (g_gold_near && g_tri_down) report[1] |= TRIANGLE; /* the same at a Gold weapon's display */
    if (g_cbx_close && (int32_t)rd32(R(D->game_mode)) == 5) { /* Triangle pressed and let go in turn: the vendor's own close */
        if ((g_now >> 1) & 1) report[1] &= (uint8_t)~TRIANGLE;
        else report[1] |= TRIANGLE;
    }
    endgame_pad(report, size);
    maktar_pad(report, size); /* 0.0.55: the Maktar arena's mod page (maktar.h) */
}

static void vendor(void) {
    int press;
    if (!g_pv && (int32_t)rd32(R(D->game_mode)) == 5 && rd32(R(D->vendor) + 0x50) == 0) preview_looks();
    if ((int32_t)rd32(R(D->game_mode)) != 5) { /* the ammo as it is, for a tier bought (the purchase fills it) */
        int k;
        for (k = 0; k < TIER_WEAPONS; k++) g_tier_ammo[TW[k].item] = (int32_t)rd32(D->ammo + 4u * (uint32_t)TW[k].item);
    }
    press = g_tri_down && !g_tri_was;
    g_tri_was = g_tri_down;
    if (g_pv) {
        int mode = (int32_t)rd32(R(D->game_mode));
        if (mode == 5) {
            int k;
            g_pv = 2;
            for (k = 0; k < 16; k++) g_ammo_before[ITEMS[k]] = (int32_t)rd32(D->ammo + 4u * ITEMS[k]);
        }
        else if (g_pv == 2 || --g_pv_wait <= 0) {
            g_pv = 0;
            g_pv_wait = -30; /* half a second before Triangle opens it again */
        }
    }
    if (g_cbx_close && ((int32_t)rd32(R(D->game_mode)) != 5 || --g_cbx_close <= 0)) g_cbx_close = 0;
    g_in_room = 0;
    g_pv_near = !g_pv && (int32_t)rd32(R(D->game_mode)) == 0 && pvs_near();
    if (g_pv_near) g_in_room = vendor_has_any(); /* nothing to sell: no prompt, Triangle the game's */
    if (g_pv_wait < 0 && !g_pv) {
        g_pv_wait++;
        press = 0;
    }
    if (g_prompt_on) press = 0; /* the mod's prompt is up: the vendor waits */
    if (g_in_room && press && refund_due()) { /* Platinum Bolts spent at Slim's, none on Platinum weapons: asked first */
        refund_ask();
        press = 0;
    }
    if (g_in_room && press) {
        request_fn request = (request_fn)pvs_fn(0);
        if (vendor_has_any() && request) {
            int k;
            for (k = 0; k < 16; k++) g_ammo_before[ITEMS[k]] = (int32_t)rd32(D->ammo + 4u * ITEMS[k]);
            g_pv = 1;
            g_pv_wait = 60;
            if (request(5, 1, 0, 0, 0) != 0) g_pv = 0;
        }
    }
    /* the game's own vendor notice (as UpdateMoby_11: TryClaimNotice(1, its text, 1) each tick in
     * reach), its text the mod's at the Platinum vendor */
    if (g_in_room && !g_prompt_on) { /* hidden while the mod's prompt is up */
        typedef int (*notice_fn)(int, int, int);
        notice_fn notice = (notice_fn)pvs_fn(1);
        if (notice) notice(1, D->prompt_text, 1);
    }
}

static openrac_gaddr shop_text(int32_t id, uint32_t original);
static openrac_gaddr gold_text(int32_t id, uint32_t original);
static openrac_gaddr space_text(int32_t id, uint32_t original); /* 0.0.73 (space.h) */
static char g_names[ITEM_COUNT][96];
static int32_t g_names_label[ITEM_COUNT];

static int g_text_depth; /* a text asked from inside the mod's own text hook (NG++ asks again) */
/* NG++'s damage factor for `item`'s tier (its README: Alpha x1.5 ... Eta x5.5), read from the
 * name the menus last showed for it ("Platinum Alpha Megarocket Cannon"); 1 with no tier (or no
 * name seen yet). */
static float ngpp_tier(int item) {
    static const char* const W[] = {"Alpha", "Beta", "Gamma", "Delta", "Epsilon", "Zeta", "Eta"};
    static const float F[] = {1.5f, 2.0f, 2.5f, 3.0f, 3.75f, 4.5f, 5.5f};
    const char* n;
    int k, i;
    if (item < 0 || item >= ITEM_COUNT) return 1.0f;
    for (n = g_names[item]; *n;) {
        while (*n == ' ') n++;
        for (k = 0; k < 7; k++) {
            for (i = 0; W[k][i] && n[i] == W[k][i]; i++) {}
            if (!W[k][i] && (n[i] == ' ' || !n[i])) return F[k];
        }
        while (*n && *n != ' ') n++;
    }
    return 1.0f;
}
static int sappend(char* b, int n, int cap, const char* s);
#include "hcbadge.h"
static int32_t text_by_id_inner(int32_t id);
static int32_t mk_text_hook(int32_t id);
static int32_t text_by_id(int32_t id) {
    int32_t r = mk_text_hook(id);
    if (r) return r;
    /* NG++ builds its tier's name from the game's text again: that inner text is passed through,
     * or it would come back "Platinum Ultra ..." and the tier be put before it */
    if (g_text_depth) return g_text_original(id);
    hc_text_seen(id); /* 0.0.71: the title movie's "Press START": no HARDCORE badge (hcbadge.h) */
    hc_badge_draw();
    g_text_depth = 1;
    r = text_by_id_inner(id);
    g_text_depth = 0;
    return r;
}
/* 0.0.63 (NG++'s text.cpp, substitute/retell): the game's texts that name a weapon's version inside a
 * sentence ("Got %d Ultra \x0cVaporizer\x08 ammo", the level-up popup) get the mod's name in its place:
 * the row's label (+0x08) or wheel name (+0x48), whichever is found (the longer first), matched letter
 * by letter over the game's colour and button codes (below a space), which are kept before the name. */
static int gstr(uint32_t a, char* b, int max) {
    int n = 0;
    if (a >= 0x100000u)
        while (n < max - 1 && rd8(a)) b[n++] = (char)rd8(a++);
    b[n] = 0;
    return n;
}
static int retell_one(const char* msg, const char* name, const char* repl, char* out, int max) {
    int f = 0, l = 0, at;
    while (name[l]) l++;
    while (name[f] == ' ') f++;
    while (l > f && name[l - 1] == ' ') l--;
    if (l <= f) return 0;
    for (at = 0; msg[at]; at++) {
        char codes[16];
        int im = at, in = f, nc = 0, n = 0, k;
        if (msg[at] != name[f]) continue;
        while (msg[im] && in < l) {
            unsigned char c = (unsigned char)msg[im];
            if (c < 0x20 && (unsigned char)name[in] >= 0x20) {
                if (nc < 16) codes[nc++] = (char)c;
                im++;
                continue;
            }
            if (msg[im] != name[in]) break;
            im++, in++;
        }
        if (in < l) continue;
        for (k = 0; k < at && n < max - 1; k++) out[n++] = msg[k];
        for (k = 0; k < nc && n < max - 1; k++) out[n++] = codes[k];
        for (k = 0; repl[k] && n < max - 1; k++) out[n++] = repl[k];
        for (k = im; msg[k] && n < max - 1; k++) out[n++] = msg[k];
        out[n] = 0;
        return 1;
    }
    return 0;
}
static int retell(uint32_t text, uint32_t row, const char* repl, char* out, int max) {
    char msg[512], a[96], b[96];
    const char *first, *second;
    int la, lb;
    if (!gstr(text, msg, sizeof msg)) return 0;
    la = gstr((uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL)), a, sizeof a);
    lb = gstr((uint32_t)g_text_original((int16_t)rd16(row + ROW_NAME)), b, sizeof b);
    first = la >= lb ? a : b, second = la >= lb ? b : a;
    return retell_one(msg, first, repl, out, max) || retell_one(msg, second, repl, out, max);
}
static int row_text_id(uint32_t row, int32_t id) {
    return id > 0 && ((int16_t)rd16(row + 0x38) == id || (int16_t)rd16(row + 0x3A) == id || (int16_t)rd16(row + 0x42) == id ||
                      (int16_t)rd16(row + 0x46) == id);
}
/* The mod's name for `item`: its tier's ("Platinum Seraph Vaporizer"), else "Platinum " / "Gold " and
 * the version's label ("Platinum Ultra Vaporizer"). */
static void mod_name(int item, char* b, int max) {
    int n = 0, k;
    const char* pre = IS_GOLD(item) ? "Gold " : "Platinum ";
    char l[96];
    if (tiered(item)) { tier_name(item, b, max); return; }
    gstr((uint32_t)g_text_original((int32_t)rd32(row_of(item) + ROW_LABEL)), l, sizeof l);
    while (*pre && n < max - 1) b[n++] = *pre++;
    for (k = 0; l[k] && n < max - 1; k++) b[n++] = l[k];
    while (n > 0 && b[n - 1] == ' ') n--;
    b[n] = 0;
}
static openrac_gaddr tier_text(int32_t id, uint32_t text) {
    char name[96], out[600];
    int item;
    if (!g_table || !g_guest_text || g_api->loaded_level() < 0) return 0;
    if (g_lvup_item >= 0) { /* a tier just reached in hand: the popup after its animation */
        if (g_now - g_lvup_until > 0) g_lvup_item = -1;
        else {
            item = g_lvup_item;
            tier_name(item, name, sizeof name);
            if (id == 0) { /* no line in the game's table for it (the RYNO II, the Zodiac): an empty box */
                int n = sappend(out, 0, sizeof out, "You got the ");
                n = sappend(out, n, sizeof out, name), out[n] = 0;
                g_lvup_item = -1;
                return g_guest_text(g_mod, out);
            }
            if (retell((uint32_t)text, row_of(item), name, out, sizeof out)) {
                if (!row_text_id(row_of(item), id) && id != (int32_t)rd32(row_of(item) + ROW_LABEL) && id != (int16_t)rd16(row_of(item) + ROW_NAME)) g_lvup_item = -1;
                return g_guest_text(g_mod, out);
            }
        }
    }
    if (id <= 0) return 0;
    for (item = 1; item < ITEM_COUNT; item++) { /* the ammo pickup's, the pause panel's, the vendor's lines */
        uint32_t row;
        if (!owns(item) || (!(g_effective & bit(item)) && !tiered(item))) continue;
        row = row_of(item);
        if (!row_text_id(row, id)) continue;
        mod_name(item, name, sizeof name);
        if (retell((uint32_t)text, row, name, out, sizeof out)) return g_guest_text(g_mod, out);
        return 0;
    }
    return 0;
}
static int32_t text_by_id_inner(int32_t id) {
    int32_t text = g_text_original(id);
    if (endgame_text()) return (int32_t)endgame_text(); /* the difficulty box */
    {
        openrac_gaddr sp = space_text(id, (uint32_t)text); /* 0.0.73: the Ship Shack's Mega entries (space.h) */
        if (sp) return (int32_t)sp;
    }
    {
        openrac_gaddr told = tier_text(id, (uint32_t)text);
        if (told) return (int32_t)told;
    }
    openrac_gaddr shop_line = gold_text(id, (uint32_t)text);
    if (shop_line) return (int32_t)shop_line;
    shop_line = shop_text(id, (uint32_t)text);
    if (shop_line || (shop_line = vendor_text(id, (uint32_t)text)) != 0) return (int32_t)shop_line;
    char buf[1024];
    uint32_t a = (uint32_t)text, g, e;
    int n = 0, i, item, wheel = 0;
    /* The chain's string may be in the port's text slots (NG++'s tier names), above main memory. */
    if (!g_guest_text || id <= 0 || a < 0x100000u) return text;
    if (!g_table || g_api->loaded_level() < 0 || (item = platinum_name(id, &wheel)) < 0) return text;
    /* The quick select's name: the game's own (+0x48) through the chain. It can come back without
     * NG++'s tier ("Ultra" for "Gamma"): then the menus' kept name, when it has a tier. (0.6.2 used
     * the label, +0x08, there: the Mega Kilonoid's label is the unused "Mega Ultranoid".) */
    {
        int32_t label = (int32_t)rd32(row_of(item) + ROW_LABEL);
        int in_wheel = wheel && (e = wheel_element()) != 0 && rd8(e + 0x70);
        const char* pre = IS_GOLD(item) ? "Gold " : "Platinum ";
        if (tiered(item)) { /* "Platinum Hyper Tetrabomb Gun", "Carbonox X Tankbot Glove" */
            tier_name(item, buf, 200);
            for (n = 0; buf[n]; n++) {}
        } else {
            while (*pre) buf[n++] = *pre++;
            while (n < (int)sizeof buf - 1 && rd8(a)) buf[n++] = (char)rd8(a++);
            buf[n] = 0;
        }
        /* The name as the weapons screen and the menus get it (NG++'s tier in it) is kept per weapon;
         * inside the quick select the chain can answer the version's name without the tier, so the
         * kept one is used there. */
        if (!in_wheel && n < 96) {
            for (i = 0; i <= n; i++) g_names[item][i] = buf[i];
            g_names_label[item] = label;
        } else if (in_wheel && g_names_label[item] == label && g_names[item][0] && ngpp_tier(item) != 1.0f) {
            for (n = 0; g_names[item][n]; n++) buf[n] = g_names[item][n];
            buf[n] = 0;
        }
    }
    g = g_guest_text(g_mod, buf);
    if (!g) return text;
    /* The quick select's name, while it shows: the mod draws it; the game gets an empty one. */
    if (wheel && (e = wheel_element()) != 0 && rd8(e + 0x70)) {
        uint32_t empty = g_guest_text(g_mod, "");
        if (empty && wheel_draw(e, g, rd16(row_of(item) + 0x88) != 0)) {
            return (int32_t)empty;
        }
    }
    return (int32_t)g;
}

/* --- icons ----------------------------------------------------------------------------------- */

/* A Platinum weapon's icon and name in the quick select and the weapons screen take a cool
 * blue-silver, in place of NG++'s tier colour. 0x00BBGGRR. */
#define ICON_PLATINUM 0x00FFD4C0u
#define ICON_OF(item) (IS_GOLD(item) ? 0x0040C8FFu : ICON_PLATINUM) /* a Gold weapon's: gold */
#if defined(_WIN32)
__declspec(dllimport) int __stdcall GetModuleHandleExA(unsigned long, const char*, void**);
__declspec(dllimport) unsigned long __stdcall GetModuleFileNameA(void*, char*, unsigned long);
int _mkdir(const char*);
#define MAKE_DIR(p) _mkdir(p)
#else
#include <dlfcn.h>
#include <sys/stat.h>
#define MAKE_DIR(p) mkdir(p, 0755)
#endif
#include "emblems.h"

/* The vendor's list icons: every entry's in platinum in the Platinum vendor; in a normal weapon
 * vendor the ammo entries of a weapon owned as Platinum. DrawVendorItemSelectList (func_002F9C80)
 * asks Item_VersionColor once for each row it draws, rows cursor-5 to cursor+6 within the list, in
 * order: Vendor_DrawList counts them so each call knows its row. */
static openrac_rac2_Item_VersionColor g_version_color_original;
static openrac_rac2_Vendor_DrawList g_draw_list_original;
static int g_dl_row = -1;
static void draw_list(void) {
    int cursor = (int32_t)rd32(R(D->vendor) + 0x80);
    g_dl_row = cursor - 5 < 0 ? 0 : cursor - 5;
    g_draw_list_original();
    g_dl_row = -1;
}
static int rc_game(void);  /* rcounter.h: 1.0.23, the Raritanium counter's slot 3 draw */
static int rc_armed(void); /* rcounter.h: slot 3 set in this level */
static int ol_widget(uint32_t a);              /* outlines.h: 1.0.24, a widget's draw it stands for */
static void ol_vendor_row(int index, int item); /* outlines.h: the vendor row's outline */
static void ol_weapons_cell(int item, uint32_t tint); /* outlines.h: the Weapons screen cell's outline */
static int sf_call(uint32_t a); /* bronze.h (1.1.1): the flashes' draws through the game's own draw list */
static int g_nb_watch;
static uint32_t version_color(int32_t kind) {
    uint32_t c, v = 0, e = 0;
    int row = -1, item = 0, w;
    if (sf_call((uint32_t)kind)) return 0; /* 1.1.1: the flashes' draws (bronze.h) */
    if (g_dl_row < 0) { /* not a vendor list's row: maybe one of the mod's calls through the game's own pointers */
        if (rc_game()) return 0; /* the game's UI hook slot 3: the counter's icon and count drawn, the game going on */
        if ((uint32_t)kind >= 0x100000u && ol_widget((uint32_t)kind)) return 0; /* a widget's draw (outlines.h) */
        if (rc_armed()) return 0; /* slot 3 again this frame: 0, so the HUD is still drawn */
    }
    c = g_version_color_original(kind);
    if (g_dl_row >= 0) {
        v = R(D->vendor), e = v + 0x140u + 0x18u * (uint32_t)g_dl_row;
        row = g_dl_row++, item = (int32_t)rd32(e);
        if (row >= (int32_t)rd32(v + 0x740) || rd32(v + 0x50) != 0 || item <= 0 || item >= ITEM_COUNT) row = -1;
    }
    /* 0.0.75: a weapon whose emblem has a tier border: its own tint on every row, tier entries too, as in the
     * quick select (the border's colour is worked out for that tint: emblems.h). 0.0.29 to 0.0.74 gave a
     * tier entry the colour of the tier it sells. */
    if (row >= 0) ol_vendor_row(row, item); /* 1.0.24: the tier outline, before the row's icon */
    if (row >= 0 && (w = tw_of(item)) >= 0 && g_em_tint[w]) return (c & 0xFF000000u) | (g_em_tint[w] & 0xFFFFFFu);
    if (g_pv == 2) return (c & 0xFF000000u) | ICON_PLATINUM;
    if (row >= 0 && (g_effective & bit(item)) && (rd32(e + 4) == 1 || (g_tier_from >= 0 && row >= g_tier_from)))
        return (c & 0xFF000000u) | ICON_OF(item);
    return c;
}

/* The game's first version's colour (Item_VersionColor kind 0): the white the Zodiac's and RYNO II's emblems keep. */
static uint32_t white_tint(void) { return g_version_color_original ? g_version_color_original(0) & 0xFFFFFFu : 0u; }
static void item_colors(int32_t id, uint32_t first, uint32_t second, uint32_t tint) {
    g_colors_original(id, first, second, tint);
    if (tint && id > 0 && id < ITEM_COUNT && tw_of(id) >= 0 && g_em_tint[tw_of(id)] && id != 9) { /* 1.0.24: outlined: its own tint */
        wr32(tint, (rd32(tint) & 0xFF000000u) | (g_em_tint[tw_of(id)] & 0xFFFFFFu));
        ol_weapons_cell(id, tint);
        return;
    }
    /* 1.0.12 (the user): the Hyper (to Experimental) Clank Shocker's bordered emblem in the Clank Zapper's white, not the
     * Shocker's orange, which is too near the Hyper border's colour (its border was worked out for this tint: em_tint) */
    if (tint && id == 9 && tiered(9) && g_tier[9] < 5 && tw_of(9) >= 0 && g_em_tint[tw_of(9)]) {
        wr32(tint, (rd32(tint) & 0xFF000000u) | (g_em_tint[tw_of(9)] & 0xFFFFFFu));
        ol_weapons_cell(id, tint);
        return;
    }
    /* 0.0.75: Hyper to Experimental have a border in their emblem's picture instead (emblems.h); the solid
     * colour stays for Carbonox and up, and for an emblem that got no border */
    if (tint && id > 0 && id < ITEM_COUNT && tiered(id) && (g_tier[id] >= 5 || tw_of(id) < 0 || !g_em_tint[tw_of(id)])) {
        wr32(tint, (rd32(tint) & 0xFF000000u) | tier_icon(id));
        return;
    }
    if (!tint || id <= 0 || id >= ITEM_COUNT || !(g_effective & bit(id))) return;
    wr32(tint, (rd32(tint) & 0xFF000000u) | ICON_OF(id));
}

/* --- Slim Cognito's weapon mods in raritanium ------------------------------------------------- *
 * The Ship Shack's weapon mods are the vendor's mode 1 (UpdateItemPurchaseConfirmation,
 * L00_00373F48): rows +0x140 the mod (category), +0x144 the weapon (item), +0x148 the price in
 * Platinum Bolts, 16 bytes each, the count at +0x740, cursor +0x80, state +0x84 (2 asking, 3 asked,
 * 4 buying). It buys when the Platinum Bolts available (collected less spent, at most 40) are the
 * price, spends them and sets bit (category * 2) of the weapon's mod byte. The mod shows each price
 * x30 in raritanium; on a confirm it gives the game a price of 0 (enough raritanium: the game sells
 * for no bolts) or 255 (not enough: the game refuses), and takes the raritanium once the mod's bit
 * is set. The price lines' formats ("%s %s %s", "%s %d %s", level data) become "%s" while the shop
 * shows, and their labels carry the raritanium figures. */
#define BOLT_RARITANIUM 30
#define SHOP_ROWS 54
static int g_shop;                  /* the shop showed last tick */
static int32_t g_pb[SHOP_ROWS], g_written[SHOP_ROWS];
static int g_hold = -1, g_hold_price, g_hold_item, g_hold_bit, g_hold_had;
static uint32_t g_formats;          /* "%s %s %s", then "%s %d %s" 16 bytes on; 0 not patched */
static uint8_t g_format_bytes[2][9];

static uint32_t shop_row(int i) { return R(D->vendor) + 0x140u + 16u * (uint32_t)i; }
static int32_t raritanium_now(void) { return (int32_t)rd32(R(D->progress) + 4u); }

static uint32_t find_formats(void) {
    static const char A[] = "%s %s %s", B[] = "%s %d %s";
    int level = g_api->loaded_level();
    uint32_t base = g_api->relocate_level_data(level, 0x1AC000u), a;
    int i, ok;
    if (!in_ram(base)) return 0;
    for (a = base; a < base + 0x3000u; a += 4) {
        for (ok = 1, i = 0; i < 9 && ok; i++)
            ok = rd8(a + (uint32_t)i) == (uint8_t)A[i] && rd8(a + 16u + (uint32_t)i) == (uint8_t)B[i];
        if (ok) return a;
    }
    return 0;
}

static void formats(int patch) {
    int k, i;
    if (patch && !g_formats && (g_formats = find_formats()) != 0) {
        for (k = 0; k < 2; k++)
            for (i = 0; i < 9; i++) g_format_bytes[k][i] = rd8(g_formats + 16u * (uint32_t)k + (uint32_t)i);
        for (k = 0; k < 2; k++) {
            uint32_t f = g_formats + 16u * (uint32_t)k;
            *(volatile uint8_t*)(g_api->memory + f) = '%';
            *(volatile uint8_t*)(g_api->memory + f + 1) = 's';
            *(volatile uint8_t*)(g_api->memory + f + 2) = 0;
        }
    } else if (!patch && g_formats) {
        for (k = 0; k < 2; k++)
            for (i = 0; i < 9; i++)
                *(volatile uint8_t*)(g_api->memory + g_formats + 16u * (uint32_t)k + (uint32_t)i) = g_format_bytes[k][i];
        g_formats = 0;
    }
}

static int mod_bit(int item, int bit_) { return (rd8(D->mods + (uint32_t)item) >> bit_) & 1; }

/* 1.0.5 (noon's suggestion, the user): the shop's price lines (shop_draw_upgrade_price_lines) draw icon 0xEAA2's
 * frame 0, the Platinum Bolt; frame 3 is the raritanium the Ship Shack and the mining HUD show. While the shop
 * shows, frame 0's entry in the HUD's frame table (GetIconFrame: the icon table's row for 0xEAA2, {id, frames,
 * first}, then the frame pairs at first + frame) is frame 3's, put back as it closes. */
static uint32_t g_rar_icon_at, g_rar_icon_was;
static void shop_icon(int on) {
    em_tab t;
    uint32_t e;
    int i;
    if (on && !g_rar_icon_at) {
        if (!em_tables(&t) || !in_ram(t.elt) || !in_ram(t.pairs)) return;
        for (i = 0, e = t.elt; i < 4096 && rd16(e) != 0xFFFFu && rd16(e) != 0xEAA2u; i++, e += 8u) {}
        if (rd16(e) != 0xEAA2u || rd16(e + 2u) < 4u) return;
        g_rar_icon_at = t.pairs + 4u * (uint32_t)rd16(e + 4u);
        if (!in_ram(g_rar_icon_at + 12u)) { g_rar_icon_at = 0; return; }
        g_rar_icon_was = rd32(g_rar_icon_at);
        wr32(g_rar_icon_at, rd32(g_rar_icon_at + 12u));
    } else if (!on && g_rar_icon_at) {
        wr32(g_rar_icon_at, g_rar_icon_was);
        g_rar_icon_at = 0;
    }
}

static void shop(void) {
    uint32_t v = R(D->vendor);
    int open = (int32_t)rd32(R(D->game_mode)) == 5 && (int32_t)rd32(v + 0x50) == 1;
    int count, state, cursor, i;
    if (!open) {
        if (g_shop) formats(0);
        shop_icon(0);
        g_shop = 0;
        g_hold = -1;
        return;
    }
    if (!g_shop) {
        for (i = 0; i < SHOP_ROWS; i++) g_written[i] = -1;
        g_shop = 1;
        formats(1);
    }
    shop_icon(1);
    count = (int32_t)rd32(v + 0x740);
    state = (int32_t)rd32(v + 0x84);
    cursor = (int32_t)rd32(v + 0x80);
    if (count < 0 || count > SHOP_ROWS) return;

    /* A confirm that went through: the mod's bit is set, so the raritanium is taken. */
    if (g_hold >= 0 && state != 3 && state != 4) {
        if (g_hold_price >= 0 && !g_hold_had && mod_bit(g_hold_item, g_hold_bit)) {
            int32_t r = raritanium_now() - g_hold_price;
            wr32(R(D->progress) + 4u, (uint32_t)(r < 0 ? 0 : r));
        }
        g_hold = -1;
    }
    /* A confirm: the game checks the price on its next tick. */
    if (g_hold < 0 && state == 3 && cursor >= 0 && cursor < count) {
        uint32_t row = shop_row(cursor);
        g_hold = cursor;
        g_hold_item = (int32_t)rd32(row + 4);
        g_hold_bit = 2 * (int32_t)rd32(row);
        g_hold_had = g_hold_item >= 0 && g_hold_item < ITEM_COUNT && g_hold_bit >= 0 && g_hold_bit < 8 &&
                     mod_bit(g_hold_item, g_hold_bit);
        g_hold_price = g_pb[cursor] * BOLT_RARITANIUM;
        if (raritanium_now() < g_hold_price) g_hold_price = -1; /* refused: 255 */
    }
    for (i = 0; i < count; i++) {
        uint32_t cost = shop_row(i) + 8u;
        int32_t now = (int32_t)rd32(cost), want;
        if (now != g_written[i]) g_pb[i] = now; /* the game's own price (the list was built again) */
        want = (i == g_hold) ? (g_hold_price >= 0 ? 0 : 255) : g_pb[i] * BOLT_RARITANIUM;
        if (now != want) wr32(cost, (uint32_t)want);
        g_written[i] = want;
    }
}

static void put_number(char* buf, int* n, int32_t v) {
    char d[16];
    int k = 0, g = 0;
    if (v < 0) v = 0;
    do {
        if (g == 3) d[k++] = ',', g = 0;
        d[k++] = (char)('0' + v % 10);
        g++;
    } while ((v /= 10) && k < 15);
    while (k) buf[(*n)++] = d[--k];
}

/* The shop's labels while it shows: "<label> <price> Raritanium", "<you have> <raritanium> Raritanium",
 * the unit "Raritanium". Returns 0 for another text. */
static openrac_gaddr shop_text(int32_t id, uint32_t original) {
    char buf[256];
    int n = 0, which;
    uint32_t v;
    const char* c;
    if (!g_shop || !g_formats || !g_guest_text) return 0;
    for (which = 0; which < 3 && D->texts[which] != id; which++) {}
    if (which == 3) return 0;
    if (which != 1) {
        while (n < 200 && original >= 0x100000u && rd8(original)) buf[n++] = (char)rd8(original++);
        n = sappend(buf, n, sizeof buf, " ");
        if (which == 0) {
            int cursor = (int32_t)rd32(R(D->vendor) + 0x80);
            put_number(buf, &n, (cursor >= 0 && cursor < SHOP_ROWS) ? g_pb[cursor] * BOLT_RARITANIUM : 0);
        } else {
            put_number(buf, &n, raritanium_now());
        }
        /* 1.0.5: with the raritanium icon after it (shop_icon), the number alone ("You've got: 106"), so four or
         * five figures fit the box; the word as before where the icon couldn't be swapped */
        if (g_rar_icon_at) { buf[n] = 0; return (openrac_gaddr)g_guest_text(g_mod, buf); }
        n = sappend(buf, n, sizeof buf, " ");
    }
    for (c = "Raritanium"; *c; c++) buf[n++] = *c;
    buf[n] = 0;
    v = (uint32_t)g_guest_text(g_mod, buf);
    return v;
}

/* --- Tabora and Grelbin ---------------------------------------------------------------------- */

/* Tabora (8) or Grelbin (19), only once that level is the one loaded: the game's level number
 * changes as a save is loaded, before the level itself is (0.7.2 then reached for Tabora's data while
 * another level was still in memory). */
static int mining_level(void) {
    int l = g_api->loaded_level();
    return (l == 8 || l == 19) && (int32_t)rd32(D->map) == l ? l : -1;
}

/* 0.0.91: Raritanium x3 (setting raritanium_x3) from the crystals' own update: Moby_CrystalPickup_Update
 * (raritanium_pickup_update, Tabora's and Grelbin's crystals, class 2458) adds one to the count (the word after the
 * bolts) as a crystal runs out; what it added is tripled. 0.7.2-0.0.90 watched the count each tick on those levels,
 * forgetting it at each load and save. */
static openrac_rac2_Moby_CrystalPickup_Update g_crystal_original;
/* 1.0.5 (noon's suggestion, the user): each raritanium mined is worth 1 to 6, the higher the rarer (in 100:
 * 22, 21, 19, 16, 13, 9; about 3 on average, as the x3 was) */
static int rar_roll(uint32_t m) {
    static uint32_t r = 0x9E3779B9u;
    static const uint8_t W[6] = {22, 21, 19, 16, 13, 9};
    int k, v;
    r ^= m + (uint32_t)g_now * 0x85EBCA6Bu, r ^= r << 13, r ^= r >> 17, r ^= r << 5;
    v = (int)(r % 100u);
    for (k = 0; k < 5 && v >= W[k]; k++) v -= W[k];
    return k + 1;
}
static void crystal_update(uint32_t m) {
    uint32_t at = R(D->progress) + 4u;
    int32_t was = (int32_t)rd32(at), now, add = 0, k;
    g_crystal_original(m);
    now = (int32_t)rd32(at);
    if (S.rar && now > was && now - was <= 5) {
        for (k = 0; k < now - was; k++) add += rar_roll(m);
        wr32(at, (uint32_t)(was + add));
    }
}

/* The level's three max-health floats (8, 8, 200) find the vehicle's data; its top speed (80) is the
 * float 0xC8 before them. Health is never written: the vehicle reads it once, as it is boarded. */
static const float HP[3] = {8.0f, 8.0f, 200.0f};
#define SPEED 80.0f
#define SPEED_SCALE 0.7f
#define HP_SCALE 4.0f

static int hp_at(uint32_t a) {
    int i;
    for (i = 0; i < 3; i++)
        if (rdf(a + 4u * (uint32_t)i) != HP[i]) return 0;
    return 1;
}

static uint32_t find_vehicle(int level) {
    uint32_t base = g_api->relocate_level_data(level, D->vehicle[level == 19]), a;
    if (!in_ram(base)) return 0;
    for (a = base - 0x200u; a <= base + 0x200u; a += 4)
        if (hp_at(a)) return a;
    return 0;
}

/* Puts the vehicle's top speed as the setting says (the level's data reloads with it). */
static void vehicle(void) {
    int level = mining_level();
    float want, now;
    if (level < 0) return;
    if (!g_vehicle_at) {
        if (!(g_vehicle_at = find_vehicle(level))) return;
    }
    want = SPEED * (S.vehicle ? SPEED_SCALE : 1.0f);
    now = rdf(g_vehicle_at - 0xC8u);
    if (now != want && (now == SPEED || now == SPEED * SPEED_SCALE)) wrf(g_vehicle_at - 0xC8u, want);
}

static void put_int_(char* buf, int cap, int* n, int v) {
    char d[12];
    int k = 0;
    uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    if (v < 0 && *n < cap - 1) buf[(*n)++] = '-';
    do d[k++] = (char)('0' + u % 10u); while ((u /= 10u) && k < 11);
    while (k && *n < cap - 1) buf[(*n)++] = d[--k];
    if (*n < cap) buf[*n] = 0;
}

/* Four times the health: once the vehicle has set its health from the level's max (its state 0), the
 * max, the health and the vehicle's own copy (pvars +0x60) are made four times. */
static void boost_vehicle(void) {
    uint32_t v = rd32(D->hero + 0x1830u), pv;
    float mx, hp;
    int i, original = 0;
    if (!S.vehicle || mining_level() < 0 || !in_ram(v) || rd16(v + 0xAA) != 0xEEF) return;
    pv = rd32(v + 0x68);
    mx = rdf(D->hero + 0x1840u);
    for (i = 0; i < 3; i++) original |= mx == HP[i];
    if (!original || !in_ram(pv)) return;
    hp = rdf(D->hero + 0x183Cu);
    if (hp <= 0.0f) return;
    wrf(D->hero + 0x1840u, mx * HP_SCALE);
    wrf(D->hero + 0x183Cu, hp * HP_SCALE);
    wrf(pv + 0x60, rdf(pv + 0x60) * HP_SCALE);
}

/* Resistance: the vehicle takes 5% of each hit (Moby_GetHitMessage's entry, damage +0x2C, scaled
 * once). With four times the health, a 30-point hit (challenge mode's crystal carriers) takes 1.5 of
 * 32: about 21 hits. */
#define VEHICLE_TAKES 0.05f
static uint32_t g_vehicle_entry;
static float g_vehicle_written = -1.0f;

static void stun_read(uint32_t moby, uint32_t hit);
static void read_hit(uint32_t moby, uint32_t hit);
static void read_platinum_hit(uint32_t moby, uint32_t hit, int item, int post, float d, uint32_t src);
static int walloping(void);
static openrac_rac2_Hero_TakeDamage g_take_damage;
static void rs_hit(uint32_t moby, uint32_t hit); /* 0.0.84 (runstats.h) */
static void ryno_read(uint32_t victim, uint32_t hit); /* 0.0.92: the RYNO II's ricochet, from the hit read (ryno.h) */
static uint32_t get_hit(uint32_t moby, uint32_t mask, int32_t keep) {
    uint32_t hit;
    hit = g_get_hit_original(moby, mask, keep);
    /* a hit another moby sent: the difficulty's damage (take_damage). 1.0.27: its sender is the impact's +0x20
     * (QueueMobyImpact / moby_queue_hit: source); +0x38 is the moby it is for, which moby_get_hit only answers for
     * when it is this one (Ratchet), so 0.0.6-1.0.26's test of +0x38 never passed and no enemy's damage was raised */
    if (hit && moby == rd32(D->hero + 0x2290u) && in_ram(rd32(hit + 0x20)) && rd32(hit + 0x20) != moby)
        g_enemy_hit = g_now, g_enemy_hit_by = rd32(hit + 0x20);
    if (hit && moby == rd32(D->hero + 0x2290u) && g_take_damage && walloping()) { /* Gold Walloper: hurt, not staggered */
        static uint32_t last;
        static int last_tick = -1;
        float d = rdf(hit + 0x2C);
        if (!keep && (hit != last || last_tick != g_now) && d > 0.0f && d < 100000.0f) g_take_damage((int32_t)(d + 0.5f));
        last = hit, last_tick = g_now;
        return 0;
    }
    /* 1.0.5 (a tester: 10+ Hyper Walloper hits for a CM3 Mutant Firefly): the game's punch never reads the
     * weapon table, it carries 3 at every version (hero_update_state_machine, HERO_STATE_WALLOPER_ATTACK:
     * make_hit_descriptor(.., hero, 0x30000, 3.0f, ..), source class the glove's, 180), so the tiers'
     * damage written to its row did nothing. 1.0.6 (the user): every version's punch carries its row's figure
     * (V1 3, Mega 30, a tier its tier's), before the difficulty's division. */
    /* 1.0.22 (a tester: a Hyper Gold Walloper gained no XP through all of Oozla): the punch names Ratchet as its
     * source, and the game puts a kill down to moby_get_kind_slot(source): for Ratchet (class 0) that is the slot
     * of weapon table record 49 (class 0, not a weapon; the v1.01 boot table), never the Walloper, so SetDeathBits
     * paid the Walloper nothing. The punch is noted for its victim and record_death names the Walloper
     * (posted_credit), as for the mod's own hits. Only at a tier (Hyper and up): below them the game's own
     * versions stay as the game has them. */
    if (hit && tiered(53) && moby != rd32(D->hero + 0x2290u) && rd32(hit + 0x20) == rd32(D->hero + 0x2290u) && rd16(hit + 0x2A) == 180 &&
        (rd32(hit + 0x24) & 0x30000u) == 0x30000u && enemy(moby))
        posted_note(moby, 53);
    if (hit && moby != rd32(D->hero + 0x2290u) && g_table && owns(53) && rd32(hit + 0x20) == rd32(D->hero + 0x2290u) &&
        rd16(hit + 0x2A) == 180 && (rd32(hit + 0x24) & 0x30000u) == 0x30000u && rdf(hit + 0x2C) == 3.0f &&
        rdf(row_of(53) + 0x70) > 0.0f && rdf(row_of(53) + 0x70) < 100000.0f)
        wrf(hit + 0x2C, rdf(row_of(53) + 0x70));
    if (hit && moby != rd32(D->hero + 0x2290u)) rs_hit(moby, hit), hit_divide(moby, hit), read_hit(moby, hit), stun_read(moby, hit), ryno_read(moby, hit);
    /* Tesla Barrier: the hits Ratchet reads while a Platinum one is up (+0x2C their damage) */
    if (hit && g_barrier && moby == rd32(D->hero + 0x2290u) && (g_effective & ~g_fx_off & bit(45))) {
        static uint32_t last_hit_at;
        static int last_tick = -1;
        float d = rdf(hit + 0x2C);
        if ((hit != last_hit_at || last_tick != g_now) && d > 0.0f && d < 100000.0f) {
            g_barrier_tally += d;
        }
        last_hit_at = hit;
        last_tick = g_now;
    }
    if (hit && S.vehicle && in_ram(moby) && rd16(moby + 0xAA) == 0xEEF) {
        float now = rdf(hit + 0x2C);
        if (hit != g_vehicle_entry || now != g_vehicle_written) {
            g_vehicle_entry = hit;
            g_vehicle_written = now * VEHICLE_TAKES;
            wrf(hit + 0x2C, g_vehicle_written);
        }
    }
    return hit;
}

static void oh_reset(void);
static int32_t level_load(int32_t load, int32_t resume) {
    int32_t r = g_load_original(load, resume);
    g_vehicle_at = 0;
    vehicle();
    /* 0.0.99 (the user, 23 Dec: drowned, the health past 80 not full again): every load fills his health (the hero's
     * set-up, health = max), a death's resume too (resume 1, the hero's flush). That isn't a new level, and a death
     * like drowning never takes his health to 0, so the health past 80 is filled here (overhealth.h) */
    oh_reset();
    return r;
}

/* --- the Platinum weapons' effects (0.4.0) ---------------------------------------------------- *
 * NG++'s ways (combat.cpp, perks.cpp, shots.cpp): a hit's weapon is its source moby's class's
 * (kHitSources) or the one in hand; extra hits go through Moby_PostHit's original with the
 * weapon's own request (inside the hit) or a copy of its last one on the game's stack (later,
 * from the hero); a stun is OpenRAC 1.29's moby_status freeze; speeds and fire rates are the
 * weapon's record (weapon_record: +0x50 shot speed, +0x54 shots a second), the record's own value
 * kept and given back. Each weapon's effects can be turned off in its settings. Damage is always the
 * owned version's (NG++'s tier on top, as it scales every hit posted through it). */

typedef struct { uint32_t size; int32_t item, slot, oclass, owner, target; uint32_t serial, flags; float pos[3], dir[3], speed; } pw_shot;
typedef struct { uint32_t size; int32_t item, slot, oclass, owner, target; uint32_t serial, flags; int32_t reason; float pos[3]; } pw_shot_end;
typedef int (*on_fire_fn)(openrac_mod*, void (*)(void*, const pw_shot*), void*);
typedef int (*on_end_fn)(openrac_mod*, void (*)(void*, const pw_shot_end*), void*);
typedef uint32_t (*record_fn)(openrac_mod*, int32_t);
#define OFF_ON_FIRE (uint32_t)offsetof(openrac_api, on_weapon_fire)
#define OFF_ON_END (uint32_t)offsetof(openrac_api, on_shot_end)
#define OFF_RECORD (uint32_t)offsetof(openrac_api, weapon_record)
static record_fn g_record;
static openrac_rac2_Moby_PostHit g_post_original;
static openrac_rac2_Moby_RecordDeath g_death_original;

#define HIT_SOURCE 0x10u
#define HIT_DAMAGE 0x1Cu
#define REQ_BYTES 0x40u
#define SECOND (D == &DISCS[2] ? 50 : 60) /* game ticks a second: PAL runs at 50 */

/* Each Platinum weapon's settings ("<key>_effects_off", "<key>_visuals_off"), by its place in ITEMS. */
static const char* const WEAPON_KEYS[16] = {"lancer", "nuke", "multistar", "hk22", "vaporizer", "megaturret",
    "blitz", "kilonoid", "meteor", "bouncer", "megarocket", "plasma", "tetrabomb", "tankbot", "sheepinator", "tesla"};
/* g_now: game ticks (declared with pad) */

/* A Platinum weapon whose effects the player hasn't turned off. */
static int g_ice; /* item 29 is NG++'s Ice Gun (its tiers with the Ice Gun setting): Platinum's look, no effect */
static int fx(int item) { return item >= 0 && item < 64 && !(item == 29 && g_ice) && (g_effective & ~g_fx_off & bit(item)); }

/* Moby slots and their mobys. */
static uint32_t moby_base(void) { return rd32(R(D->mobys)); }
static uint32_t moby_end(void) { return rd32(R(D->mobys) + 8u); }
static uint32_t hero_moby(void) { return rd32(D->hero + 0x2290u); }
static int live(uint32_t m) { return in_ram(m) && rd8(m + 0x20) < 0x80; }
#include "crystals.h"
static int enemy(uint32_t m) {
    uint32_t info;
    if (!live(m) || m == hero_moby()) return 0;
    info = rd32(m + 0x24u);
    return in_ram(info) && (int16_t)rd16(info + 0x46u) == 5;
}
static float dist2(uint32_t m, const float* p) {
    float x = rdf(m + 0x10) - p[0], y = rdf(m + 0x14) - p[1], z = rdf(m + 0x18) - p[2];
    return x * x + y * y + z * z;
}
/* A boss of the level (NG++'s kBossClasses) alive within 80 units: taken as its health bar shown. */
static const int16_t BOSSES[] = {2644, 2701, 2702, 2552, 2628, 3210, 3679, 3973, 2874, 3402, 4785, 3961, 3145, 3806, 3967, 4623, 4576};
static int g_boss_tick = -1, g_boss_near;
static int boss_near(void) {
    uint32_t m, end = moby_end();
    float p[3];
    unsigned k;
    if (g_boss_tick == g_now) return g_boss_near;
    g_boss_tick = g_now, g_boss_near = 0;
    p[0] = rdf(D->hero + 0x80), p[1] = rdf(D->hero + 0x84), p[2] = rdf(D->hero + 0x88);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !g_boss_near; m += 0x100u) {
        int c = rd16(m + 0xAA);
        for (k = 0; k < sizeof BOSSES / sizeof BOSSES[0]; k++)
            if (BOSSES[k] == c && live(m) && dist2(m, p) < 80.0f * 80.0f) g_boss_near = 1;
    }
    return g_boss_near;
}
/* The game's own stun: an enemy reads its hits in moby_apply_damage_to_object (func_002B0ED8, boot code
 * copied into each level), which picks a reaction from the damage against its health - and always the
 * flinch (2) when the hit's source (message +0x20) is the wrench (class 71), unless the enemy is set
 * against it (bosses). stun() marks the enemy; the next hit message it reads (Moby_GetHitMessage)
 * gets the wrench as its source. A stun lasts the enemy's own flinch; one already flinching takes a
 * new one only once its animation is done (the game's rule), so steady hits lock it. */
#define STUNS 24
static uint32_t g_stun[STUNS];
static int g_stun_until[STUNS];
static uint32_t g_wrench;
static int g_wrench_tick = -1;
static void stun(uint32_t m) {
    int i, j = 0;
    for (i = 0; i < STUNS; i++) {
        if (g_stun[i] == m) { j = i; break; }
        if (g_stun_until[i] - g_stun_until[j] < 0) j = i; /* the oldest */
    }
    g_stun[j] = m;
    g_stun_until[j] = g_now + 3;
}
static uint32_t wrench(void) {
    uint32_t m, end;
    if (g_wrench_tick == g_now) return g_wrench;
    g_wrench_tick = g_now;
    if (g_wrench && live(g_wrench) && rd16(g_wrench + 0xAA) == 71) return g_wrench;
    g_wrench = 0;
    for (m = moby_base(), end = moby_end(); in_ram(m) && m + 0x100u <= end && !g_wrench; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 71) g_wrench = m;
    return g_wrench;
}
static void stun_read(uint32_t moby, uint32_t hit) {
    int i;
    for (i = 0; i < STUNS; i++)
        if (g_stun[i] == moby && g_stun_until[i] - g_now >= 0) {
            uint32_t w = wrench();
            g_stun[i] = 0;
            if (w) wr32(hit + 0x20, w);
            return;
        }
}

/* The weapon a hit is from: its source's class's (NG++'s kHitSources), else the one in hand. */
static const uint16_t SOURCES[][2] = {{1490, 30}, {3077, 30}, {1489, 26}, {2801, 26}, {1481, 29}, {4406, 29},
    {1486, 24}, {1497, 24}, {3329, 24}, {1498, 27}, {3300, 42}, {3684, 37}, {3070, 42}, {3301, 42},
    {3790, 37}, {3755, 32}, {2652, 45}, {4498, 45}, {3146, 28}, {4966, 41}, {4967, 41}, {2661, 41}, {3162, 41}, {2818, 31}, {3250, 31}, {3209, 30}, {3319, 23},
    {172, 14}, {177, 18}, {203, 17}, {180, 53}, {121, 12}, {192, 12}, {3799, 44}};
static int turret_missile(uint32_t src);
static uint32_t g_ct_m; /* 0.0.85: the Clank Shocker's turret (shocker.h): its hits are the Shocker's */
static int hit_item(uint32_t request) {
    uint32_t src = rd32(request + HIT_SOURCE);
    unsigned i;
    if (g_ct_m && src == g_ct_m) return 9;
    if (in_ram(src)) {
        int c = rd16(src + 0xAA);
        for (i = 0; i < sizeof SOURCES / sizeof SOURCES[0]; i++)
            if (SOURCES[i][0] == c) return SOURCES[i][1];
        if (turret_missile(src)) return 41;
    }
    return (int32_t)rd32(D->hero + 0x1248u);
}

/* Each weapon's last request, for hits posted later. */
static uint8_t g_req[64][REQ_BYTES];
static uint64_t g_have_req;
static int g_posting; /* the mod's own hits: no effects from them */
/* 1.0.5: mobys the game's own hits can't reach are left out of the mod's later hits:
 * - one flagged as having a health record (+0x34 & 0x20) whose record isn't set yet;
 * - one hidden (+0x34 & 1). PAL Yeedil's crash (28 Dec, read at 0x3F800011): a Megacorp trooper broken
 *   apart (trooper_destroy_parts: hidden, collision 0, its torso part deleted and +0x254 cleared) still
 *   reads hits; the Mini-Nuke field's next one staggered it, and trooper_play_anim_with_torso started
 *   the animation on the torso it no longer had (moby 0: anim_start_blended wrote 1.0f over address
 *   0x48, then read through it). */
static uint32_t ryno_info(uint32_t m);
/* 1.0.5: whose the mod's later hits were, for the kill's XP. They come from Ratchet himself (the source the hit
 * names), and the game puts a kill down to its last hitter's weapon (moby_get_kind_slot, as the hit is read:
 * the TargetInfo's +0x17), which for Ratchet is none (0xFF): so a kill a Platinum or Gold effect finished gave
 * its weapon no XP at all (SetDeathBits pays weapon XP only for a kind below 0xFF). record_death names it. */
#define POSTED 32
static uint32_t g_posted[POSTED][3]; /* victim, item, tick */
static int g_posted_next;
static void posted_note(uint32_t victim, int item) {
    int i;
    for (i = 0; i < POSTED && g_posted[i][0] != victim; i++) {}
    if (i == POSTED) i = g_posted_next++ % POSTED;
    g_posted[i][0] = victim, g_posted[i][1] = (uint32_t)item, g_posted[i][2] = (uint32_t)g_now;
}
static void posted_credit(uint32_t moby) { /* before the game's SetDeathBits */
    uint32_t info = ryno_info(moby);
    int i;
    /* the last hitter Ratchet himself: the game's kind is none (0xFF) or record 49's slot (1.0.22), never a weapon */
    if (!info || rd32(info + 0x18) != hero_moby()) return;
    for (i = 0; i < POSTED; i++)
        if (g_posted[i][0] == moby && g_now - (int)g_posted[i][2] <= 300 && g_posted[i][1] < 64u) {
            wr8(info + 0x17, (uint8_t)g_posted[i][1]);
            g_posted[i][0] = 0;
            return;
        }
}
static void post_later(int item, uint32_t victim, float damage) {
    openrac_gaddr saved = 0, room;
    uint32_t k;
    int own = item;
    if (!(g_have_req & bit(item))) { /* none of its own yet: any weapon's will do as a form */
        int k2;
        for (k2 = 0; k2 < 64 && !(g_have_req & bit(k2)); k2++) {}
        if (k2 == 64) return;
        item = k2;
    }
    if (damage <= 0.0f || !enemy(victim) || (rd16(victim + 0x34) & 1) || ((rd16(victim + 0x34) & 0x20) && !ryno_info(victim))) return;
    room = g_api->stack_push(REQ_BYTES, &saved);
    for (k = 0; k < REQ_BYTES; k++) *(volatile uint8_t*)(g_api->memory + room + k) = g_req[item][k];
    wrf(room + HIT_DAMAGE, damage);
    wr32(room + HIT_SOURCE, hero_moby());
    g_posting++;
    post_scaled(victim, room);
    g_posting--;
    g_api->stack_pop(saved);
    posted_note(victim, own);
}
static float req_damage(int item) {
    uint32_t k = 0;
    float f;
    uint8_t* b = (uint8_t*)&f;
    for (k = 0; k < 4; k++) b[k] = g_req[item][HIT_DAMAGE + k];
    return f;
}
/* Every enemy within `r` of `p` (but `skip`) hit by `item` for `damage`. */
static void burst(int item, const float* p, float r, float damage, uint32_t skip) {
    uint32_t m, end = moby_end();
    int n = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && n < 24; m += 0x100u)
        if (m != skip && enemy(m) && dist2(m, p) <= r * r) {
            post_later(item, m, damage);
            n++;
        }
}

/* Kilonoid: +2% for every Kilonoid hit the same enemy has taken (at most +100%), added to NG++'s tier
 * factor. Counted per enemy (by moby and class), with no time limit; cleared when it dies. */
#define MARKS 64
static uint32_t g_mark[MARKS][2]; /* victim, class << 16 | hits */
static int mark_at(uint32_t victim) {
    int i;
    for (i = 0; i < MARKS; i++)
        if (g_mark[i][0] == victim && (g_mark[i][1] >> 16) == rd16(victim + 0xAA)) return i;
    return -1;
}
static int kilonoid_marks(uint32_t victim) {
    int i = mark_at(victim);
    return i < 0 ? 0 : (int)(g_mark[i][1] & 0xFFFFu);
}
static void kilonoid_mark(uint32_t victim) {
    int i = mark_at(victim), k;
    if (i < 0) {
        for (i = 0, k = 1; k < MARKS; k++) /* a free one, else the one with fewest hits */
            if (!g_mark[i][0]) break;
            else if (!g_mark[k][0] || (g_mark[k][1] & 0xFFFFu) < (g_mark[i][1] & 0xFFFFu)) i = k;
        g_mark[i][0] = victim;
        g_mark[i][1] = (uint32_t)rd16(victim + 0xAA) << 16;
    }
    if ((g_mark[i][1] & 0xFFFFu) < 50u) g_mark[i][1]++;
}
static void kilonoid_clear(uint32_t victim) {
    int i = mark_at(victim);
    if (i >= 0) g_mark[i][0] = 0;
}

/* The weapon that last hit each enemy (for its death). */
#define LAST 32
static uint32_t g_last[LAST][4]; /* victim, item, tick, source */
static int g_last_next;
static void last_hit(uint32_t victim, int item, uint32_t src) {
    int i;
    for (i = 0; i < LAST && g_last[i][0] != victim; i++) {}
    if (i == LAST) i = g_last_next++ % LAST;
    g_last[i][0] = victim;
    g_last[i][1] = (uint32_t)item;
    g_last[i][2] = (uint32_t)g_now;
    g_last[i][3] = src;
}
/* Whether `item` hit `victim` within the last `ticks`. */
static int hit_lately(uint32_t victim, int item, int ticks) {
    int i;
    for (i = 0; i < LAST; i++)
        if (g_last[i][0] == victim && (int)g_last[i][1] == item && g_now - (int)g_last[i][2] <= ticks) return 1;
    return 0;
}

/* A hit as an enemy reads it (Moby_GetHitMessage: +0x20 the source, +0x2C the damage, after NG++).
 * The Heavy Lancer's (shot class 3209), Vaporizer's and Kilonoid's hits don't reach post_hit (0.6.3's
 * log: "not seen by post_hit"), so NG++ never scales them either; their effects are here. Each
 * message once (an enemy can read one more than once). */
static int item_of_source(uint32_t src) {
    unsigned i;
    int k;
    if (g_ct_m && src == g_ct_m) return 9; /* 0.0.85 */
    for (k = 0; k < 2 && in_ram(src); k++, src = rd32(src + 0xB8)) { /* the source, then its owner */
        int c = rd16(src + 0xAA);
        for (i = 0; i < sizeof SOURCES / sizeof SOURCES[0]; i++)
            if (SOURCES[i][0] == c) return SOURCES[i][1];
    }
    return (int32_t)rd32(D->hero + 0x1248u);
}
/* Heavy Lancer: its 1st, 6th, 11th... hit on an enemy pushes it 2 units away from Ratchet (level
 * ground only: over 4 ticks, a step the level's walls block is left out). */
static float sqrtf_(float x);
#define PUSHES 16
static uint32_t g_lancer_hits[PUSHES][2]; /* enemy, hits */
static uint32_t g_push[PUSHES];
static float g_push_step[PUSHES][2];
static int g_push_left[PUSHES];
static void lancer_push(uint32_t e) {
    int i, k = 0;
    float dx, dy, l;
    for (i = 0; i < PUSHES && g_lancer_hits[i][0] != e; i++) {}
    if (i == PUSHES) {
        for (i = 0; i < PUSHES && g_lancer_hits[i][0] && enemy(g_lancer_hits[i][0]); i++) {}
        if (i == PUSHES) i = 0;
        g_lancer_hits[i][0] = e, g_lancer_hits[i][1] = 0;
    }
    if (g_lancer_hits[i][1]++ % 5) return; /* the first hit, then every fifth */
    if (rd16(e + 0xAA) == 3927) return;   /* not Grelbin's Leviathans (moving them breaks them) */
    dx = rdf(e + 0x10) - rdf(D->hero + 0x80);
    dy = rdf(e + 0x14) - rdf(D->hero + 0x84);
    l = sqrtf_(dx * dx + dy * dy);
    if (l < 0.01f) return;
    for (i = 0; i < PUSHES; i++) {
        if (g_push[i] == e) { k = i; break; }
        if (!g_push_left[i]) k = i;
    }
    g_push[k] = e, g_push_left[k] = 4;
    g_push_step[k][0] = dx / l * 0.5f, g_push_step[k][1] = dy / l * 0.5f;
}
static int level_blocked(const float* a, const float* b);
static void pushes_tick(void) {
    int i;
    for (i = 0; i < PUSHES; i++) {
        uint32_t e = g_push[i];
        float from[3], to[3];
        if (!g_push_left[i]) continue;
        g_push_left[i]--;
        if (!enemy(e)) { g_push_left[i] = 0; continue; }
        from[0] = rdf(e + 0x10), from[1] = rdf(e + 0x14), from[2] = rdf(e + 0x18) + 0.5f;
        to[0] = from[0] + g_push_step[i][0], to[1] = from[1] + g_push_step[i][1], to[2] = from[2];
        if (level_blocked(from, to)) {
            g_push_left[i] = 0;
            continue;
        }
        wrf(e + 0x10, to[0]), wrf(e + 0x14, to[1]);
    }
}
/* Black Sheepinator: an enemy a Dark Sheep's explosion hurts (moby_explode_and_hurt_nearby: the
 * sheep, class 3760, the hit's source) takes 30% more from every other hit for 15 s. */
#define SHEEP_HURT 16
static uint32_t g_sheep_hurt[SHEEP_HURT];
static int g_sheep_hurt_until[SHEEP_HURT];
static int sheep_hurt(uint32_t e) {
    int i;
    for (i = 0; i < SHEEP_HURT; i++)
        if (g_sheep_hurt[i] == e && g_sheep_hurt_until[i] - g_now > 0) return 1;
    return 0;
}
static void sheep_hurt_mark(uint32_t e) {
    int i, k = 0;
    for (i = 0; i < SHEEP_HURT; i++) {
        if (g_sheep_hurt[i] == e) { k = i; break; }
        if (g_sheep_hurt_until[i] - g_sheep_hurt_until[k] < 0) k = i; /* else the one ending first */
    }
    g_sheep_hurt[k] = e;
    g_sheep_hurt_until[k] = g_now + 15 * SECOND;
}
static int vmarks(uint32_t e);
static void vmark(uint32_t e);
static int xbomb_kind(uint32_t m);
static int wboosts(void);
static uint32_t g_vmissile;
static float g_vmissile_at[3];
/* 1.0.2 (the user: the regular Clank Zapper never gains XP): an enemy's kill credit is its health record's +0x17,
 * set when a new attacker hits it (moby_update_aim_target_strength: +0x18 the attacker, +0x17
 * moby_get_kind_slot of it). The Zapper's beam (3800/601) is Ratchet's, so moby_get_kind_slot gives the weapon in
 * his hand, and the Shocker turret's gives the Miniturret (41). An enemy whose last attacker is one of those gets
 * the Clank Zapper (9) back as its credit, each game tick, so its kill's XP goes to the Zapper. */
#define ZAP_MAX 16
static uint32_t g_zap[ZAP_MAX][2]; /* the enemy, the source */
static int g_zap_at[ZAP_MAX], g_zap_next;
static uint32_t ryno_info(uint32_t m);
static void zap_note(uint32_t moby, uint32_t src) {
    int i, c = in_ram(src) ? rd16(src + 0xAA) : -1;
    if (!(c == 3800 || c == 601 || (g_ct_m && src == g_ct_m))) return;
    for (i = 0; i < ZAP_MAX && !(g_zap[i][0] == moby && g_zap[i][1] == src); i++) {}
    if (i == ZAP_MAX) i = g_zap_next++ % ZAP_MAX;
    g_zap[i][0] = moby, g_zap[i][1] = src, g_zap_at[i] = g_now;
}
static void zap_credit(void) {
    int i;
    for (i = 0; i < ZAP_MAX; i++) {
        uint32_t info;
        if (!g_zap[i][0]) continue;
        if (g_now - g_zap_at[i] > 600 || !in_ram(g_zap[i][0])) { g_zap[i][0] = 0; continue; }
        if ((info = ryno_info(g_zap[i][0])) && rd32(info + 0x18) == g_zap[i][1] && rd8(info + 0x17) != 9) wr8(info + 0x17, 9);
    }
}
static void read_hit(uint32_t moby, uint32_t hit) {
    static uint32_t seen[16][2];
    static int seen_at[16], seen_next;
    uint32_t src = rd32(hit + 0x20);
    float d = rdf(hit + 0x2C);
    int item, k, post;
    if (enemy(moby) && d > 0.0f) zap_note(moby, src);
    if (!g_effective || !enemy(moby) || !(d > 0.0f && d < 100000.0f)) return;
    for (k = 0; k < 16; k++)
        if (seen[k][0] == hit && seen[k][1] == moby && g_now - seen_at[k] <= 1) return;
    k = seen_next++ % 16;
    seen[k][0] = hit, seen[k][1] = moby, seen_at[k] = g_now;
    if (in_ram(src) && rd16(src + 0xAA) == 3760) { /* a Dark Sheep's explosion */
        if (fx(16)) sheep_hurt_mark(moby);
        return;
    }
    item = item_of_source(src);
    post = hit_lately(moby, item, 1);
    if (item >= 0 && item < 64 && (g_effective & bit(item))) read_platinum_hit(moby, hit, item, post, d, src);
    if (sheep_hurt(moby)) wrf(hit + 0x2C, rdf(hit + 0x2C) * 1.3f);
    { /* the mod's bombs: a Gold bomb's extra at half, the Visibomb's blast's own hits nothing (the mod's are the blast) */
        int kind = xbomb_kind(src);
        if (kind == 0) wrf(hit + 0x2C, rdf(hit + 0x2C) * 0.5f);
        if (kind == 1) { wrf(hit + 0x2C, 0.0f); return; }
    }
    if (item == 53 && fx(53)) wrf(hit + 0x2C, rdf(hit + 0x2C) * (1.0f + 0.1f * (float)wboosts()));
    if (fx(14)) { /* Gold Visibomb: a direct hit marks; each mark 20% more from every hit */
        int n = vmarks(moby);
        if (n) wrf(hit + 0x2C, rdf(hit + 0x2C) * (1.0f + 0.2f * (float)n));
        if (in_ram(src) && rd16(src + 0xAA) == 172 && dist2(moby, g_vmissile_at) < 4.0f) vmark(moby);
    }
}
static void read_platinum_hit(uint32_t moby, uint32_t hit, int item, int post, float d, uint32_t src) {
    if (item == 30 && fx(30)) { /* only a hit from a Lancer shot (not one put down to the weapon in hand) */
        int c = in_ram(src) ? rd16(src + 0xAA) : -1;
        if (c == 1490 || c == 3077 || c == 3209) lancer_push(moby);
        else {
            static int logged[4], n;
            int k;
            for (k = 0; k < n && logged[k] != c; k++) {}
            if (k == n && n < 4) {
                char b[48];
                int m = 0;
                const char* q;
                logged[n++] = c;
                for (q = "Lancer push skipped: hit source class "; *q; q++) b[m++] = *q;
                put_int(b, &m, c);
                b[m] = 0;
                log_(b, 0);
            }
        }
    }
    /* 0.0.64 (the user, 17 Dec): the Platinum Vaporizer's +25% is gone, moved into its Hyper tier as flat damage
     * (tiers.h tier_damage); its Platinum effect is the burst (vapor_burst) */
    if (item == 31 && fx(31)) { /* +2% a hit on that enemy (its own count, at most +100%) added to NG++'s tier */
        int n = kilonoid_marks(moby);
        if (n > 0) {
            float t = post ? ngpp_tier(31) : 1.0f;
            wrf(hit + 0x2C, d * (t + 0.02f * (float)n) / t);
        }
        kilonoid_mark(moby);
    }
    if (!post && (item == 30 || item == 23 || item == 31 || item == 12 || item == 53 || item == 14)) last_hit(moby, item, src);
}

/* Kilonoid fire rate: each drone (class 2818, kilonoid_fire_shot L00_003D40D8: pvars +0x28 its
 * target, f32 +0x3C its cooldown, 1/rate + up to 0.17 s as it fires) counts down 2% faster for every
 * Kilonoid hit its target has taken (at most 100%: twice as fast). */
static uint32_t g_drone[8];
static float g_drone_cool[8];
static void drones_tick(void) {
    uint32_t m, end = moby_end(), pv, t;
    int k, f;
    float now, b;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2818 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (k = 0, f = -1; k < 8; k++) {
            if (g_drone[k] == m) { f = k; break; }
            if (f < 0 && !(g_drone[k] && live(g_drone[k]) && rd16(g_drone[k] + 0xAA) == 2818)) f = k;
        }
        if (f < 0) continue;
        if (g_drone[f] != m) g_drone[f] = m, g_drone_cool[f] = 0.0f;
        now = rdf(pv + 0x3C);
        t = rd32(pv + 0x28);
        b = in_ram(t) ? 0.02f * (float)kilonoid_marks(t) : 0.0f;
        if (b > 0.0f && now > 0.0f && now < g_drone_cool[f]) {
            now -= (g_drone_cool[f] - now) * b;
            wrf(pv + 0x3C, now > 0.0f ? now : 0.0f);
        }
        g_drone_cool[f] = now > 0.0f ? now : 0.0f;
    }
}

/* Plasma Storm: its orb (class 2473, UpdateMovingEffectState, L00_003B9CB8) flies (phase 0/1) and
 * each tick sends an arc (spark_spawn_orbiting_record, func_L00_003BB8B8) at each enemy within 15
 * units its tracker (pair_is_owner_key_free: the orb and that enemy, 120 ticks) hasn't had yet, 15 at
 * most; then fades (2, 40 ticks; its arcs still fly and hit). As a Platinum one's flight ends the
 * mod sends one more arc at every enemy within 15 units, the tracker passed over. */
static const uint32_t ORBIT_NTSC[31] = {0x3BB8B8, 0x3B7870, 0x3C7E50, 0x3CD198, 0x3E9278, 0x3D43B0, 0x4065D0, 0x3B17A0, 0x3D5578, 0x3C3680, 0x3D48D8, 0x3D2FA0, 0x3C6E18, 0x3C9560, 0x3CD218, 0x3D94B0, 0x3B9C00, 0x3CA780, 0x3DCF48, 0x3C1E78, 0x3DE058, 0, 0x3C7958, 0x3CF658, 0x3AF150, 0x3CD050, 0x3B9600, 0, 0, 0, 0x3C1E58};
static const uint32_t ORBIT_NTSC2[31] = {0x3BCD00, 0x3B8C78, 0x3C93A8, 0x3CE7A0, 0x3EA730, 0x3D5898, 0x407B20, 0x3B2A88, 0x3D69D0, 0x3C4AB8, 0x3D5DC0, 0x3D44A8, 0x3C81B8, 0x3CAA20, 0x3CE6E8, 0x3DA9A0, 0x3BB048, 0x3CBD08, 0x3DE380, 0x3C30B0, 0x3DF538, 0, 0x3C8DA0, 0x3D0AA0, 0x3B0590, 0x3CE538, 0x3BAAC8, 0, 0, 0, 0x3C23E0};
static const uint32_t ORBIT_PAL[31] = {0x3BF548, 0x3BB3F8, 0x3CBCE8, 0x3D12F0, 0x3ED1E8, 0x3D8118, 0x40A440, 0x3B5280, 0x3D9628, 0x3C7628, 0x3D8650, 0x3D6C70, 0x3CAB50, 0x3CD250, 0x3D1098, 0x3DD2C0, 0x3BD840, 0x3CEA60, 0x3E0BA8, 0x3C5C08, 0x3E1FE0, 0, 0x3CB620, 0x3D33E0, 0x3B2CA8, 0x3D0D08, 0x3BD308, 0, 0, 0, 0x3C5D10};
static void arc_to(uint32_t orb, uint32_t target) {
    const uint32_t* t = D == &DISCS[2] ? ORBIT_PAL : D == &DISCS[1] ? ORBIT_NTSC2 : ORBIT_NTSC;
    int level = g_api->loaded_level();
    typedef void (*arc_fn)(uint32_t, uint32_t, int32_t);
    arc_fn f;
    if (level < 0 || level > 30 || !t[level] || !(f = (arc_fn)g_api->function_at(t[level]))) return;
    f(orb, target, 10);
}
#define PLASMA 8
static uint32_t g_plasma[PLASMA];
static uint8_t g_plasma_state[PLASMA];
static void plasma_tick(void) {
    uint32_t m, end = moby_end();
    int i, j;
    for (i = 0; i < PLASMA; i++) {
        uint8_t st;
        if (!g_plasma[i]) continue;
        if (!live(g_plasma[i]) || rd16(g_plasma[i] + 0xAA) != 2473) { g_plasma[i] = 0; continue; }
        st = rd8(g_plasma[i] + 0x20);
        if (st == 2 && g_plasma_state[i] < 2) {
            float p[3];
            uint32_t t, e2 = moby_end();
            int n = 0;
            p[0] = rdf(g_plasma[i] + 0x10); p[1] = rdf(g_plasma[i] + 0x14); p[2] = rdf(g_plasma[i] + 0x18);
            for (t = moby_base(); in_ram(t) && t + 0x100u <= e2 && n < 15; t += 0x100u)
                if (enemy(t) && dist2(t, p) <= 225.0f) arc_to(g_plasma[i], t), n++;
        }
        g_plasma_state[i] = st;
    }
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2473) continue;
        for (i = 0, j = -1; i < PLASMA && g_plasma[i] != m; i++)
            if (!g_plasma[i] && j < 0) j = i;
        if (i == PLASMA && j >= 0) g_plasma[j] = m, g_plasma_state[j] = rd8(m + 0x20);
    }
}

/* Blitz Cannon: +20% fire rate for 4 s a kill, each its own. Mini-Nuke: its fields. */
#define BOOSTS 15 /* 1 + 0.2 x 15: at most 4x the fire rate */
#define BOOST_TIME (20 * SECOND) /* each boost lasts 20 s, all restarted on a weapon swap */
static int g_boost[BOOSTS];
static void blitz_boost(void) { /* a new boost; with all in use the one ending first is renewed */
    int i, k = 0;
    for (i = 0; i < BOOSTS; i++)
        if (g_boost[i] - g_boost[k] < 0) k = i;
    g_boost[k] = g_now + BOOST_TIME;
}
static int g_blitz_boss_tick = -1;
static uint32_t g_rand = 0x2545F491u;
static int chance(int percent) {
    g_rand = g_rand * 1664525u + 1013904223u + (uint32_t)g_now;
    return (int)((g_rand >> 16) % 100u) < percent;
}
#define FIELDS 4
static float g_field[FIELDS][4]; /* x y z, ticks left */
/* Mini-Nuke: where it goes off (its blast, class 3078, mini_nuke_blast_create; or its shot's end), an
 * invisible field as wide as the blast itself: each second for 4 s every enemy in it takes 5% of the blast's
 * damage (its last hit's, before NG++; else the record's +0x70). 1.0.5 (the user): 6 units, the blast's own
 * reach (blast_update: coll_process_hit out to (1 - timer/20) x 6 over its 20 ticks), was 40. */
#define FIELD_RADIUS 6.0f
static void field_at(const float* p) {
    int i;
    for (i = 0; i < FIELDS; i++) /* the same blast seen twice (its moby and its shot's end) */
        if (g_field[i][3] > (float)(4 * SECOND - 20) && (g_field[i][0] - p[0]) * (g_field[i][0] - p[0]) +
            (g_field[i][1] - p[1]) * (g_field[i][1] - p[1]) + (g_field[i][2] - p[2]) * (g_field[i][2] - p[2]) < 100.0f) return;
    for (i = 0; i < FIELDS && g_field[i][3] > 0.0f; i++) {}
    if (i == FIELDS) return;
    g_field[i][0] = p[0]; g_field[i][1] = p[1]; g_field[i][2] = p[2];
    g_field[i][3] = (float)(4 * SECOND);
}
static float field_damage(void) {
    uint32_t rec;
    if (g_have_req & bit(42)) return req_damage(42) * 0.05f;
    rec = g_record ? g_record(g_mod, 42) : 0;
    return in_ram(rec) ? rdf(rec + 0x70) * 0.05f : 0.0f;
}
/* Its bombs: class 3300 (gravity_bomb_projectile_update L00_003EE920; the Gravity Bomb / Mini-Nuke
 * item 42): in state 2 it calls blast_spawn and deletes itself in the same update, so one gone from
 * the list went off where it was last seen. */
#define NUKES 8
static uint32_t g_nuke[NUKES];
static float g_nuke_at[NUKES][3];
static void nukes_tick(void) {
    uint32_t m, end = moby_end();
    int i, k;
    for (i = 0; i < NUKES; i++)
        if (g_nuke[i] && !(live(g_nuke[i]) && rd16(g_nuke[i] + 0xAA) == 3300)) {
            field_at(g_nuke_at[i]);
            g_nuke[i] = 0;
        }
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int f = -1;
        if (!live(m) || rd16(m + 0xAA) != 3300) continue;
        for (i = 0; i < NUKES && g_nuke[i] != m; i++) if (!g_nuke[i] && f < 0) f = i;
        if (i == NUKES) { if (f < 0) continue; i = f; g_nuke[i] = m; }
        for (k = 0; k < 3; k++) g_nuke_at[i][k] = rdf(m + 0x10 + 4u * (uint32_t)k);
    }
}
static uint32_t g_blast_seen[4];
static void blasts_tick(void) {
    uint32_t m, end = moby_end();
    int i;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 3078) continue;
        for (i = 0; i < 4 && g_blast_seen[i] != m; i++) {}
        if (i < 4) continue;
        for (i = 0; i < 3; i++) g_blast_seen[i] = g_blast_seen[i + 1];
        g_blast_seen[3] = m;
        {
            float p[3];
            p[0] = rdf(m + 0x10); p[1] = rdf(m + 0x14); p[2] = rdf(m + 0x18);
            field_at(p);
        }
    }
    for (i = 0; i < 4; i++) if (g_blast_seen[i] && !(live(g_blast_seen[i]) && rd16(g_blast_seen[i] + 0xAA) == 3078)) g_blast_seen[i] = 0;
}

static void turrets_tick(void);
static void tankbot_tick(void);
static int g_timer_shown = -1;
static void rings_tick(void);
static uint32_t nearest_live(const float* p, float r);
static void mines_tick(void);
static void missiles_tick(void);
static void bombs_tick(void);
/* The Tesla Barrier's own tendril (lightning_arc_spawn, func_L00_00412FF8: class 4501, from Ratchet to
 * its target; its hit when it lands is the barrier's). The game keeps four arc shapes (it counts them
 * mod 4), so the mod sends four at a time, 8 ticks apart; their own hits are dropped in post_hit (the
 * damage is the mod's). */
static const uint32_t ARC_NTSC[31] = {0x412FF8, 0x415418, 0x43E4A0, 0x423C18, 0x455600, 0x429538, 0x4625C0, 0x40D170, 0x42CF80, 0x420488, 0x42A4D8, 0x473190, 0x425510, 0x423700, 0x4311A0, 0x42CCB8, 0x41D348, 0x41D100, 0x43CDF8, 0x41F3C8, 0x43D898, 0, 0x414A20, 0x424540, 0x3F3800, 0x41BAD0, 0x4060D0, 0, 0, 0, 0x4138C8};
static const uint32_t ARC_NTSC2[31] = {0x4144F8, 0x416998, 0x43FCE8, 0x4252F0, 0x456DB0, 0x42B2C0, 0x463BD8, 0x40E520, 0x42E5E8, 0x421988, 0x42C218, 0x474C48, 0x426978, 0x424BD8, 0x432780, 0x42E260, 0x41E780, 0x41E790, 0x43E2E8, 0x4206F8, 0x43EE30, 0, 0x415F20, 0x425A40, 0x3F4CF8, 0x41D070, 0x407670, 0, 0, 0, 0x413F48};
static const uint32_t ARC_PAL[31] = {0x417ED0, 0x41A8A8, 0x443F08, 0x429150, 0x45B210, 0x42F0C0, 0x467940, 0x412078, 0x432770, 0x425BE8, 0x430258, 0x479570, 0x42A9C8, 0x428778, 0x436B58, 0x432010, 0x422718, 0x422920, 0x442200, 0x424A88, 0x443240, 0, 0x4199B8, 0x429920, 0x3F8398, 0x420B28, 0x40B0D8, 0, 0, 0, 0x418C08};
#define ARCQ 20
static uint32_t g_arc_queue[ARCQ], g_arc_sent[16];
static int g_arc_n, g_arc_wave, g_arc_until[16];
static int my_arc(uint32_t m) {
    int i;
    for (i = 0; i < 16; i++) if (m && g_arc_sent[i] == m && g_arc_until[i] - g_now > 0) return 1;
    return 0;
}
static void arcs_tick(void) {
    const uint32_t* t = D == &DISCS[2] ? ARC_PAL : D == &DISCS[1] ? ARC_NTSC2 : ARC_NTSC;
    int level = g_api->loaded_level(), k, i, j;
    typedef uint32_t (*arc_fn)(uint32_t, uint32_t);
    arc_fn f;
    if (!g_arc_n || g_now - g_arc_wave < 8) return;
    g_arc_wave = g_now;
    if (level < 0 || level > 30 || !t[level] || !(f = (arc_fn)g_api->function_at(t[level]))) { g_arc_n = 0; return; }
    for (k = 0; k < 4 && g_arc_n; k++) {
        uint32_t target = g_arc_queue[--g_arc_n], a;
        if (!live(target)) continue;
        a = f(target, 0);
        for (i = 0, j = 0; i < 16; i++) if (g_arc_until[i] - g_arc_until[j] < 0) j = i; /* the oldest */
        if (a) g_arc_sent[j] = a, g_arc_until[j] = g_now + 180;
    }
}
/* Tesla Barrier (classes 2652 / 4498, tesla_barrier_update, L00_003C3D90): while a Platinum one is
 * up, the damage of every hit on Ratchet and of its own arcs is added up; when it goes, every enemy
 * within 25 units is hit for 30% of that and gets the barrier's own tendril. Its colour (pvars +8, tweened by the game each tick
 * from the level's g_tesla_barrier_alt_color_a/b to its timer, 4498's; then given to its particles
 * and its sphere) comes from two words of the level's data: the mod finds them by the colour the
 * barrier shows and gives them purple ones. */
static uint32_t g_barrier;
static float g_barrier_tally;
static uint32_t g_tesla_col_at, g_tesla_col_was[2];
static int g_tesla_col_level = -2;
static int barrier_class(uint32_t m) { int k = rd16(m + 0xAA); return k == 4498 || k == 2652; }
static void barrier_colours(uint32_t b) {
    uint32_t pv = rd32(b + 0x68), col, base, a;
    int level = g_api->loaded_level();
    if (!in_ram(pv)) return;
    if (level != g_tesla_col_level) g_tesla_col_level = level, g_tesla_col_at = 0;
    if (g_look_off & bit(45)) {
        if (g_tesla_col_at) wr32(g_tesla_col_at, g_tesla_col_was[0]), wr32(g_tesla_col_at + 4, g_tesla_col_was[1]), g_tesla_col_at = 0;
        return;
    }
    if (g_tesla_col_at) return;
    col = rd32(pv + 8); /* this tick's colour: one of the two at either end of its time */
    base = g_api->relocate_level_data(level, 0x1AE000u);
    for (a = base; in_ram(base) && a < base + 0x8000u; a += 4) {
        uint32_t w0 = rd32(a), w1 = rd32(a + 4);
        if ((w0 == col || w1 == col) && w0 != w1 && (w0 >> 24) == (w1 >> 24) && (w0 & 0xFFFFFF) && (w1 & 0xFFFFFF)) {
            g_tesla_col_at = a;
            g_tesla_col_was[0] = w0;
            g_tesla_col_was[1] = w1;
            /* purple of the same strength (PS2 colour: 0xAABBGGRR) */
            wr32(a, (w0 & 0xFF000000u) | 0x00A01050u);
            wr32(a + 4, (w1 & 0xFF000000u) | 0x00701038u);
            return;
        }
    }
}
static void barrier_tick(void) {
    uint32_t m, end = moby_end(), b = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !b; m += 0x100u)
        if (live(m) && barrier_class(m)) b = m;
    if (b) barrier_colours(b);
    if (b && !g_barrier) g_barrier_tally = 0.0f;
    if (!b && g_barrier && fx(45)) {
        uint32_t hero = hero_moby(), e2 = moby_end(), t;
        float p[3];
        p[0] = rdf(hero + 0x10); p[1] = rdf(hero + 0x14); p[2] = rdf(hero + 0x18);
        int n = 0;
        float hit = g_barrier_tally * 0.3f;
        for (t = moby_base(); in_ram(t) && t + 0x100u <= e2 && n < 20; t += 0x100u)
            if (enemy(t) && dist2(t, p) <= 625.0f) { /* tagged: a tendril to it, and the hit now */
                n++;
                if (g_arc_n < ARCQ) g_arc_queue[g_arc_n++] = t;
                stun(t);
                if (hit > 0.0f) post_later(45, t, hit);
            }
        g_barrier_tally = 0.0f;
    }
    g_barrier = b;
}

/* Blitz Cannon (class 2801, UpdateSpreadWeapon L00_003D1D28; the Blitz Gun, 1489, is never touched):
 * it counts down a cooldown (pvars f32 +0, 1/rate as a shot goes) and holds state 6 for 28 ticks
 * after a shot (pvars s16 +4). With n kills' boosts both count
 * down 1 + 0.2n times as fast: what the game took off each tick, the mod takes 0.2n of it more. */
static uint32_t g_blitz;
static float g_blitz_cool, g_blitz_part;
static void blitz_tick(int boosts) {
    uint32_t m, end = moby_end(), pv;
    float k = 0.2f * (float)boosts, now;
    if (!(g_blitz && live(g_blitz) && rd16(g_blitz + 0xAA) == 2801)) {
        g_blitz = 0;
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !g_blitz; m += 0x100u)
            if (live(m) && rd16(m + 0xAA) == 2801) g_blitz = m;
        g_blitz_cool = 0.0f;
        if (!g_blitz) return;
    }
    pv = rd32(g_blitz + 0x68);
    if (!in_ram(pv)) return;
    now = rdf(pv);
    if (boosts && now > 0.0f && now < g_blitz_cool) {
        now -= (g_blitz_cool - now) * k;
        wrf(pv, now > 0.0f ? now : 0.0f);
    }
    g_blitz_cool = now > 0.0f ? now : 0.0f;
    if (boosts && rd8(g_blitz + 0x20) == 6) {
        int16_t wait = (int16_t)rd16(pv + 4);
        for (g_blitz_part += k; g_blitz_part >= 1.0f && wait > 1; g_blitz_part -= 1.0f) wait--;
        if (g_blitz_part >= 1.0f) g_blitz_part = 0.0f;
        *(volatile uint16_t*)(g_api->memory + pv + 4) = (uint16_t)wait;
    }
}

static float sqrtf_(float x) { /* Newton's, no libm */
    float r = x > 1.0f ? x : 1.0f;
    int k;
    if (x <= 0.0f) return 0.0f;
    for (k = 0; k < 24; k++) r = 0.5f * (r + x / r);
    return r;
}

/* Meteor Gun (class 3161, meteor_gun_update L00_003EA540): each shot is a moby, class 2862
 * (projectile_spawn_small L00_003DBF50; shot +0xB8 = the gun), run by UpdateCollidingTrailProjectile
 * (L00_003DB118): pos += pvars +0 a tick, then gravity added to pvars +0. Platinum, for each new shot
 * (its life, pvars +0x60, counts down from 680):
 * - without a lock-on (hero +0xBF8) its way is set: in first person (hero +0x1500, as the Vaporizer
 *   checks) at the reticle, by the game's own math_compute_aim_direction (func_L00_0037FA90: the
 *   camera's line out to 128 units, kept within 20 deg of his aim, as the Vaporizer's first-person
 *   shots); else level along Ratchet's facing (the gun sways as it fires) - level against the
 *   game's gravity up, his own on gravity plating (0.9.20: was the world's, so on a wall or ceiling
 *   the shot went sideways) - in place of the gun's random +-0.15 x / y; with Dead Aim on, along the weapon
 *   row it aims (1.0.3, weapon_row_way);
 * - without a lock-on, x METEOR_SPEED, once (as the Tetrabomb's mines); lock-on shots untouched;
 * - without a lock-on, each tick only METEOR_DROP of the game's gravity (a level shot falls its
 *   height over 1 / sqrt(METEOR_DROP) the distance: 0.4 -> 1.58x). Lock-on shots keep the game's. */
#define METEOR_SPEED 4.0f
#define METEOR_DROP 0.4f
#define METEORS 64
static uint32_t g_meteor[METEORS];
static float g_meteor_v[METEORS][3];
static uint8_t g_meteor_free[METEORS]; /* 1: not locked on, its gravity cut */
static int g_deadaim_on; /* 1.0.3: Dead Aim (rac2-dead-aim) loaded (check_order) */
/* 1.0.3 (chalk: no aiming up or down with Dead Aim): Dead Aim points the hero's weapon row (hero +0x730, the
 * forward the game's lobbed throws aim along) at its crosshair each tick, and loads before this mod, so the
 * row read here is its aim; the game's own fills it with his flat facing. A unit vector in OUT, 0 if not. */
static int weapon_row_way(float* out) {
    float l;
    int k;
    for (k = 0; k < 3; k++) out[k] = rdf(D->hero + 0x730u + 4u * (uint32_t)k);
    l = sqrtf_(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    if (!(l > 0.5f && l < 2.0f)) return 0;
    for (k = 0; k < 3; k++) out[k] /= l;
    return 1;
}
static const uint32_t AIM_NTSC[31] = {0x37FA90, 0x375D50, 0x387240, 0x381000, 0x3A57B0, 0x394C80, 0x3C3170, 0x375B68, 0x3903C8, 0x37CFB8, 0x396960, 0x3942F8, 0x385308, 0x3893F0, 0x38A240, 0x39B5E8, 0x377758, 0x3830B8, 0x39DEC0, 0x37DBE8, 0x397BC0, 0, 0x383210, 0x387928, 0x376D18, 0x38EB28, 0x37F238, 0, 0, 0, 0x3801C0};
static const uint32_t AIM_NTSC2[31] = {0x380EF8, 0x377168, 0x388728, 0x382568, 0x3A6BC8, 0x3960F0, 0x3C46E0, 0x376E70, 0x391840, 0x37E350, 0x397DD0, 0x395708, 0x386608, 0x38A8D0, 0x38B730, 0x39CA60, 0x378BC0, 0x3845A0, 0x39F308, 0x37EE30, 0x399020, 0, 0x384678, 0x388D90, 0x378178, 0x38FF98, 0x380720, 0, 0, 0, 0x381468};
static const uint32_t AIM_PAL[31] = {0x3828C8, 0x378988, 0x38A178, 0x383EB0, 0x3A85F8, 0x397A78, 0x3C6030, 0x3787C8, 0x393268, 0x37FD80, 0x399758, 0x3970D8, 0x388000, 0x38C1F8, 0x38D080, 0x39E4B0, 0x37A478, 0x385F40, 0x3A0C78, 0x380778, 0x39AB28, 0, 0x385FC0, 0x38A6D8, 0x379A50, 0x3918E8, 0x382110, 0, 0, 0, 0x382F18};
/* The game's first-person aim from P (a unit vector in OUT); 0 if not to be had. */
static int reticle_way(const float* p, float* out) {
    const uint32_t* t = D == &DISCS[2] ? AIM_PAL : D == &DISCS[1] ? AIM_NTSC2 : AIM_NTSC;
    int level = g_api->loaded_level(), k;
    typedef void (*aim_fn)(uint32_t, uint32_t, float, float, float);
    aim_fn f;
    openrac_gaddr saved = 0, at;
    float l;
    if (level < 0 || level > 30 || !t[level] || !(f = (aim_fn)g_api->function_at(t[level]))) return 0;
    at = g_api->stack_push(32, &saved);
    for (k = 0; k < 4; k++) wrf(at + 4u * (uint32_t)k, 0.0f), wrf(at + 16u + 4u * (uint32_t)k, k < 3 ? p[k] : 1.0f);
    f(at, at + 16u, 1.0f, 128.0f, 0.34906590f);
    for (k = 0; k < 3; k++) out[k] = rdf(at + 4u * (uint32_t)k);
    g_api->stack_pop(saved);
    l = sqrtf_(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    if (l < 0.5f || l > 2.0f) return 0;
    for (k = 0; k < 3; k++) out[k] /= l;
    return 1;
}
static int nearest_way(uint32_t mob, const float* v, const float* up, float* out) {
    /* the +-row of MOB's matrix (+0xC0) nearest V; UP: rows 0 / 1 flattened against it, else all three rows */
    float best = 0.0f;
    int r, sg, k;
    for (r = 0; r < 3; r++)
        for (sg = -1; sg <= 1; sg += 2) {
            float c[3], l, d;
            for (k = 0; k < 3; k++) c[k] = rdf(mob + 0xC0 + 0x10u * (uint32_t)r + 4u * (uint32_t)k) * (float)sg;
            if (up) {
                if (r == 2) continue;
                d = c[0] * up[0] + c[1] * up[1] + c[2] * up[2];
                for (k = 0; k < 3; k++) c[k] -= d * up[k];
            }
            l = sqrtf_(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
            if (l < 0.01f) continue;
            d = (c[0] * v[0] + c[1] * v[1] + c[2] * v[2]) / l;
            if (d > best) for (best = d, k = 0; k < 3; k++) out[k] = c[k] / l;
        }
    return best > 0.0f;
}
/* NG++'s Ice Gun: with its "Lava Gun's tiers" setting at Ice Gun, the Meteor Gun's NG++ tiers are
 * "Alpha Ice Gun" to "Omega Ice Gun" (the same model). Another mod's setting can't be read, but the
 * Ice Gun only exists at those tiers and its name says so: the name the text chain gives item 29's
 * label (NG++'s, or the game's own without NG++: never "Ice Gun"), looked at as a save loads
 * (g_ice_dirty) and whenever item 29's row (its version or tier) changes. A Platinum Ice Gun keeps
 * Platinum's look, name and vendor entries, without the Meteor Gun's effect. */
static void ice_check(void) {
    static uint32_t last_row;
    uint32_t row = row_of(29), a;
    int k;
    if (!g_text_original || (row == last_row && !g_ice_dirty)) return;
    last_row = row, g_ice_dirty = 0, g_ice = 0;
    if (!in_ram(row)) return;
    a = (uint32_t)g_text_original((int32_t)rd32(row + ROW_LABEL));
    if (!in_ram(a)) return;
    for (k = 0; k < 64 && rd8(a + (uint32_t)k); k++)
        if (rd8(a + (uint32_t)k) == 'I' && rd8(a + (uint32_t)k + 1) == 'c' && rd8(a + (uint32_t)k + 2) == 'e' &&
            rd8(a + (uint32_t)k + 3) == ' ' && rd8(a + (uint32_t)k + 4) == 'G') {
            g_ice = 1;
            return;
        }
}

/* The game's up for gravity at P (moby_get_facing_direction: func_002FE8D8, v2.00 func_002FF768, PAL func_002FF930,
 * the releases' names in OpenRAC's release_names.json); UP left as it is if not to be had. */
static void meteor_up(const float* p, float* up) {
    static const char* const FD[3] = {"func_002FE8D8", "func_002FF768", "func_002FF930"};
    typedef void (*fd_fn)(uint32_t, uint32_t);
    fd_fn f = (fd_fn)g_api->function(FD[D - DISCS]);
    openrac_gaddr saved = 0, at;
    float o[3], l;
    int k;
    if (!f) return;
    at = g_api->stack_push(32, &saved);
    for (k = 0; k < 4; k++) wrf(at + 4u * (uint32_t)k, k < 3 ? p[k] : 1.0f), wrf(at + 16u + 4u * (uint32_t)k, 0.0f);
    f(at, at + 16u);
    for (k = 0; k < 3; k++) o[k] = rdf(at + 16u + 4u * (uint32_t)k);
    g_api->stack_pop(saved);
    l = sqrtf_(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
    if (!(l > 0.5f && l < 2.0f)) return;
    for (k = 0; k < 3; k++) up[k] = o[k] / l;
}
static void meteor_tick(void) {
    uint32_t m, end = moby_end(), pv, gun, hero_m = rd32(D->hero + 0x2290u);
    int i, k, f;
    for (i = 0; i < METEORS; i++) /* gone, or another shot in its place */
        if (g_meteor[i] && (!live(g_meteor[i]) || rd16(g_meteor[i] + 0xAA) != 2862 || rd8(g_meteor[i] + 0x20) > 1)) g_meteor[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2862 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < METEORS && g_meteor[i] != m; i++) {}
        if (i < METEORS) { /* known: cut the gravity this tick added */
            if (g_meteor_free[i] && rd8(m + 0x20) == 1)
                for (k = 0; k < 3; k++) {
                    float now = rdf(pv + 4u * (uint32_t)k);
                    g_meteor_v[i][k] += (now - g_meteor_v[i][k]) * METEOR_DROP;
                    wrf(pv + 4u * (uint32_t)k, g_meteor_v[i][k]);
                }
            continue;
        }
        gun = rd32(m + 0xB8);
        if (!in_ram(gun) || rd16(gun + 0xAA) != 3161) continue;
        { /* not a new one: its life (counted down from 680, PAL's own figure there) has run a few ticks */
            static int32_t life_max;
            int32_t life = (int32_t)rd32(pv + 0x60);
            if (life > life_max && life < 100000) life_max = life;
            if (life < life_max - 4) continue;
        }
        for (f = 0; f < METEORS && g_meteor[f]; f++) {}
        if (f == METEORS) continue; /* no room: left as the game made it */
        g_meteor[f] = m;
        g_meteor_free[f] = !rd32(D->hero + 0xBF8u);
        if ((int32_t)rd32(pv + 0x60) > 8 * SECOND) wr32(pv + 0x60, (uint32_t)(8 * SECOND)); /* at most 8 s */
        {
            float v[3], sp, w[3];
            for (k = 0; k < 3; k++) v[k] = rdf(pv + 4u * (uint32_t)k);
            sp = sqrtf_(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (g_meteor_free[f] && sp > 0.0f && in_ram(hero_m)) {
                int first = rd32(D->hero + 0x1500u) != 0;
                float p[3];
                p[0] = rdf(m + 0x10); p[1] = rdf(m + 0x14); p[2] = rdf(m + 0x18);
                /* "level" = against the game's up for gravity at the shot, the way the shot's own gravity
                 * goes (UpdateCollidingTrailProjectile: velocity less up x g, vec_add_object_direction_scaled).
                 * 1.0.27 (the user: on the Jamming Array it fired two ways only): that up is the game's own
                 * moby_get_facing_direction, by name: on gravity plating his moby's up, the Jamming Array's
                 * toward its axis (g_facing_use_axis_point), a planetoid's from its point, else the world's.
                 * 0.9.20-1.0.26 took plating or the world's, so on the Array his rows flattened the wrong way. */
                float up[3] = {0.0f, 0.0f, 1.0f}, l;
                meteor_up(p, up);
                if (rd16(D->hero + 0x348u) && up[2] == 1.0f && !up[0] && !up[1]) { /* not to be had: plating as 0.9.20 did */
                    for (k = 0; k < 3; k++) up[k] = rdf(hero_m + 0xE0 + 4u * (uint32_t)k);
                    l = sqrtf_(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
                    if (l > 0.001f) for (k = 0; k < 3; k++) up[k] /= l;
                    else up[0] = up[1] = 0.0f, up[2] = 1.0f;
                }
                if (first ? reticle_way(p, w) : (g_deadaim_on && weapon_row_way(w)) || nearest_way(hero_m, v, up, w)) {
                    for (k = 0; k < 3; k++) v[k] = w[k] * sp;
                }
            }
            if (g_meteor_free[f]) /* lock-on shots stay the game's (at x4 they all landed at once: the heavy stagger ate the rest) */
                for (k = 0; k < 3; k++) v[k] *= METEOR_SPEED, wrf(pv + 4u * (uint32_t)k, v[k]);
            for (k = 0; k < 3; k++) g_meteor_v[f][k] = v[k];
        }
    }
}

/* Vaporizer: its bolt (class 3319, vaporizer_bolt_update L00_003F4EC8) flies for pvars +0x10 ticks
 * (an int; 128 units' worth). Platinum: that life x3 as it's first seen (so 3x as far at its own
 * speed). Each tick in flight it adds 4 trail joints (vaporizer_add_chain_joint: index pvars s16
 * +0x20, 0x30 a joint, no bound) into a buffer sized for its own life - 0.5.12's longer life overran
 * it (crash) - so the index is held at 4 x its own life: past that the last 4 joints are rewritten
 * (the trail's end follows the bolt). */
#define BOLTS 12
static uint32_t g_bolt[BOLTS];
static int g_bolt_cap[BOLTS];
static void bolts_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, j;
    for (i = 0; i < BOLTS; i++)
        if (g_bolt[i] && !(live(g_bolt[i]) && rd16(g_bolt[i] + 0xAA) == 3319)) g_bolt[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 3319 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < BOLTS && g_bolt[i] != m; i++) if (!g_bolt[i] && j < 0) j = i;
        if (i == BOLTS) { /* new: its life x3 */
            int32_t life = (int32_t)rd32(pv + 0x10);
            if (j < 0 || life <= 0 || life > 600) continue;
            g_bolt[j] = m, g_bolt_cap[j] = 4 * life;
            wr32(pv + 0x10, (uint32_t)(life * 3));
            continue;
        }
        if ((int16_t)rd16(pv + 0x20) > g_bolt_cap[i]) /* the trail's joints stay inside its buffer */
            *(volatile uint16_t*)(g_api->memory + pv + 0x20) = (uint16_t)g_bolt_cap[i];
    }
}

/* Black Sheepinator (class 3757, MorphorayUpdate L00_00405808): its targets (sheepinator_find_target,
 * L00_004051C8) and its beam's length (sheepinator_update_beam_shape) both go by
 * g_sheepinator_beam_range, a float in the level's gp data - the first gp-relative float
 * sheepinator_find_target loads. While the Platinum one's effect is on, that range is x1.5 (the
 * level's own value kept, and put back otherwise). */
static const uint32_t SHEEP_NTSC[31] = {0x4051C8, 0x406A50, 0x430420, 0x4110F8, 0x442648, 0x40BC80, 0x44C838, 0x3FFC60, 0x415388, 0x412280, 0x40C740, 0x463570, 0x40A030, 0x40FAD8, 0x416B18, 0x415FE8, 0x3FE610, 0x40E130, 0x422E20, 0x405AF8, 0x42C368, 0, 0x404408, 0x40B018, 0x3E6728, 0x404920, 0x3F8F50, 0, 0, 0, 0x3FF038};
static const uint32_t SHEEP_NTSC2[31] = {0x4066B8, 0x407FB0, 0x431C48, 0x4127A8, 0x443DD8, 0x40D210, 0x44DE30, 0x400FF0, 0x416940, 0x413760, 0x40DCD0, 0x465018, 0x40B478, 0x410F58, 0x4180C8, 0x417580, 0x3FFA28, 0x40F7A0, 0x424300, 0x406DD8, 0x42D8F0, 0, 0x4058F8, 0x40C508, 0x3E7C10, 0x405EB0, 0x3FA4D0, 0, 0, 0, 0x3FF668};
static const uint32_t SHEEP_PAL[31] = {0x409BD0, 0x40BA00, 0x435988, 0x416060, 0x447BC0, 0x410558, 0x451548, 0x404688, 0x41A2E0, 0x417500, 0x411028, 0x469408, 0x40EBA0, 0x4143F0, 0x41BB40, 0x41AAF0, 0x402ED8, 0x4133E8, 0x427838, 0x40A6A8, 0x431510, 0, 0x408E90, 0x40FAC0, 0x3EADF0, 0x409148, 0x3FDA78, 0, 0, 0, 0x403B38};
static uint32_t g_sheep_at;
static float g_sheep_base;
static int g_sheep_level = -2;
static void sheep_tick(int on) {
    const uint32_t* t = D == &DISCS[2] ? SHEEP_PAL : D == &DISCS[1] ? SHEEP_NTSC2 : SHEEP_NTSC;
    uint32_t gp = D == &DISCS[2] ? 0x1AF070u : 0x1AEFF0u;
    int level = g_api->loaded_level(), k;
    if (level != g_sheep_level) {
        g_sheep_level = level, g_sheep_at = 0, g_sheep_base = 0.0f;
        if (level >= 0 && level <= 30 && t[level])
            for (k = 0; k < 64 && !g_sheep_at; k++) {
                uint32_t w = rd32(t[level] + 4u * (uint32_t)k);
                if (w >> 26 == 0x31 && ((w >> 21) & 31) == 28) /* lwc1 $f, off($gp) */
                    g_sheep_at = g_api->relocate_level_data(level, gp + (uint32_t)(int32_t)(int16_t)(w & 0xFFFFu));
            }
        if (g_sheep_at) {
            float r = rdf(g_sheep_at);
            if (r >= 2.0f && r <= 200.0f) g_sheep_base = r;
            else g_sheep_at = 0;
        }
    }
    if (!g_sheep_at || g_sheep_base <= 0.0f) return;
    {
        float want = on ? g_sheep_base * 1.5f : g_sheep_base;
        if (rdf(g_sheep_at) != want) wrf(g_sheep_at, want);
    }
}

/* --- Gold weapon effects -------------------------------------------------------------------------- */
/* Gold Visibomb: an enemy its missile (class 172, visibomb_missile_update) hits directly (within 2 units of
 * where the missile stopped) takes 20% more from every hit for 10 s, each such hit a stack of its own
 * (the Visibomb's own hits too). */
#define VMARKS 64
static uint32_t g_vmark[VMARKS];
static int g_vmark_until[VMARKS];
static int vmarks(uint32_t e) {
    int i, n = 0;
    for (i = 0; i < VMARKS; i++) n += g_vmark[i] == e && g_vmark_until[i] - g_now > 0;
    return n;
}
static void vmark(uint32_t e) {
    int i, k = 0;
    for (i = 0; i < VMARKS; i++) {
        if (!(g_vmark_until[i] - g_now > 0)) { k = i; break; }
        if (g_vmark_until[i] - g_vmark_until[k] < 0) k = i; /* full: the one ending first */
    }
    g_vmark[k] = e, g_vmark_until[k] = g_now + 10 * SECOND;
}
static void visibomb_blast(const float* at);
static void visibomb_tick(void) { /* the live missile's place, for "hit directly"; its blast (it hides) */
    static int blown;
    uint32_t m, end = moby_end();
    if (g_vmissile && live(g_vmissile) && rd16(g_vmissile + 0xAA) == 172) {
        int hidden = rd16(g_vmissile + 0x34) & 1;
        if (!hidden) {
            g_vmissile_at[0] = rdf(g_vmissile + 0x10), g_vmissile_at[1] = rdf(g_vmissile + 0x14), g_vmissile_at[2] = rdf(g_vmissile + 0x18);
            blown = 0;
        } else if (!blown) {
            blown = 1;
            visibomb_blast(g_vmissile_at);
        }
        return;
    }
    g_vmissile = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 172) { g_vmissile = m; break; }
}

/* Gold Tesla Claw (class 177, tesla_claw_update; its pvars the beam: +0x20 target, +0x38 second target,
 * s16 +0x3C ammo timer (10 ticks an ammo; each time it runs out both targets' timers count down one),
 * +0x40 / +0x42 targets' ready, +0x44 / +0x46 targets' timers: lock_on_update_tether_chain hits a target
 * only with its timer at 0, then sets it to 5 (1 for some), so a target is hit once every 5 ammo).
 * Gold: ammo goes 20% faster; the wait after each hit is 60% shorter (held by the mod in ticks); with no
 * second target (no Lock-On mod) the enemy nearest the first (10 units) becomes the second, which the
 * game then hits and draws itself; with two, a third (nearest the second) is hit by the mod each time the
 * second is, with the Tesla Barrier's tendril as its look. */
static int g_tc_period = 10, g_tc_hit_at[2], g_tc_wait[2], g_tc_was[2], g_tc_ammo_was;
static uint32_t g_tc_third;
static uint32_t near_enemy(const float* p, float r, uint32_t not1, uint32_t not2) {
    uint32_t m, end = moby_end(), best = 0;
    float bd = r * r, hp[3];
    int k;
    for (k = 0; k < 3; k++) hp[k] = rdf(D->hero + 0x80 + 4u * (uint32_t)k);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        float d;
        if (m == not1 || m == not2 || !enemy(m) || !rd8(m + 0x31)) continue;
        d = dist2(m, p);
        if (d < bd && dist2(m, hp) < 400.0f) bd = d, best = m;
    }
    return best;
}
static void tesla_tick(void) {
    uint32_t m, end = moby_end(), pv = 0;
    int k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 177 && in_ram(rd32(m + 0x68))) { pv = rd32(m + 0x68); break; }
    if (!pv || (int32_t)rd32(D->hero + 0x1248u) != 18) return;
    { /* ammo 20% faster: its timer put back to 5/6 of the game's each time the game resets it */
        int a = (int16_t)rd16(pv + 0x3C);
        if (a > g_tc_ammo_was && a > 1) {
            g_tc_period = a;
            wr16(pv + 0x3C, (uint16_t)((a * 5 + 3) / 6));
            a = (a * 5 + 3) / 6;
        }
        g_tc_ammo_was = a;
    }
    for (k = 0; k < 2; k++) { /* each target's wait after a hit: 40% of the game's, in ticks */
        uint32_t at = pv + 0x44u + 2u * (uint32_t)k;
        int t = (int16_t)rd16(at);
        if (t > g_tc_was[k] && t > 0) g_tc_hit_at[k] = g_now, g_tc_wait[k] = t * g_tc_period * 2 / 5;
        if (g_tc_wait[k] > 0) {
            if (g_now - g_tc_hit_at[k] >= g_tc_wait[k]) wr16(at, 0), g_tc_wait[k] = 0, t = 0;
            else if (t < 2) wr16(at, 2), t = 2; /* the game's countdown at an ammo can't end it first */
        }
        if (k == 1 && t > g_tc_was[1] && t > 0 && g_tc_third && enemy(g_tc_third)) { /* the third: hit with the second */
            post_later(18, g_tc_third, g_record ? rdf(g_record(g_mod, 18) + 0x70) : 0.0f);
            if (g_arc_n < ARCQ) g_arc_queue[g_arc_n++] = g_tc_third;
        }
        g_tc_was[k] = t;
    }
    { /* one more target */
        uint32_t a = rd32(pv + 0x20), b = rd32(pv + 0x38);
        if (!enemy(a)) { g_tc_third = 0; return; }
        if (!b) {
            float p[3];
            p[0] = rdf(a + 0x10), p[1] = rdf(a + 0x14), p[2] = rdf(a + 0x18);
            if ((b = near_enemy(p, 10.0f, a, 0)) != 0) {
                wr32(pv + 0x38, b), wr16(pv + 0x2A, 0), wr16(pv + 0x42, 0), wr16(pv + 0x46, 0);
                g_tc_was[1] = 0, g_tc_wait[1] = 0;
            }
            g_tc_third = 0;
        } else if (enemy(b)) {
            float p[3];
            if (g_tc_third && enemy(g_tc_third) && dist2(g_tc_third, (p[0] = rdf(b + 0x10), p[1] = rdf(b + 0x14), p[2] = rdf(b + 0x18), p)) < 100.0f &&
                g_tc_third != a && g_tc_third != b)
                return;
            p[0] = rdf(b + 0x10), p[1] = rdf(b + 0x14), p[2] = rdf(b + 0x18);
            g_tc_third = near_enemy(p, 10.0f, a, b);
        }
    }
}

/* Gold Decoy Glove: each decoy (class 203, decoy_update) counts the enemies set on it (those with its
 * address among their private data's first 0x200 bytes: their target); it takes 5% less from each hit
 * per such enemy (5% more health) and its explosion (a hit whose source is the decoy) deals 5% more per
 * enemy. */
#define DECOYS 8
static uint32_t g_decoy[DECOYS];
static int g_decoy_n[DECOYS];
static float g_decoy_hp[DECOYS], g_decoy_old_at[DECOYS][3], g_decoy_old_hp[DECOYS];
static uint32_t g_decoy_old[DECOYS];
static int g_decoy_blown[DECOYS], g_decoy_blown_new[DECOYS];
/* Its blast as it goes (the game's has radius and damage 0): twice the Megarocket Cannon's blast of the
 * decoy's tier (the Mega Decoy Glove, row 118: the Mega Megarocket Cannon's, row 99; else the
 * Megarocket Cannon's own row, 27), its splash damage (+0x74, else +0x70), within its blast's 4 units. */
#define DECOY_BLAST 5.0f
static int sappend(char* b, int n, int max, const char* s);
static void decoy_blast(const float* at0, uint32_t decoy) {
    uint32_t rec = g_table + (uint32_t)(row_of(17) == g_table + 118u * ROW_BYTES ? 99 : 27) * ROW_BYTES, m, end = moby_end();
    float d = rdf(rec + 0x74), at[3];
    int k;
    if (!(d > 0.0f)) d = rdf(rec + 0x70);
    if (tiered(17)) { /* a tiered decoy: the Megarocket Cannon's damage at the same tier */
        float s;
        tier_damage(tw_of(27), g_tier[17] - 1, &d, &s);
        if (s > d) d = s;
    }
    for (k = 0; k < 3; k++) at[k] = at0 ? at0[k] : rdf(decoy + 0x10 + 4u * (uint32_t)k);
    if (d > 0.0f && d < 100000.0f)
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (enemy(m) && dist2(m, at) < DECOY_BLAST * DECOY_BLAST) post_later(17, m, 2.0f * d);
}
static void decoys_tick(void) {
    uint32_t m, e, end = moby_end(), pv;
    int n = 0, i, k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && n < DECOYS; m += 0x100u) {
        int count = 0;
        float p[3];
        if (!live(m) || rd16(m + 0xAA) != 203) continue;
        p[0] = rdf(m + 0x10), p[1] = rdf(m + 0x14), p[2] = rdf(m + 0x18);
        for (e = moby_base(); in_ram(e) && e + 0x100u <= end; e += 0x100u) {
            if (!enemy(e) || dist2(e, p) > 1600.0f || !in_ram(pv = rd32(e + 0x68))) continue;
            for (k = 0; k < 0x200; k += 4) if (rd32(pv + (uint32_t)k) == m) { count++; break; }
        }
        { /* its health (pvars +0x24, moby_apply_hit_damage): a drop since last tick given back in part, so
           * it lasts 1 + 0.05n as long */
            uint32_t v = rd32(m + 0x68);
            float hp = in_ram(v) ? rdf(v + 0x24) : 0.0f, was = hp;
            for (i = 0; i < DECOYS; i++) if (g_decoy[i] == m) { was = g_decoy_hp[i]; break; }
            if (in_ram(v) && hp < was && hp >= 0.0f && count) wrf(v + 0x24, hp += (was - hp) * (1.0f - 1.0f / (1.0f + 0.05f * (float)count)));
            g_decoy_hp[n] = hp;
        }
        g_decoy[n] = m, g_decoy_n[n] = count, n++;
    }
    for (i = 0; i < DECOYS; i++) { /* a decoy ending (destroyed: health below 0; or run out: state 4 shrinking / 6;
                                     * or gone): its blast, once */
        int j, ending;
        uint32_t o = g_decoy_old[i], v;
        if (!o) continue;
        for (j = 0; j < n && g_decoy[j] != o; j++) {}
        ending = j == n || rd8(o + 0x20) >= 4 || (in_ram(v = rd32(o + 0x68)) && rdf(v + 0x24) < 0.0f);
        if (ending && !g_decoy_blown[i]) decoy_blast(j == n ? g_decoy_old_at[i] : (float*)0, o);
        if (j < n) g_decoy_blown_new[j] = g_decoy_blown[i] || ending;
    }
    for (i = n; i < DECOYS; i++) g_decoy[i] = 0, g_decoy_n[i] = 0, g_decoy_hp[i] = 0.0f;
    for (i = 0; i < DECOYS; i++) {
        uint32_t v;
        g_decoy_old[i] = g_decoy[i], g_decoy_old_hp[i] = 1.0f, g_decoy_blown[i] = g_decoy_blown_new[i], g_decoy_blown_new[i] = 0;
        if (!g_decoy[i]) continue;
        for (k = 0; k < 3; k++) g_decoy_old_at[i][k] = rdf(g_decoy[i] + 0x10 + 4u * (uint32_t)k);
        if (in_ram(v = rd32(g_decoy[i] + 0x68))) g_decoy_old_hp[i] = rdf(v + 0x24);
    }
}

/* Gold Bomb Glove and the Gold Visibomb's blast: the Bomb Glove's bomb is class 121, made by
 * func_L00_0038D530 (position, velocity; it returns the bomb, the glove at its +0xB8): state 0 it flies
 * (projectile_falling_update), state 1 it blows up (weapon_update_hit_sweep: 16 ticks, its radius
 * growing from 0.5 to 2.5, or 5.5 for the Mega Bomb Glove, hitting with the Bomb Glove's damage).
 * A kill by a thrown Gold bomb throws one more from the enemy at the enemy nearest it, at half
 * damage; a kill by such a bomb throws none. The Gold Visibomb's blast is a bomb made in state 1 where
 * the missile blows up, drawn 1.5 times its size; its own hits are made nothing and the mod hits every
 * enemy within 1.5 x the Mega Bomb Glove's 5.5 units with the Visibomb's damage (those its own blast hit
 * left out). */
static const uint32_t BOMB_SPAWN[3][31] = {
    {0x38d530, 0x3833b8, 0x397af0, 0x393618, 0x3b2f48, 0x3a3ac0, 0x3d08a8, 0x3842a0, 0x39d9c8, 0x38b4e0, 0x3a61e0, 0x3a2dd0, 0x393238, 0x3973e0, 0x399c08, 0x3a9c60, 0x387e50, 0x390ac0, 0x3ab6a8, 0x38b360, 0x3aae70, 0, 0x38f9c0, 0x393ff8, 0x3835f8, 0x39c760, 0x38b908, 0, 0, 0, 0x38e5c0},
    {0x38e930, 0x384768, 0x398f40, 0x394b18, 0x3b42f8, 0x3a4f60, 0x3d1db0, 0x385540, 0x39edd8, 0x38c810, 0x3a7680, 0x3a4290, 0x3944d0, 0x398858, 0x39b090, 0x3ab108, 0x389250, 0x391f40, 0x3aca88, 0x38c540, 0x3ac238, 0, 0x390dc0, 0x3953f8, 0x3849f0, 0x39dc00, 0x38cd88, 0, 0, 0, 0x38f800},
    {0x390608, 0x386290, 0x39acb0, 0x396838, 0x3b6030, 0x3a6c88, 0x3d3a08, 0x3871a8, 0x3a0b08, 0x38e548, 0x3a93c8, 0x3a5ec8, 0x3961e0, 0x39a488, 0x39cd50, 0x3acea0, 0x38ae28, 0x393be8, 0x3ae700, 0x38e190, 0x3ae088, 0, 0x392a10, 0x397048, 0x3865d0, 0x39f878, 0x38ea80, 0, 0, 0, 0x3915b8},
};
#define XBOMBS 16
#define VBLAST_REACH 8.25f
static uint32_t g_xbomb[XBOMBS];
static int g_xbomb_kind[XBOMBS], g_xbomb_until[XBOMBS]; /* kind 0 a Gold bomb's extra, 1 the Visibomb's blast */
static float g_xbomb_at[XBOMBS][3];
static float g_bomb_queue[XBOMBS][3];
static int g_bomb_queue_n;
static int xbomb_kind(uint32_t m) {
    int i;
    for (i = 0; i < XBOMBS; i++) if (m && g_xbomb[i] == m && g_xbomb_until[i] - g_now > 0) return g_xbomb_kind[i];
    return -1;
}
static uint32_t bomb_make(const float* at, const float* v, int kind) {
    typedef uint32_t (*spawn_fn)(uint32_t, uint32_t);
    spawn_fn f;
    openrac_gaddr saved = 0, s;
    uint32_t m, end = moby_end(), glove = 0, b;
    int k, i, j;
    if (g_level < 0 || g_level > 30 || !BOMB_SPAWN[D - DISCS][g_level] ||
        !(f = (spawn_fn)g_api->function_at(BOMB_SPAWN[D - DISCS][g_level])))
        return 0;
    s = g_api->stack_push(32, &saved);
    for (k = 0; k < 4; k++) wrf(s + 4u * (uint32_t)k, k < 3 ? at[k] : 1.0f), wrf(s + 16u + 4u * (uint32_t)k, k < 3 ? v[k] : 0.0f);
    b = f(s, s + 16u);
    g_api->stack_pop(saved);
    if (!in_ram(b)) return 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 192) { glove = m; break; }
    wr32(b + 0xB8, glove ? glove : hero_moby());
    for (i = 0, j = 0; i < XBOMBS; i++) if (g_xbomb_until[i] - g_xbomb_until[j] < 0) j = i;
    g_xbomb[j] = b, g_xbomb_kind[j] = kind, g_xbomb_until[j] = g_now + 10 * SECOND;
    for (k = 0; k < 3; k++) g_xbomb_at[j][k] = at[k];
    return b;
}
static void bombglove_tick(void) {
    float gravity = 0.0030555557f * (SECOND == 50 ? 1.44f : 1.0f); /* the bomb's fall a tick */
    while (g_bomb_queue_n > 0) {
        float* at = g_bomb_queue[--g_bomb_queue_n];
        uint32_t t = near_enemy(at, 20.0f, 0, 0);
        float v[3], d[3], h, T;
        int k;
        if (!t) continue;
        d[0] = rdf(t + 0x10) - at[0], d[1] = rdf(t + 0x14) - at[1], d[2] = rdf(t + 0x18) + 0.5f - at[2];
        h = sqrtf_(d[0] * d[0] + d[1] * d[1]);
        T = h / 0.3f * 60.0f / (float)SECOND;
        if (T < 15.0f) T = 15.0f;
        if (T > 60.0f) T = 60.0f;
        for (k = 0; k < 2; k++) v[k] = d[k] / T;
        v[2] = (d[2] + gravity * T * (T - 1.0f) * 0.5f) / T;
        bomb_make(at, v, 0);
    }
}
static void visibomb_blast(const float* at) {
    float v[3] = {0.0f, 0.0f, 0.0f};
    uint32_t b = bomb_make(at, v, 1), m, end = moby_end(), rec = g_record ? g_record(g_mod, 14) : 0;
    float dmg = rec ? rdf(rec + 0x70) : 0.0f;
    if (b) wr8(b + 0x20, 1), wr8(b + 0xBC, 0), wrf(b + 0x2C, rdf(b + 0x2C) * 1.5f);
    if (!(dmg > 0.0f)) return;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (enemy(m) && dist2(m, at) < VBLAST_REACH * VBLAST_REACH && !hit_lately(m, 14, 10)) post_later(14, m, dmg);
}

/* Gold Walloper: its punch is Ratchet's action 0x1F (the hero's state machine ends it past its frame
 * 20, hero +0xC38). While he punches with it, a hit he reads is taken off his health through the game's
 * own Hero_TakeDamage (the armour counts) and not read (no stagger). Each kill with it: for 30 s
 * (stacking, each its own) +10% damage, the punch played 10% faster and 10% more of its forward travel. */
#define WBOOSTS 32
static int g_wboost[WBOOSTS];
static int wboosts(void) {
    int i, n = 0;
    for (i = 0; i < WBOOSTS; i++) n += g_wboost[i] - g_now > 0;
    return n;
}
static void wboost(void) {
    int i, k = 0;
    for (i = 0; i < WBOOSTS; i++) {
        if (!(g_wboost[i] - g_now > 0)) { k = i; break; }
        if (g_wboost[i] - g_wboost[k] < 0) k = i;
    }
    g_wboost[k] = g_now + 30 * SECOND;
}
static int walloping(void) {
    return (g_effective & ~g_fx_off & bit(53)) && (int32_t)rd32(D->hero + 0x1248u) == 53 && rd32(D->hero + 0x2294u) == 0x1F;
}
static void walloper_tick(void) {
    static float last_frame, last_at[2];
    static int was;
    int n = wboosts(), now = walloping();
    float f = rdf(D->hero + 0xC38u), at[2];
    at[0] = rdf(D->hero + 0x80), at[1] = rdf(D->hero + 0x84);
    if (now && was && n) {
        float df = f - last_frame, dx = at[0] - last_at[0], dy = at[1] - last_at[1], s = 0.1f * (float)n;
        if (df > 0.0f && df < 5.0f) wrf(D->hero + 0xC38u, f += df * s); /* the punch faster */
        if (dx * dx + dy * dy > 0.0f && dx * dx + dy * dy < 4.0f) { /* and farther */
            float a[3], b[3];
            a[0] = at[0], a[1] = at[1], a[2] = rdf(D->hero + 0x88) + 0.5f;
            b[0] = at[0] + dx * s, b[1] = at[1] + dy * s, b[2] = a[2];
            if (!level_blocked(a, b)) wrf(D->hero + 0x80, at[0] = b[0]), wrf(D->hero + 0x84, at[1] = b[1]);
        }
    }
    was = now, last_frame = f, last_at[0] = at[0], last_at[1] = at[1];
}

/* 0.0.64 (the user, 17 Dec): the Platinum Vaporizer fires a burst. Holding the fire button after a shot fires two
 * more (or to empty), 20 ticks apart: 3 shots in 40 frames. The gun's own update (vaporizer_update, rac2-decomp
 * L00_003E3A18) fires from its state byte +0x20: 1 ready (a new press of the hero's fire button, g_hero_state
 * +0x1230, in g_pad_state +0x1A4 spends a round and goes to 2), 2 firing (its pvars +0x02, a short, counts 2 frames
 * down, then the beam, its sound and muzzle flash, and its cooldown, pvars +0x04, 1 / the row's rate), 3 cooling
 * (back to 1 at 0). A burst shot is the game's own: a round spent and the gun put in state 2 with its 2 frames,
 * while g_pad_state +0x1A0 (held) still has the fire button and nothing blocks him (+0x22BC). */
#define VB_SHOTS 3
#define VB_GAP 20
static int g_vb_n, g_vb_at, g_vb_was = -1, g_vb_ours;
static uint32_t vapor_gun(void) {
    uint32_t first = moby_base(), end = moby_end(), m;
    if (!in_ram(first) || end <= first || (end - first) / 0x100u > 8192u || !in_ram(end)) return 0;
    for (m = first; m + 0x100u <= end; m += 0x100u) {
        int c = rd16(m + 0xAA), st;
        if (c != 1483 && c != 3076) continue; /* the Pulse Rifle's and Vaporizer's guns (CLASSES) */
        st = rd8(m + 0x20);
        if (st >= 1 && st <= 3 && in_ram(rd32(m + 0x68))) return m;
    }
    return 0;
}
static void vapor_burst(void) {
    uint32_t m, data, ammo = D->ammo + 4u * 23u, pad = R(D->pad_press - 0x24u);
    int st, held;
    if ((int32_t)rd32(R(D->game_mode)) != 0 || (int32_t)rd32(D->hero + 0x1248u) != 23 || !fx(23) || !(m = vapor_gun())) {
        g_vb_n = 0, g_vb_was = -1;
        return;
    }
    data = rd32(m + 0x68);
    st = rd8(m + 0x20);
    held = (rd32(pad) & rd32(D->hero + 0x1230u)) != 0;
    if (st == 2 && g_vb_was == 1 && !g_vb_ours) g_vb_n = 1, g_vb_at = g_now; /* his own shot: a burst starts */
    g_vb_ours = 0;
    if (g_vb_n > 0 && g_vb_n < VB_SHOTS) {
        if (!held || (int32_t)rd32(ammo) <= 0) g_vb_n = 0; /* let go, or empty: the burst ends */
        else if (g_now - g_vb_at >= VB_GAP && (st == 3 || st == 1) && !rd8(D->hero + 0x22BCu)) {
            wr32(ammo, rd32(ammo) - 1u);
            wr16(data + 2u, 2);
            wr8(m + 0x20, 2);
            g_vb_ours = 1, g_vb_at = g_now;
            if (++g_vb_n >= VB_SHOTS) g_vb_n = 0;
            st = 2;
        }
    }
    g_vb_was = st;
}

static void fx_tick(void) {
    int i, boosts = 0;
    g_now++;
    if (fx(28)) plasma_tick();
    if (g_effective & bit(45)) barrier_tick();
    arcs_tick();
    {
        static int32_t held = -1;
        int32_t now_held = (int32_t)rd32(D->hero + 0x1248u);
        for (i = 0; i < BOOSTS; i++)
            if (g_boost[i] - g_now > 0) {
                if (now_held != held) g_boost[i] = g_now + BOOST_TIME;
                boosts++;
            }
        held = now_held;
    }
    if (fx(41)) turrets_tick();
    if ((g_effective & bit(32)) || g_timer_shown >= 0) tankbot_tick();
    rings_tick();
    if (fx(41)) missiles_tick();                 /* Megaturret: its turrets' missiles 3x as fast */
    if (g_ms_press && g_ms_press-- > 0) multistar_throw(); /* Multi-Star: the Miniturret Glove's throw */
    if (fx(22)) discs_tick();                     /* 0.0.49: Multi-Star discs, double life and hits */
    if (fx(26)) blitz_tick(boosts);
    if (fx(31)) drones_tick();
    if (fx(30)) pushes_tick();
    if (fx(42)) blasts_tick(), nukes_tick();
    sheep_tick(fx(16));
    ice_check();
    if (fx(29)) meteor_tick();
    if (fx(23)) bolts_tick();
    if (fx(25)) mines_tick();                    /* Tetrabomb mines */
    if (fx(37)) bombs_tick();                    /* Heavy Bouncer's child bombs */
    if (fx(14)) visibomb_tick();                 /* Gold Visibomb */
    if (fx(18)) tesla_tick();                    /* Gold Tesla Claw */
    if (fx(17)) decoys_tick();                   /* Gold Decoy Glove */
    if (fx(12) || g_bomb_queue_n) bombglove_tick(); /* Gold Bomb Glove's extra bombs */
    if (fx(53)) walloper_tick();                 /* Gold Walloper */
    for (i = 0; i < FIELDS; i++) {
        if (g_field[i][3] <= 0.0f) continue;
        g_field[i][3] -= 1.0f;
        if (((int)g_field[i][3]) % SECOND == 0) burst(42, g_field[i], FIELD_RADIUS, field_damage(), 0); /* at 1, 2, 3, 4 s */
    }
}

/* Moby_PostHit: the hit as the game posts it, then the weapon's effect. */
#include "ryno.h"
static void ct_damage(uint32_t request);
static int is_boss(uint32_t m);
static void post_hit(uint32_t victim, uint32_t request) {
    int item;
    uint32_t src, k;
    float damage;
    if (request && g_ct_m && rd32(request + HIT_SOURCE) == g_ct_m) ct_damage(request); /* 0.0.85: a sixth of the Clank Shocker's */
    if (request && g_barrier && victim == rd32(D->hero + 0x2290u) && fx(45)) {
        float d = rdf(request + HIT_DAMAGE);
        if (d > 0.0f && d < 100000.0f) g_barrier_tally += d;
    }
    if (request && my_arc(rd32(request + HIT_SOURCE))) return; /* the mod's tendrils: a look only */
    /* the request can be in the scratchpad (0x70000000): any address but 0 reads (0.1.3's lesson) */
    if (g_posting || !request || victim == hero_moby() || !g_effective) {
        post_scaled(victim, request);
        return;
    }
    item = hit_item(request);
    if (item < 0 || item >= 64 || !(g_effective & bit(item))) {
        post_scaled(victim, request);
        return;
    }
    for (k = 0; k < REQ_BYTES; k++) g_req[item][k] = rd8(request + k);
    g_have_req |= bit(item);
    if (item == 45 && g_barrier && fx(45)) { /* the barrier's own arcs: what they deal counts too */
        float d = rdf(request + HIT_DAMAGE);
        if (d > 0.0f && d < 100000.0f) g_barrier_tally += d;
    }
    src = rd32(request + HIT_SOURCE);
    damage = rdf(request + HIT_DAMAGE);
    last_hit(victim, item, src);
    post_scaled(victim, request);
    if (!enemy(victim)) return;
    switch (item) {
    case 26:                                                 /* Blitz Cannon: every shot stuns */
        if (!fx(26)) break;
        stun(victim);
        /* with a boss's health bar up, a hit of half its full damage or more (it does more up close)
         * gives a boost as a kill does (no ammo), one a tick (a shot's pellets are one) */
        if (g_blitz_boss_tick != g_now && boss_near()) {
            uint32_t rec = g_record ? g_record(g_mod, 26) : 0;
            float full = in_ram(rec) ? rdf(rec + 0x70) : 0.0f;
            if (full > 0.0f && damage >= 0.5f * full) g_blitz_boss_tick = g_now, blitz_boost();
        }
        break;
    }
}

/* Megaturret Glove: a turret that kills is as new again: its life (pvars +0x40, counted down by
 * megaturret_update, func_00306A40) back to what it started with. The turret is the hit's source
 * when it is one (4966 / 4967), else the turret nearest the kill. */
#define TURRETS 8
static uint32_t g_turret[TURRETS][3]; /* moby, its life and its rounds when first seen */
static int turret_class(uint32_t m) { return rd16(m + 0xAA) == 4967; } /* the Megaturret */
static void turrets_tick(void) {
    uint32_t m, end = moby_end();
    int i, j;
    for (i = 0; i < TURRETS; i++)
        if (g_turret[i][0] && !(live(g_turret[i][0]) && turret_class(g_turret[i][0]))) g_turret[i][0] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        uint32_t v;
        if (!live(m) || !turret_class(m) || !in_ram(v = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < TURRETS && g_turret[i][0] != m; i++)
            if (!g_turret[i][0] && j < 0) j = i;
        if (i == TURRETS && j >= 0) g_turret[j][0] = m, g_turret[j][1] = g_turret[j][2] = 0, i = j;
        if (i < TURRETS && rd32(v + 0x40) > g_turret[i][1] && (int32_t)rd32(v + 0x40) < 100000) g_turret[i][1] = rd32(v + 0x40);
        if (i < TURRETS && rd32(v + 0x60) > g_turret[i][2] && (int32_t)rd32(v + 0x60) < 1000) g_turret[i][2] = rd32(v + 0x60);
        /* twice the fire rate: megaturret_fire_shot waits 2/3 s (pvars +0x5C) after each shot */
        if (rdf(v + 0x5C) > 0.34f) wrf(v + 0x5C, rdf(v + 0x5C) - 0.33333334f);
    }
}
static int turret_missile(uint32_t src) {
    int i;
    for (i = 0; i < TURRETS; i++)
        if (g_turret[i][0] && rd16(src + 0xAA) == 2690 && rd32(src + 0xB8) == rd32(rd32(g_turret[i][0] + 0x68) + 0x68)) return 1;
    return 0;
}
static void turret_refresh(uint32_t src, const float* p) {
    int i, best = -1;
    float d, bd = 40.0f * 40.0f;
    for (i = 0; i < TURRETS; i++) {
        if (!g_turret[i][0] || !g_turret[i][1]) continue;
        /* its missile (shot_moby_create in megaturret_fire_shot) keeps the turret's pvars +0x68 at +0xB8 */
        if (g_turret[i][0] == src || (in_ram(src) && rd16(src + 0xAA) == 2690 && rd32(src + 0xB8) == rd32(rd32(g_turret[i][0] + 0x68) + 0x68))) { best = i; break; }
        if ((d = dist2(g_turret[i][0], p)) < bd) bd = d, best = i;
    }
    if (best >= 0) {
        uint32_t v = rd32(g_turret[best][0] + 0x68);
        wr32(v + 0x40, g_turret[best][1]); /* its life (megaturret_update's timer40) */
        if (g_turret[best][2]) wr32(v + 0x60, g_turret[best][2]); /* its rounds (megaturret_fire_shot) */
    }
}

/* Tankbot Glove: the bot (2904 the Spiderbot's, 3705 the Tankbot's; spider_bot_update,
 * UpdateTimedGroundActor) runs for twice its time. Its touch on an enemy (SweepMobyArcProbe: a moby
 * of kind 5 in its sweep sets state 9 and its fuse to 10): the mod puts that back to 3 after the tick,
 * before the fuse runs out. 1.0.1 (testers: the Platinum Spiderbot still blew up on enemies): the
 * Spiderbot's (2904, spider_bot_update) fuse is its pvars +0x20 (rac2-decomp spider_bot_update.c);
 * only the Tankbot's is +0x60, which was read for both. And it is caught on any tick of the fuse (state
 * 9, or 5 counting down), not only the first. */
static int g_bot_ticks, g_bot_driving;

/* Its timer on screen (spider_bot_draw_timer, L00_004003F0): the game sprintf's its time into the
 * level's "%d:%02d:%02d" (one for each bot's timer, the level's two past 0x1AE000) and draws that
 * in its own font. While a Platinum bot is out the mod writes the time left of its doubled time
 * there instead, in the game's m:ss:cc, from 1:00:00, so the game draws it as it is; given back when the bot is gone. */
static const char TIMER_FMT[] = "%d:%02d:%02d";
static uint32_t g_timer_fmt[2];
static int g_timer_level = -2;
static void timer_text(int seconds) { /* the ticks left, or -1 the game's own text */
    int k, level = g_api->loaded_level(), n;
    uint32_t base, a;
    char t[13];
    if (level != g_timer_level) {
        g_timer_level = level;
        g_timer_fmt[0] = g_timer_fmt[1] = 0;
        g_timer_shown = -1;
        base = g_api->relocate_level_data(level, 0x1AE000u);
        for (a = base, n = 0; in_ram(base) && a < base + 0x6000u && n < 2; a += 4) {
            for (k = 0; k < 13 && rd8(a + (uint32_t)k) == (uint8_t)TIMER_FMT[k]; k++) {}
            if (k == 13) g_timer_fmt[n++] = a;
        }
    }
    if (seconds == g_timer_shown) return;
    g_timer_shown = seconds;
    if (seconds < 0) for (k = 0; k < 13; k++) t[k] = TIMER_FMT[k]; /* the game's own */
    else { /* the game's own look, m:ss:cc, of the ticks left */
        int fps = D == &DISCS[2] ? 50 : 60, s = seconds / fps, cs = seconds % fps * 100 / fps;
        n = 0;
        put_int(t, &n, s / 60);
        t[n++] = ':';
        t[n++] = (char)('0' + s % 60 / 10);
        t[n++] = (char)('0' + s % 10);
        t[n++] = ':';
        t[n++] = (char)('0' + cs / 10);
        t[n++] = (char)('0' + cs % 10);
        while (n < 13) t[n++] = 0;
    }
    for (n = 0; n < 2; n++)
        if (g_timer_fmt[n])
            for (k = 0; k < 13; k++) *(volatile uint8_t*)(g_api->memory + g_timer_fmt[n] + (uint32_t)k) = (uint8_t)t[k];
}
/* The bot's own timer (g_global_object_timer / g_spider_bot_timer, a level's gp data): found when
 * a bot is out as the int in the level's data that counts down by one each tick it's driven, from
 * 1800 (PAL 1500); then held back every other tick, so it runs out at twice its time. */
#define TCAND 48
static uint32_t g_tc[TCAND], g_tv[TCAND], g_timer_at;
static int g_tc_n = -1, g_tc_ticks;
static void timer_find(int full) {
    int i, n = 0;
    if (g_timer_at) return;
    if (g_tc_n < 0) { /* first tick driven: every int near the full time */
        uint32_t base = g_api->relocate_level_data(g_api->loaded_level(), 0x1AE000u), a;
        g_tc_n = 0;
        g_tc_ticks = 0;
        for (a = base; in_ram(base) && a < base + 0x8000u && g_tc_n < TCAND; a += 4) {
            int32_t v = (int32_t)rd32(a);
            if (v <= full && v > full - 30) g_tc[g_tc_n] = a, g_tv[g_tc_n++] = (uint32_t)v;
        }
        return;
    }
    for (i = 0; i < g_tc_n; i++) { /* those that went down by one */
        uint32_t v = rd32(g_tc[i]);
        if (v + 1u == g_tv[i]) g_tc[n] = g_tc[i], g_tv[n++] = v;
    }
    g_tc_n = n;
    if (++g_tc_ticks >= 4 && n == 1) {
        g_timer_at = g_tc[0];
    }
}

static void tankbot_tick(void) {
    uint32_t m, end = moby_end(), bot = 0;
    uint8_t st;
    int full = D == &DISCS[2] ? 1500 : 1800, limit = full * 2;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end && !bot; m += 0x100u)
        if (live(m) && (rd16(m + 0xAA) == 2904 || rd16(m + 0xAA) == 3705)) bot = m;
    if (bot != g_bot) g_bot = bot, g_bot_ticks = 0, g_bot_state = 0, g_bot_driving = 0, g_tc_n = -1, g_timer_at = 0;
    if (!bot || !fx(32)) {
        if (g_timer_shown >= 0) timer_text(-1);
        return;
    }
    st = rd8(bot + 0x20);
    if (st == 3) {
        g_bot_ticks++;
        timer_find(full);
        /* twice its time: the game's timer goes back up by one every other tick */
        if (g_timer_at && (g_bot_ticks & 1) && g_bot_ticks < limit && (int32_t)rd32(g_timer_at) > 0)
            wr32(g_timer_at, rd32(g_timer_at) + 1u);
    }
    {
        int left = limit - g_bot_ticks;
        timer_text(left > 0 ? left : 0);
    }
    /* the touch: the bot's sweep (SweepMobyArcProbe) met an enemy and set state 9 with +0x60 = 10 in
     * pvars (its fuse). Not by Circle, not at the end of its time (timer 0), and an enemy within 6
     * units: put back to driving before the next tick blows it up. Falls and hazards are the game's. */
    if (st == 3) g_bot_driving = 1;
    else if (st != 9 && st != 5) g_bot_driving = 0;
    if (g_bot_driving && (st == 9 || st == 5) && g_bot_ticks < limit && g_now - g_circle_at > 2 &&
        !(g_timer_at && (int32_t)rd32(g_timer_at) <= 0)) {
        uint32_t pv = rd32(bot + 0x68), t, fuse_at = rd16(bot + 0xAA) == 2904 ? 0x20u : 0x60u;
        float p[3];
        int near = 0, fuse;
        p[0] = rdf(bot + 0x10); p[1] = rdf(bot + 0x14); p[2] = rdf(bot + 0x18);
        for (t = moby_base(); in_ram(t) && t + 0x100u <= end && !near; t += 0x100u)
            if (t != bot && enemy(t) && dist2(t, p) <= 36.0f) near = 1;
        fuse = in_ram(pv) ? (int32_t)rd32(pv + fuse_at) : 0;
        if (near && fuse > 1 && fuse <= 10) { /* a touch's fuse (the end of its control sets 0) */
            wr8(bot + 0x20, 3);
            st = 3;
        }
    }
    g_bot_state = st;
}

/* Megarocket Cannon: its rockets' blast (homing_shot_spawn_explosion L00_003AC8E8) reaches 3 or 4
 * units (constants in its code) at the record's +0x74 damage (0 on the Mega and Ultra rows: only the rocket's own hit
 * hurts). Platinum: two ticks after each one, every enemy within 10 units the rocket didn't hit takes that damage,
 * or the rocket's (+0x70) where the blast has none (the tier's on top). */
#define RINGS 8
static float g_ring[RINGS][4]; /* x y z, the tick it goes off */
static void rings_tick(void) {
    int i;
    for (i = 0; i < RINGS; i++) {
        uint32_t m, end = moby_end(), rec = g_record ? g_record(g_mod, 27) : 0;
        /* 1.0.3: the blast's damage (+0x74), else the rocket's own (+0x70): the Mega and Ultra rows have no
         * blast damage (0), so the ring hurt nothing past the Megarocket Cannon's first version */
        float d = in_ram(rec) ? (rdf(rec + 0x74) > 0.0f ? rdf(rec + 0x74) : rdf(rec + 0x70)) : 0.0f;
        if (g_ring[i][3] == 0.0f || (int)g_ring[i][3] > g_now) continue;
        g_ring[i][3] = 0.0f;
        if (!(d > 0.0f && d < 100000.0f)) continue;
        for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
            if (enemy(m) && dist2(m, g_ring[i]) <= 100.0f && !hit_lately(m, 27, 6)) post_later(27, m, d);
    }
}

/* Heavy Bouncer: its child bombs (class 3790, UpdateBouncingBlastProjectile, L00_004096B0): pvars +0
 * the velocity, +0x20 s16 the time left (it blows up at 0), +0x22 s16 a wait before its contact check,
 * +0x24 charged. The contact check (2 units, 8 charged) takes any moby with health (crates, props,
 * other objects) as well as enemies, and blows the bomb on it; the hit and its damage are the game's.
 * Platinum (user's spec):
 * - the contact check is held off (its wait kept above 0) until an enemy is within a unit of the
 *   bomb (its origin + 1 up within 2 units: about a unit from a man-sized body), then let run that
 *   tick: the game hits it as its own; so nothing but an enemy sets a bomb off (hazard surfaces,
 *   which the game blows bombs on before any check, still do);
 * - one that runs out stops a moment (its time held, in place), rises 4 units, then flies straight
 *   and fast at the nearest enemy within 45 units (re-picked if it dies; waits in the air while
 *   there's none); 5 s after its own time ran out it blows up wherever it is. */
#define BOMBS 16
#define BOMB_PAUSE 12
#define BOMB_SPEED 0.8f
#define BOMB_REACH 45.0f
static uint32_t g_bomb[BOMBS], g_bomb_target[BOMBS];
static int g_bomb_phase[BOMBS], g_bomb_t[BOMBS], g_bomb_wait[BOMBS];
static float g_bomb_at[BOMBS][3];
static void bomb_set16(uint32_t a, int16_t v) { *(volatile int16_t*)(g_api->memory + a) = v; }
static void bomb_fly(uint32_t pv, const float* d0, float speed) { /* along d0 at speed (0: stop) */
    float d[3], l = 0.0f, g;
    int k, n;
    for (k = 0; k < 3; k++) d[k] = d0[k], l += d[k] * d[k];
    if (l <= 0.0f || speed <= 0.0f) {
        for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, k == 2 ? 0.0040555559f : 0.0f);
        return;
    }
    for (g = l > 1.0f ? l : 1.0f, n = 0; n < 12; n++) g = 0.5f * (g + l / g);
    /* the game adds its gravity (0.004 a tick) before it moves: put that back in */
    for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, d[k] / g * speed + (k == 2 ? 0.0040555559f : 0.0f));
}
/* 1.0.1 (testers: the Platinum Bouncer missed some enemies): where the game's own Bouncer aims at an enemy
 * (update_bouncing_blast_projectile: its position + its up (+0xE0) x its health record's +0x10, the enemy's
 * middle), its height (1 where the record has none); was its feet + 1 up, under or beside a big enemy's body. */
static uint32_t ryno_info(uint32_t m);
static float bomb_aim(uint32_t e, float* p) {
    uint32_t info = ryno_info(e);
    float h = info ? rdf(info + 0x10) : 0.0f;
    int k;
    if (!(h > 0.05f && h < 30.0f)) {
        for (k = 0; k < 3; k++) p[k] = rdf(e + 0x10 + 4u * (uint32_t)k);
        p[2] += 1.0f;
        return 1.0f;
    }
    for (k = 0; k < 3; k++) p[k] = rdf(e + 0x10 + 4u * (uint32_t)k) + rdf(e + 0xE0 + 4u * (uint32_t)k) * h;
    return h;
}
/* An enemy's body near the bomb: within a unit of the line from its feet up through its middle to twice
 * that height (a man-sized one: 2 units of its feet + 1 up, as before), plus a unit for every unit of height
 * past 1 (the big ones' bodies reach out that far) */
static int bomb_enemy_close(const float* at) {
    uint32_t e, end = moby_end();
    for (e = moby_base(); in_ram(e) && e + 0x100u <= end; e += 0x100u) {
        float mid[3], foot[3], ax[3], v[3], h, t, l2 = 0.0f, d2 = 0.0f, r;
        int k;
        if (!enemy(e) || !rd8(e + 0x31)) continue;
        h = bomb_aim(e, mid);
        for (k = 0; k < 3; k++) foot[k] = rdf(e + 0x10 + 4u * (uint32_t)k), ax[k] = 2.0f * (mid[k] - foot[k]), l2 += ax[k] * ax[k];
        for (k = 0, t = 0.0f; k < 3; k++) t += (at[k] - foot[k]) * ax[k];
        t = l2 > 0.0f ? t / l2 : 0.0f;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        for (k = 0; k < 3; k++) v[k] = at[k] - (foot[k] + ax[k] * t), d2 += v[k] * v[k];
        r = 2.0f + (h > 1.0f ? h - 1.0f : 0.0f);
        if (d2 <= r * r) return 1;
    }
    return 0;
}
static void bombs_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, j, k;
    for (i = 0; i < BOMBS; i++)
        if (g_bomb[i] && (!live(g_bomb[i]) || rd16(g_bomb[i] + 0xAA) != 3790)) g_bomb[i] = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int16_t left;
        float at[3];
        if (!live(m) || rd16(m + 0xAA) != 3790 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0, j = -1; i < BOMBS && g_bomb[i] != m; i++)
            if (!g_bomb[i] && j < 0) j = i;
        if (i == BOMBS) {
            if (j < 0) continue;
            i = j;
            g_bomb[i] = m;
            g_bomb_phase[i] = 0;
            g_bomb_wait[i] = (int16_t)rd16(pv + 0x22); /* its own first wait (the bombs spread out) */
        }
        for (k = 0; k < 3; k++) at[k] = rdf(m + 0x10 + 4u * (uint32_t)k);
        /* the contact check: off, but for an enemy within a unit, after its own first wait */
        if (g_bomb_wait[i] > 0) g_bomb_wait[i]--;
        {
            int open = g_bomb_wait[i] <= 0 && bomb_enemy_close(at);
            bomb_set16(pv + 0x22, open ? 0 : 3);
        }
        left = (int16_t)rd16(pv + 0x20);
        switch (g_bomb_phase[i]) {
        case 0: /* bouncing as the game does, until its time would run out */
            if (left > 2) break;
            g_bomb_phase[i] = 1;
            g_bomb_t[i] = 5 * SECOND; /* it blows up 5 s after its own time */
            g_bomb_wait[i] = BOMB_PAUSE; /* used as the pause here: the check is off till it's past */
            for (k = 0; k < 3; k++) g_bomb_at[i][k] = at[k];
            /* fall through */
        case 1: /* a moment's stop: in place, its time held */
            bomb_set16(pv + 0x20, 600);
            for (k = 0; k < 3; k++) wrf(m + 0x10 + 4u * (uint32_t)k, g_bomb_at[i][k]), wrf(pv + 4u * (uint32_t)k, 0.0f);
            --g_bomb_t[i];
            if (g_bomb_wait[i] > 0) break;
            g_bomb_phase[i] = 3;
            break;
        case 3: { /* up 4 units */
            float up[3] = {0.0f, 0.0f, 1.0f};
            bomb_set16(pv + 0x20, 600);
            if (--g_bomb_t[i] <= 0) { bomb_set16(pv + 0x20, 1); break; }
            if (at[2] < g_bomb_at[i][2] + 4.0f) { bomb_fly(pv, up, BOMB_SPEED); break; }
            g_bomb_target[i] = nearest_live(at, BOMB_REACH);
            g_bomb_phase[i] = 2;
        }
            /* fall through */
        case 2: { /* straight at the target, fast, aimed again each tick; waits in the air with none */
            uint32_t t = g_bomb_target[i];
            float d[3];
            bomb_set16(pv + 0x20, 600);
            if (--g_bomb_t[i] <= 0) { bomb_set16(pv + 0x20, 1); break; } /* 5 s up: it blows */
            if (!t || !enemy(t) || !rd8(t + 0x31)) t = g_bomb_target[i] = nearest_live(at, BOMB_REACH);
            if (!t) { bomb_fly(pv, at, 0.0f); break; }
            bomb_aim(t, d); /* its middle, as the game's own Bouncer aims */
            for (k = 0; k < 3; k++) d[k] -= at[k];
            bomb_fly(pv, d, BOMB_SPEED);
            break;
        }
        }
    }
}

/* The nearest enemy within `r` a shot can go for: shown and active (+0x31, the Bouncer's own test)
 * and one a seeker may steer at (+0x98). */
static uint32_t nearest_live(const float* p, float r) {
    uint32_t m, end = moby_end(), best = 0;
    float bd = r * r, d;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (enemy(m) && rd8(m + 0x31) && rd32(m + 0x98) && (d = dist2(m, p)) <= bd) bd = d, best = m;
    return best;
}

/* Megaturret Glove: its turrets' missiles (class 2690, shot_moby_create, func_0031D3E0, called by
 * megaturret_fire_shot) fly at pvars +0x60 (2.0, set by the call, the row's speed only aims them)
 * with their velocity at pvars +0; each new one of a Platinum Megaturret's gets both times 3. */
#define MISSILES 32
static uint32_t g_missile[MISSILES];
static int g_missile_next;
static void missiles_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 2690 || !turret_missile(m) || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < MISSILES && g_missile[i] != m; i++) {}
        if (i < MISSILES) continue;
        g_missile[g_missile_next++ % MISSILES] = m;
        wrf(pv + 0x68, rdf(pv + 0x68) * 3.0f); /* its top speed (UpdateTargetSeekingProjectile) */
        wrf(pv + 0x60, rdf(pv + 0x68));        /* at its top speed from the start */
        wrf(pv + 0x70, rdf(pv + 0x70) * 3.0f); /* its acceleration */
        {   /* its velocity at that speed (per tick: /60) */
            float v[3], l = 0.0f, g, s = rdf(pv + 0x68) * 0.016666668f;
            int n;
            for (k = 0; k < 3; k++) v[k] = rdf(pv + 4u * (uint32_t)k), l += v[k] * v[k];
            if (l > 0.0f) {
                for (g = l > 1.0f ? l : 1.0f, n = 0; n < 12; n++) g = 0.5f * (g + l / g);
                for (k = 0; k < 3; k++) wrf(pv + 4u * (uint32_t)k, v[k] / g * s);
            }
        }
    }
    for (i = 0; i < MISSILES; i++)
        if (g_missile[i] && (!live(g_missile[i]) || rd16(g_missile[i] + 0xAA) != 2690)) g_missile[i] = 0;
}

/* Tetrabomb Gun: its mines (class 1496, made by tetrabomb_gun_update's spread shot) move by pvars
 * +0 and ease it toward pvars +0x50 (hoverbomb_projectile_update): each new one of a Platinum
 * Tetrabomb Gun gets both times 2. */
#define MINES 16
static uint32_t g_mine[MINES];
static int g_mine_next;
static void mines_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, k;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!live(m) || rd16(m + 0xAA) != 1496 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < MINES && g_mine[i] != m; i++) {}
        if (i < MINES) continue;
        g_mine[g_mine_next++ % MINES] = m;
        for (k = 0; k < 3; k++) {
            wrf(pv + 4u * (uint32_t)k, rdf(pv + 4u * (uint32_t)k) * 2.0f);
            wrf(pv + 0x50 + 4u * (uint32_t)k, rdf(pv + 0x50 + 4u * (uint32_t)k) * 2.0f);
        }
    }
    for (i = 0; i < MINES; i++)
        if (g_mine[i] && (!live(g_mine[i]) || rd16(g_mine[i] + 0xAA) != 1496)) g_mine[i] = 0;
}

/* Multi-Star discs (0.0.49, the user's original spec: "double life / active time", 23 Nov: "twice as many
 * hits on a target before expiring"). Each disc is class 2170 (guided_rocket_create / _update,
 * L00_0041C2D0 / L00_0041CB80): its pvars +0x10 s16 life (300, counted down in state 0; at 0 it turns
 * back), +0x2C s16 hits so far (it turns back at 3, 2 at the last version). Each new disc of a Platinum
 * Multi-Star gets its life doubled once; its hits are counted by the mod and the game is shown
 * max(0, hits - limit), so the game's own check ends it at twice its limit. */
#define DISCS_MAX 32
static struct { uint32_t m; int16_t real, shown; } g_disc[DISCS_MAX];
static void discs_tick(void) {
    uint32_t m, end = moby_end(), pv;
    int i, lim;
    {
        uint32_t row = row_of(22);
        lim = row && rd8(row + 4u) ? 2 : 3; /* the row's byte +4 (the decomp's b4): set at the last version */
    }
    for (i = 0; i < DISCS_MAX; i++)
        if (g_disc[i].m && (!live(g_disc[i].m) || rd16(g_disc[i].m + 0xAA) != 2170)) g_disc[i].m = 0;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int16_t now;
        if (!live(m) || rd16(m + 0xAA) != 2170 || !in_ram(pv = rd32(m + 0x68))) continue;
        for (i = 0; i < DISCS_MAX && g_disc[i].m != m; i++) {}
        if (i == DISCS_MAX) { /* new: its life doubled once */
            for (i = 0; i < DISCS_MAX && g_disc[i].m; i++) {}
            if (i == DISCS_MAX) continue;
            g_disc[i].m = m, g_disc[i].real = (int16_t)rd16(pv + 0x2C), g_disc[i].shown = g_disc[i].real;
            if ((int16_t)rd16(pv + 0x10) > 0 && (int16_t)rd16(pv + 0x10) <= 0x12C) wr16(pv + 0x10, (uint16_t)((int16_t)rd16(pv + 0x10) + 0x12C));
        }
        now = (int16_t)rd16(pv + 0x2C);
        if (now != g_disc[i].shown) { /* hits since: counted, the game shown fewer */
            int16_t want;
            g_disc[i].real = (int16_t)(g_disc[i].real + (now > g_disc[i].shown ? now - g_disc[i].shown : 0));
            want = (int16_t)(g_disc[i].real > lim ? g_disc[i].real - lim : 0);
            wr16(pv + 0x2C, (uint16_t)want), g_disc[i].shown = want;
        }
    }
}

static void multistar_throw(void) {
    const uint32_t* t = D == &DISCS[2] ? ITEM_ANIM_PAL : D == &DISCS[1] ? ITEM_ANIM_NTSC2 : ITEM_ANIM_NTSC;
    int level = g_api->loaded_level();
    uint32_t m, end = moby_end(), ctx = 0, rec;
    typedef void (*anim_fn)(void);
    anim_fn f;
    float rate;
    if (!multistar_rooted() || (int32_t)rd32(D->ammo + 4u * 22u) <= 0) { g_ms_press = 0; return; }
    if ((int32_t)rd32(D->hero + 0x1240u) < 23) return;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && (rd16(m + 0xAA) == 2806 || rd16(m + 0xAA) == 2169)) { ctx = rd32(m + 0x68); break; }
    if (!in_ram(ctx) || rd8(m + 0x20) != 1 || rdf(ctx + 0xC) != 0.0f) return; /* kept: tried again next tick */
    if (level < 0 || level > 30 || !t[level] || !(f = (anim_fn)g_api->function_at(t[level]))) return;
    rec = g_record ? g_record(g_mod, 22) : 0;
    rate = in_ram(rec) ? rdf(rec + 0x54) : 0.0f;
    g_ms_press = 0;
    f();
    wr8(m + 0x20, 2);
    if (rate > 0.0f) wrf(ctx + 0xC, 1.0f / (rate * 1.5f)); /* Platinum: 50% faster than its own rate */
    wr32(ctx + 0x10, 8);
}
#include "zodiac.h"
/* Moby_RecordDeath: kills by the Blitz Cannon (fire rate) and the Megaturret (turret refresh). */
static void record_death(uint32_t moby, int32_t flags, int32_t arg) {
    int item = -1, i, foe;
    float p[3];
    uint32_t src = 0, info = rd32(moby + 0x24u);
    /* an enemy by its class record only: a dying one's state byte is past 0x80 already */
    foe = in_ram(moby) && moby != hero_moby() && in_ram(info) && (int16_t)rd16(info + 0x46u) == 5;
    for (i = 0; i < LAST; i++)
        if (g_last[i][0] == moby) item = (int)g_last[i][1], src = g_last[i][3], g_last[i][0] = 0;
    p[0] = rdf(moby + 0x10); p[1] = rdf(moby + 0x14); p[2] = rdf(moby + 0x18);
    if (foe) posted_credit(moby); /* 1.0.5: a kill the mod's hit finished: its weapon's */
    xp_before();
    rk_before(moby);
    g_bronze_percent = bronze_percent(moby);
    g_death_original(moby, flags, arg);
    g_bronze_percent = 0;
    xp_after(moby, item);
    rk_after(moby);
    if (!foe) return;
    kilonoid_clear(moby);
    if (item == 12 && fx(12) && xbomb_kind(src) < 0 && g_bomb_queue_n < XBOMBS) { /* a thrown Gold bomb's kill: one more bomb */
        g_bomb_queue[g_bomb_queue_n][0] = p[0], g_bomb_queue[g_bomb_queue_n][1] = p[1];
        g_bomb_queue[g_bomb_queue_n++][2] = p[2] + 1.0f;
    }
    if (item == 53 && fx(53)) wboost();
    if (item == 26 && fx(26)) {
        blitz_boost();
        if (chance(5)) { /* 5%: 2 ammo back, up to its max */
            uint32_t row = row_of(26);
            int32_t ammo = (int32_t)rd32(D->ammo + 4u * 26u), cap = in_ram(row) ? rd16(row + 0x8E) : 0;
            if (ammo < cap) wr32(D->ammo + 4u * 26u, (uint32_t)(ammo + 2 > cap ? cap : ammo + 2));
        }
    }
    if (item == 41 && fx(41)) turret_refresh(src, p);
}

/* HK22 smart targeting (Platinum HK22 only). The HK22's missiles (class 3329; the Seeker Gun's 1497 are left alone)
 * run UpdateHomingProjectile (L00_003AA708): pvars +0x14 the target, +0x74 a target waiting, +0x78
 * its wait in ticks (then it becomes +0x14 and the missile locks on). For each missile the Platinum
 * HK22 fires, with 3 or more enemies within 35 units in its sight (no wall between), the mod picks the nearest one no other HK22
 * missile has: a missile still launching gets it as its waiting target, 4 ticks after the one
 * before (the split-second between them); one that has locked on already is turned to it. */
#define HK_RANGE 35.0f
#define HK_STAGGER 4
static int g_hk_tick = -1, g_hk_volley;
static int hk_taken(uint32_t target) {
    uint32_t m, end = moby_end(), pv;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u)
        if (live(m) && rd16(m + 0xAA) == 3329 && in_ram(pv = rd32(m + 0x68)) &&
            (rd32(pv + 0x14) == target || rd32(pv + 0x74) == target))
            return 1;
    return 0;
}
/* The level's walls or ground on the line a-b. collision_line where OpenRAC answers it (in Going
 * Commando it may answer UNKNOWN); else the level's own collision triangles around the line
 * (collision_triangles), each tested against it (Moller-Trumbore). */
#define LINE_TRIS 2048
static openrac_collision_triangle g_line_tri[LINE_TRIS];
static int level_blocked(const float* a, const float* b) {
    float lo[3], hi[3], d[3];
    int i, k, n;
    openrac_line_hit h;
    if (g_api->collision_line) {
        h.size = sizeof h, h.hit = 0;
        if (g_api->collision_line(a, b, OPENRAC_LINE_LEVEL, -1, &h) == OPENRAC_HOOK_OK) return h.hit != 0;
    }
    if (!g_api->collision_triangles) return 0;
    for (k = 0; k < 3; k++) {
        lo[k] = (a[k] < b[k] ? a[k] : b[k]) - 0.1f, hi[k] = (a[k] < b[k] ? b[k] : a[k]) + 0.1f;
        d[k] = b[k] - a[k];
    }
    n = g_api->collision_triangles(lo, hi, g_line_tri, LINE_TRIS);
    if (n > LINE_TRIS) n = LINE_TRIS;
    for (i = 0; i < n; i++) {
        const float *p0 = g_line_tri[i].corners[0], *p1 = g_line_tri[i].corners[1], *p2 = g_line_tri[i].corners[2];
        float e1[3], e2[3], q[3], t[3], r[3], det, u, v, w;
        if (g_line_tri[i].moby != OPENRAC_COLLISION_LEVEL) continue;
        for (k = 0; k < 3; k++) e1[k] = p1[k] - p0[k], e2[k] = p2[k] - p0[k], t[k] = a[k] - p0[k];
        q[0] = d[1] * e2[2] - d[2] * e2[1], q[1] = d[2] * e2[0] - d[0] * e2[2], q[2] = d[0] * e2[1] - d[1] * e2[0];
        det = e1[0] * q[0] + e1[1] * q[1] + e1[2] * q[2];
        if (det > -1e-8f && det < 1e-8f) continue;
        u = (t[0] * q[0] + t[1] * q[1] + t[2] * q[2]) / det;
        if (u < 0.0f || u > 1.0f) continue;
        r[0] = t[1] * e1[2] - t[2] * e1[1], r[1] = t[2] * e1[0] - t[0] * e1[2], r[2] = t[0] * e1[1] - t[1] * e1[0];
        v = (d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) / det;
        if (v < 0.0f || u + v > 1.0f) continue;
        w = (e2[0] * r[0] + e2[1] * r[1] + e2[2] * r[2]) / det; /* along the line, 0 at a, 1 at b */
        if (w > 0.001f && w < 0.999f) return 1;
    }
    return 0;
}
/* Nothing of the level's walls or ground between `from` and the middle of moby `m` (1 up). */
static int clear_line(const float* from, uint32_t m) {
    float b[3];
    b[0] = rdf(m + 0x10), b[1] = rdf(m + 0x14), b[2] = rdf(m + 0x18) + 1.0f;
    return !level_blocked(from, b);
}
static void hk22_target(const pw_shot* s) {
    uint32_t missile, pv, m, end = moby_end(), best = 0;
    float p[3], d, bd = HK_RANGE * HK_RANGE;
    int n = 0;
    if (s->item != 24 || !fx(24) || s->slot < 0 || s->oclass != 3329) return;
    missile = moby_base() + 0x100u * (uint32_t)s->slot;
    if (!live(missile) || !in_ram(pv = rd32(missile + 0x68))) return;
    p[0] = rdf(missile + 0x10); p[1] = rdf(missile + 0x14); p[2] = rdf(missile + 0x18);
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        if (!enemy(m) || !rd32(m + 0x98) || (d = dist2(m, p)) > HK_RANGE * HK_RANGE || !clear_line(p, m)) continue;
        n++; /* 0x98: one a seeker can steer at (the game's own test) */
        if (d < bd && !hk_taken(m)) bd = d, best = m;
    }
    if (n < 3 || !best) return; /* fewer than 3: the game's own choice */
    if (g_hk_tick != g_now) g_hk_tick = g_now, g_hk_volley = 0;
    if (rd8(missile + 0x20) == 0 || !rd32(pv + 0x14)) {
        wr32(pv + 0x14, 0);
        wr32(pv + 0x74, best);
        wr32(pv + 0x78, (uint32_t)(1 + HK_STAGGER * g_hk_volley++));
    } else
        wr32(pv + 0x14, best);
}

/* Shots fired: the HK22's. */
static void on_fire(void* user, const pw_shot* s) {
    (void)user;
    hk22_target(s);
}

/* Shots ended: the Mini-Nuke's field, the Heavy Bouncer's ball that hit nothing. */
static void on_end(void* user, const pw_shot_end* e) {
    int i;
    (void)user;
    ryno_end(e->slot);
    if (e->item == 42 && fx(42) && e->reason != 3) field_at(e->pos);
    if (e->item == 27 && fx(27) && e->reason != 3 && e->slot >= 0) {
        /* a Megarocket Cannon's rocket only: its owner (pvars +0xC) is the gun, class 4100 (the
         * Minirocket Tube's is 1487; both fire class 1498) */
        uint32_t pv = rd32(moby_base() + 0x100u * (uint32_t)e->slot + 0x68u), gun = in_ram(pv) ? rd32(pv + 0xCu) : 0;
        for (i = 0; i < RINGS && g_ring[i][3] != 0.0f; i++) {}
        if (i < RINGS && in_ram(gun) && rd16(gun + 0xAA) == 4100) {
            g_ring[i][0] = e->pos[0]; g_ring[i][1] = e->pos[1]; g_ring[i][2] = e->pos[2];
            g_ring[i][3] = (float)(g_now + 2);
        }
    }
}

static int weapon_setting(int i, const char* what) {
    char key[40];
    int n = 0;
    const char* c;
    for (c = WEAPON_KEYS[i]; *c;) key[n++] = *c++;
    for (c = what; *c;) key[n++] = *c++;
    key[n] = 0;
    return se_setting(key);
}
static void fx_settings(void) {
    static const char* const GOLD_KEYS[5] = {"visibomb_gold_off", "teslaclaw_gold_off", "decoy_gold_off", "bombglove_gold_off", "walloper_gold_off"};
    int i;
    g_fx_off = g_look_off = 0;
    for (i = 0; i < 5; i++)
        if (se_setting(GOLD_KEYS[i])) g_fx_off |= bit(GOLD_ITEMS[i]);
    for (i = 0; i < 16; i++) {
        if (weapon_setting(i, "_effects_off")) g_fx_off |= bit(ITEMS[i]);
        if (weapon_setting(i, "_visuals_off")) g_look_off |= bit(ITEMS[i]);
    }
    g_obs_off = 0;
    for (i = 0; i < TIER_WEAPONS; i++) { /* "<key>_obsidian_off": the Carbonox X look */
        static const char* const OBS_KEYS[TIER_WEAPONS] = {"lancer", "nuke", "multistar", "hk22", "vaporizer", "megaturret",
            "blitz", "kilonoid", "meteor", "bouncer", "megarocket", "plasma", "tetrabomb", "tankbot", "tesla", "teslaclaw",
            "bombglove", "walloper", "visibomb", "decoy", "ryno", "zodiac", "clankshocker", "sheepinator"};
        char key[48];
        int n = 0;
        const char* c;
        for (c = OBS_KEYS[i]; *c; c++) key[n++] = *c;
        for (c = "_obsidian_off"; *c; c++) key[n++] = *c;
        key[n] = 0;
        if (se_setting(key)) g_obs_off |= bit(TW[i].item);
    }
    g_xp_grelbin = se_setting("xp_grelbin_protopets");
    g_xp_slow = se_setting("xp_slow_weapons");
    g_xp_arena = se_setting("xp_arena_bosses");
    g_xp_mech = se_setting("xp_snivelak_mech");
    g_xp_barlow = se_setting("xp_barlow");
    g_xp_half = se_setting("xp_half_gadgets");
    g_zod_real = se_setting("zodiac_real_damage");
    g_ryno_on = se_setting("ryno_ricochet");
    zodiac_culling(se_setting("zodiac_all_around"));
    g_bronze_on = se_setting("bronze_bolts");
    g_cobalt_on = se_setting("cobalt_bolts");
}

static void fx_start(const openrac_api* api, openrac_mod* mod) {
    on_fire_fn on_fire_ = (on_fire_fn)entry(api, OFF_ON_FIRE, 29);
    on_end_fn on_end_ = (on_end_fn)entry(api, OFF_ON_END, 29);
    g_record = (record_fn)entry(api, OFF_RECORD, 29);
    if (!on_fire_ || !on_end_ || !g_record) {
        log_("OpenRAC older than mod interface 1.29: no Platinum weapon effects", 0);
        return;
    }
    on_fire_(mod, on_fire, 0);
    on_end_(mod, on_end, 0);
    g_spawn_live = (spawn_live_fn)entry(api, offsetof(openrac_api, moby_spawn_live), 29);
    { /* 0.0.67: the RYNO II's ricochet rockets need spare moby slots (moby_spawn_live keeps 32) */
        typedef int (*pool_fn)(openrac_mod*, int);
        pool_fn raise = (pool_fn)entry(api, offsetof(openrac_api, moby_pool_raise), 27);
        if (raise) raise(mod, 64);
    }
    if (OPENRAC_RAC2_HOOK(api, mod, Hero_TakeDamage, pool_damage, &g_damage_original) != OPENRAC_HOOK_OK)
        log_("no Hero_TakeDamage hook point: enemies' damage to Ratchet as the game's", 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_NanotechBall_Update, nano_update, &g_nano_original) != OPENRAC_HOOK_OK)
        log_("no Moby_NanotechBall_Update hook point: nanotech heals as the game's", 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_PostHit, post_hit, &g_post_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Moby_RecordDeath, record_death, &g_death_original) != OPENRAC_HOOK_OK)
        log_("no Moby_PostHit / Moby_RecordDeath hook point: no Platinum weapon effects", 0);
}

/* --- the tick ------------------------------------------------------------------------------- */

static void read_settings(void* user) {
    (void)user;
    S.refund = se_setting("slim_refund");
    S.rar = se_setting("raritanium_x3");
    S.blitz_flash = se_setting("blitz_flash_off"), S.zodiac_flash = se_setting("zodiac_flash_off"); /* 1.0.17: flash_post (bronze.h) */
    S.hk22_flash = se_setting("hk22_flash_off"); /* 1.0.25: sf_kind (bronze.h) */
    S.vaporizer_flash = se_setting("vaporizer_flash_off"), S.nano_flash = se_setting("nanotech_flash_off"); /* 1.0.27 */
    S.nuke_flash = se_setting("mininuke_flash_off"); /* 1.1.1 */
    S.hud_edges = se_setting("hud_edges"); /* 1.0.6: OpenRAC's HUD at Edges (the Raritanium counter follows) */
    S.vehicle = se_setting("mining_vehicle");
    fx_settings();
}

/* --- Gold Bolts: five on Barlow ------------------------------------------------------------------ *
 * Real Platinum Bolts (class 1134) spawned at five places on Barlow, given a placed bolt's private
 * data (pvars +0 / +0xC their entry in Barlow's row of the collected table, +0x10 their home) and
 * let go, so the game's own code floats, glows and collects them; drawn in a gold tint. Barlow's
 * own two Platinum Bolts are entries 0 and 1 and are never touched; ours use 2 and 3, held at 0, so
 * a Gold Bolt never counts as a Platinum Bolt: the one whose entry is set is counted as a Gold Bolt
 * instead (bits 59-63 of the save's bits, kept in the book with the Platinum weapons; bit 58 marks
 * the bits as this version's). One gone without its entry set (a death's restart) is made again.
 * The game's pickup message (platinum_bolt_update: value_set_entry_by_index(0x124B)) reads
 * "You found an old Gold Bolt!" for a Gold Bolt: its text, any that names the metal ("latin": every
 * language's), while a Gold entry is set and 4 s after. */
#define GOLD_COUNT 5
#define GOLD_ENTRY 3u   /* pvars +0xC's low half (non-zero: no first-bolt scene), as before */
#define GOLD_CAUGHT 0xEu /* pvars: the byte the game sets as it is caught */
#define GOLD_BIT 59
#define GOLD_MARK 58          /* the Gold bits are this version's (test builds left stray ones) */
#define GOLD_RESET 57         /* 0.10.3's one-time reset of the Gold Bolts and Gold weapons done */
#define GOLD_RESET2 56        /* Slim's Endgame 0.0.13's one-time reset of the Gold Bolt count (Barlow's five gone) */
#define GOLD_LEVEL 4          /* Barlow */
#define BOLT_CLASS 1134       /* the Platinum Bolt */
static int g_gold_shine[GOLD_COUNT] = {-1, -1, -1, -1, -1}; /* the slot given the chromeless model */
static int g_gold_slot[GOLD_COUNT], g_gold_got[GOLD_COUNT], g_gold_level = -2, g_gold_popup = -1000, g_popup_logged;
typedef struct { int level; float at[3]; } gbolt;
/* 0.0.95: the five places the user set with the Gold Placer (13 Dec, their gold_bolts.txt), fixed now the placer is
 * gone (before, a player without that file had no Gold Bolts): Oozla, Notak, Dobbo, Boldan, Smolg */
static const gbolt g_gb[GOLD_COUNT] = {
    {1, {383.30f, 391.25f, 112.55f}}, {6, {210.17f, 119.02f, 53.67f}}, {9, {226.89f, 495.41f, 326.83f}},
    {13, {288.25f, 200.27f, 121.78f}}, {17, {603.97f, 407.97f, 159.53f}}};
/* 1.0.2: where each is this level visit (gold_place: Oozla's moved off its crates) */
static float g_gold_at[GOLD_COUNT][3];
static int g_gold_at_level[GOLD_COUNT] = {-2, -2, -2, -2, -2};
static int g_gold_mat = 0; /* 1.0.2: the material the port took for the Gold Bolts: 0 not tried, 1 paint with effects, 2 paint, 3 tint */
static int gold_count(void) {
    int i, n = 0;
    for (i = 0; i < GOLD_COUNT; i++) n += (int)((g_platinum >> (GOLD_BIT + i)) & 1u);
    return n;
}
static int gold_here(void) { /* a Gold Bolt placed on this level */
    int i;
    for (i = 0; i < GOLD_COUNT; i++) if (g_gb[i].level == g_level) return 1;
    return 0;
}
/* 1.0.1: a live Gold Bolt the game has just caught (its own pvars +0xE, set as it is caught: gold_bolt_spawn) */
static int gold_caught(int i) {
    uint32_t m, pv;
    if (g_gold_slot[i] < 0) return 0;
    m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
    pv = rd32(m + 0x68);
    return rd16(m + 0xAA) == BOLT_CLASS && in_ram(pv) && rd8(pv + GOLD_CAUGHT) != 0;
}
static int gold_entry_set(void) {
    int i;
    for (i = 0; i < GOLD_COUNT; i++) if (g_gb[i].level == g_level && gold_caught(i)) return 1;
    return 0;
}

/* --- the Gold weapons: five displays in the Gadgetron room on Barlow ------------------------------ *
 * Each Gold weapon's preview model (its row +0x14, the class the vendor shows) spawned, turning,
 * drawn gold. Near one, the game's own notice box asks Triangle to buy it (the vendor's notice
 * text, the mod's words: a line break (\x01) after "for", "Gold Bolt" in the game's text colour
 * nearest gold) when the weapon is owned (any version) and not Gold yet; Triangle (kept from the
 * game) takes its bolts and 1 Gold Bolt (Gold Bolts collected less Gold weapons owned) and sets its
 * bit. A Gold weapon bought: its display gone. */
static const char* const GOLD_NAME[GOLD_COUNT] = {"Visibomb", "Tesla Claw", "Decoy Glove", "Bomb Glove", "Walloper"};
static const int32_t GOLD_PRICE[GOLD_COUNT] = {250000, 300000, 200000, 125000, 75000};
/* g_text_color_table (D_001A89B0, the boot program's: read through R(), as the font reads the loaded
 * level's copy; 0.9.19-0.0.18 read it raw and found text). PAL's by the region's +0xB0 (g_nGameState
 * 0x1A8BB0 -> 0x1A8C60); 0x1A8A30 tried after it. Entry k is text code 8 + k. */
static const uint32_t TEXT_COLOURS[3] = {0x1A89B0u, 0x1A89B0u, 0x1A8A60u};
#define DISPLAY_REACH 1.8f
static char g_gold_prompt_buf[128];
static const int32_t GOLD_PRICE_HARD[GOLD_COUNT] = {300000, 375000, 250000, 175000, 100000}; /* the user's (13 Dec): Visibomb, Bomb Glove, Walloper set; the others +25% */
static int32_t gold_price(int i) { /* 1.1.1: through other mods' price filters (b 0: the game sells no Gold weapon) */
    int32_t p = g_mode == 2 ? GOLD_PRICE_HARD[i] : GOLD_PRICE[i];
    return se_filtered(SE_FILTER_PRICE) ? se_i32(se_filter(SE_FILTER_PRICE, GOLD_ITEMS[i], 0, (double)p)) : p;
}
static const char* g_gold_prompt;
static int g_gold_tri_was;
static int gold_available(void) {
    int i, n = gold_count();
    for (i = 0; i < GOLD_COUNT; i++) n -= (int)((g_platinum >> GOLD_ITEMS[i]) & 1u);
    return n < 0 ? 0 : n;
}
/* Gold in the game's text: the colour table's last entry (code 15) set to gold while a Gold prompt is
 * up (gold_colour(1)) and given back as it goes (gold_colour(0)). The table is checked first: eight
 * colours, their alpha 0x80 or less. */
static uint32_t g_colours, g_colour_saved;
static int g_relic_on; /* the relic line up with its gold words (hudbox.h) */
static int g_colour_on;
static uint32_t colour_table(void) {
    static const uint32_t PAL_ALT = 0x1A8A30u;
    uint32_t t;
    int k, tries;
    for (tries = 0; tries < 2; tries++) {
        t = R(tries ? PAL_ALT : TEXT_COLOURS[D - DISCS]);
        for (k = 1; k < 8 && in_ram(t); k++) if ((rd32(t + 4u * (uint32_t)k) >> 24) > 0x80u) break;
        if (in_ram(t) && k == 8) return t;
        if (D - DISCS != 2) break;
    }
    return 0;
}
/* The gold given the brightness of the text around it: the HUD's gold (200, 160, 40) scaled so its
 * brightest channel matches the brightest of the colour it replaces and of the text's own colour
 * (entry 0, the colour the font last drew with). 0.0.19-0.0.20 used a fixed half (0x80 as full), too dark. */
static uint32_t max_channel(uint32_t c) {
    uint32_t r = c & 0xFF, g = c >> 8 & 0xFF, b = c >> 16 & 0xFF;
    return r > g ? (r > b ? r : b) : (g > b ? g : b);
}
static uint32_t gold_rgb(void) {
    uint32_t m = max_channel(g_colour_saved), w = max_channel(rd32(g_colours));
    if (w > m) m = w;
    if (m < 0x80u) m = 0x80u;
    return (g_colour_saved & 0xFF000000u) | (40u * m / 200u) << 16 | (160u * m / 200u) << 8 | (m > 255u ? 255u : m);
}
static void gold_colour(int on) {
    if (on && !g_colour_on) {
        if (!(g_colours = colour_table())) return;
        g_colour_saved = rd32(g_colours + 28u), g_colour_on = 1;
    } else if (!on && g_colour_on) {
        wr32(g_colours + 28u, g_colour_saved);
        g_colour_on = 0;
    }
    if (g_colour_on) {
        uint32_t want = gold_rgb(), now = rd32(g_colours + 28u);
        if ((want & 0xFFFFFFu) > (now & 0xFFFFFFu) || now == g_colour_saved) wr32(g_colours + 28u, want);
    }
}
static void gold_prompt(int i) {
    char* b = g_gold_prompt_buf;
    int n = 0, gold = colour_table() != 0;
    const char* c;
    for (c = "\x12 Buy the "; *c; c++) b[n++] = *c;
    if (gold) b[n++] = 15;
    for (c = "Gold "; *c; c++) b[n++] = *c;
    for (c = GOLD_NAME[i]; *c; c++) b[n++] = *c;
    if (gold) b[n++] = 8;
    for (c = " for\x01"; *c; c++) b[n++] = *c;
    put_number(b, &n, gold_price(i));
    for (c = " bolts and 1 "; *c; c++) b[n++] = *c;
    if (gold) b[n++] = 15;
    for (c = "Gold Bolt"; *c; c++) b[n++] = *c;
    if (gold) b[n++] = 8;
    b[n] = 0;
    g_gold_prompt = b;
}

/* --- the Gold weapons' displays ------------------------------------------------------------------- *
 * Each Gold weapon is shown where it is sold: its model, in a gold tint with an added gold shell (the
 * glow) and a spark now and then, horizontal, turning slowly, about Ratchet's knee height. The models
 * are OpenRAC's own: the levels it extracted from the player's disc hold every weapon Ratchet carries
 * (port/<disc>/level_NN/mobys/moby_<class>.glb, with their textures), copied at a level's load into the
 * mod's folder (cache/NN/) and drawn as props (nothing of the game's is shipped with the mod), at the
 * user's places (g_disp; 0.0.95: the Gold Placer is gone, the places are fixed). Near a display
 * of a weapon owned and not Gold yet, the game's notice box asks Triangle to buy it (displays_tick). */
#define DISP_KNEE 0.45f  /* above his feet */
#define DISP_SPIN 0.02f  /* a tick at 60 a second */
typedef struct { int level, g; float at[3], face; } gdisp;
static const gdisp g_disp[GOLD_COUNT] = { /* the user's places (28 Nov), Barlow's Gadgetron room */
    {4, 3, {351.02f, 237.99f, 57.45f}, 3.00f}, /* Bomb Glove */
    {4, 1, {356.83f, 243.73f, 57.45f}, 1.76f}, /* Tesla Claw */
    {4, 0, {354.40f, 242.94f, 57.45f}, 2.05f}, /* Visibomb */
    {4, 4, {351.62f, 239.84f, 57.45f}, 2.75f}, /* Walloper */
    {4, 2, {352.98f, 241.61f, 57.45f}, 2.37f}, /* Decoy Glove */
};
static int g_disp_glow[GOLD_COUNT] = {-1, -1, -1, -1, -1};
static int g_disp_prop[GOLD_COUNT][2], g_disp_level = -2, g_cached[GOLD_COUNT], g_cache_tried[GOLD_COUNT];
static const int GOLD_CLASS[GOLD_COUNT] = {163, 177, 562, 192, 180}; /* each row's +0x14 (the vendor's preview class), every disc */
/* each model's middle (model units, from its bounds) */
static const float GOLD_MID[GOLD_COUNT][3] = {
    {0.555f, -3.170f, -0.831f}, {0.515f, -3.354f, 0.002f}, {0.368f, -1.608f, 0.328f}, {0.526f, -1.808f, 0.359f},
    {0.228f, -1.879f, 0.003f}};
static char g_root[512];
static int g_root_n = -1;
static float g_spin;
static uint32_t g_rng = 1u;

static int sappend(char* b, int n, int max, const char* s) {
    while (*s && n < max - 1) b[n++] = *s++;
    b[n] = 0;
    return n;
}
/* The mod's folder (<mod>/lib/<platform>/<library>: three separators up), with a separator at its end. */
static int mod_root(void) {
    int n, ups = 0;
    if (g_root_n >= 0) return g_root_n;
    g_root_n = 0;
#if defined(_WIN32)
    {
        void* self = 0;
        if (!GetModuleHandleExA(6, (const char*)&mod_root, &self)) return 0;
        n = (int)GetModuleFileNameA(self, g_root, sizeof g_root);
        if (n <= 0 || n >= (int)sizeof g_root - 1) return 0;
    }
#else
    {
        Dl_info info;
        if (!dladdr((const void*)&mod_root, &info) || !info.dli_fname) return 0;
        for (n = 0; info.dli_fname[n] && n < (int)sizeof g_root - 1; n++) g_root[n] = info.dli_fname[n];
    }
#endif
    while (n > 0 && ups < 3)
        if (g_root[--n] == '/' || g_root[n] == '\\') ups++;
    if (ups < 3) return 0;
    g_root[++n] = 0;
    return g_root_n = n;
}
static int copy_file(const char* from, const char* to) {
    static char buf[65536];
    FILE *a = fopen(from, "rb"), *b;
    size_t k;
    int ok = 1;
    if (!a) return 0;
    if (!(b = fopen(to, "wb"))) { fclose(a); return 0; }
    while ((k = fread(buf, 1, sizeof buf, a)) > 0) ok &= fwrite(buf, 1, k, b) == k;
    fclose(a), fclose(b);
    return ok;
}
/* Copies the level's model of Gold weapon i and its textures into cache/NN/ (once a session per level). */
static int cache_model(int i) {
    static char json[8192];
    char src[640], dst[640], lv[4];
    int ns, nd, k, n;
    FILE* f;
    if (g_cached[i] || g_cache_tried[i]) return g_cached[i];
    g_cache_tried[i] = 1;
    if (!mod_root() || g_api->api_minor < 33 || g_api->size < offsetof(openrac_api, game_data_dir) + sizeof(void*) ||
        !g_api->game_data_dir)
        return 0;
    ns = g_api->game_data_dir(g_mod, "rac2", src, 400);
    if (ns <= 0 || ns >= 400) return 0;
    lv[0] = (char)('0' + g_level / 10), lv[1] = (char)('0' + g_level % 10), lv[2] = 0;
    ns = sappend(src, ns, sizeof src, "/port/");
    ns = sappend(src, ns, sizeof src, D->version);
    ns = sappend(src, ns, sizeof src, "/level_");
    ns = sappend(src, ns, sizeof src, lv);
    nd = sappend(dst, 0, sizeof dst, g_root);
    nd = sappend(dst, nd, sizeof dst, "cache"), MAKE_DIR(dst);
    nd = sappend(dst, nd, sizeof dst, "/"), nd = sappend(dst, nd, sizeof dst, lv), MAKE_DIR(dst);
    sappend(dst, nd, sizeof dst, "/mobys"), MAKE_DIR(dst);
    sappend(dst, nd, sizeof dst, "/textures"), MAKE_DIR(dst);
    { /* the model */
        char name[32];
        int m = sappend(name, 0, sizeof name, "/mobys/moby_");
        put_int(name, &m, GOLD_CLASS[i]);
        name[m] = 0, sappend(name, m, sizeof name, ".glb");
        sappend(src, ns, sizeof src, name);
        sappend(dst, nd, sizeof dst, name);
        if (!copy_file(src, dst)) {
            log_("Gold display: no model in OpenRAC's extracted level here: ", src);
            return 0;
        }
    }
    /* its textures: each "uri":"../textures/<file>" in its JSON chunk */
    if (!(f = fopen(dst, "rb"))) return 0;
    n = (int)fread(json, 1, sizeof json - 1, f);
    fclose(f);
    json[n < 0 ? 0 : n] = 0;
    for (k = 20; k < n; k++) {
        static const char U[] = "\"uri\":\"../textures/";
        char file[96];
        int j, m = 0;
        for (j = 0; U[j] && json[k + j] == U[j]; j++) {}
        if (U[j]) continue;
        for (k += j; k < n && json[k] != '"' && m < 90; k++) file[m++] = json[k];
        file[m] = 0;
        j = sappend(src, ns, sizeof src, "/textures/"), sappend(src, j, sizeof src, file);
        j = sappend(dst, nd, sizeof dst, "/textures/"), sappend(dst, j, sizeof dst, file);
        copy_file(src, dst);
    }
    return g_cached[i] = 1;
}

/* The Bronze Bolts' model: the 1000-bolt coin's (class 0x13, the user's pick, 13 Dec), as the game has
 * it (0.0.41: the user dropped the bronze texture, "it's ruining the look"; the paint gives the colour).
 * A model handle for the level (-1 none); level_model, below, makes it. */
static int level_model(int cls, int drop);
static int g_bronze_model = -2, g_bronze_model_level = -2;
static int bronze_model(void) {
    if (g_bronze_model_level != g_level) g_bronze_model_level = g_level, g_bronze_model = -2;
    if (g_bronze_model == -2 && (g_bronze_model = level_model(19, 0)) < 0) log_("Bronze Bolt: no 1000-bolt model here", 0);
    return g_bronze_model;
}
/* 0.0.64: Cobalt's coin, the 1000-bolt model without its chrome mesh (whose gold no material reaches) */
static int g_cobalt_model = -2, g_cobalt_model_level = -2;
static int cobalt_model(void) {
    if (g_cobalt_model_level != g_level) g_cobalt_model_level = g_level, g_cobalt_model = -2;
    if (g_cobalt_model == -2 && (g_cobalt_model = level_model(19, 1)) < 0) log_("Cobalt Bolt: no 1000-bolt model here", 0);
    return g_cobalt_model;
}

/* A class's model without its chrome (0.0.37; the user: as Model Swap Framework took the shine off its
 * armors, whose chrome is a "_metal" mesh repeating the body's triangles): the class's own glb from the
 * level OpenRAC extracted from the player's disc, its "_metal" node left without mesh and skin, and its
 * textures named by their place in the level's folder (the same path the level reads them by, so a
 * texture the game swaps, the ship's paint job, stays the one drawn), written to
 * cache/NN/matte/moby_<class>.glb. A model handle for the level (-1 none). */
static int memcmp_(const char* a, const char* b, int n) {
    while (n-- > 0) if (*a++ != *b++) return 1;
    return 0;
}
static int level_model(int cls, int drop) {
    static char glb[131072], out[180000];
    char src[640], dir[600], dst[640], lv[4], num[12], rel[80];
    int nd, nl, k, n, jl, o, dropped = 0, i;
    FILE* f;
    if (!mod_root() || g_api->api_minor < 33 || g_api->size < offsetof(openrac_api, moby_model_slot) + sizeof(void*) ||
        !g_api->model_create || !g_api->game_data_dir || g_level < 0 || g_level > 99)
        return -1;
    nl = g_api->game_data_dir(g_mod, "rac2", dir, 400);
    if (nl <= 0 || nl >= 400) return -1;
    lv[0] = (char)('0' + g_level / 10), lv[1] = (char)('0' + g_level % 10), lv[2] = 0;
    i = 0, put_int(num, &i, cls), num[i] = 0;
    nl = sappend(dir, nl, sizeof dir, "/port/"), nl = sappend(dir, nl, sizeof dir, D->version);
    nl = sappend(dir, nl, sizeof dir, "/level_"), nl = sappend(dir, nl, sizeof dir, lv);
    for (k = 0; k < nl; k++) if (dir[k] == '\\') dir[k] = '/'; /* a JSON string as it is; the port's paths are normalised */
    k = sappend(src, sappend(src, sappend(src, 0, sizeof src, dir), sizeof src, "/mobys/moby_"), sizeof src, num);
    sappend(src, k, sizeof src, ".glb");
    nd = sappend(dst, 0, sizeof dst, g_root);
    nd = sappend(dst, nd, sizeof dst, "cache"), MAKE_DIR(dst);
    nd = sappend(dst, nd, sizeof dst, "/"), nd = sappend(dst, nd, sizeof dst, lv), MAKE_DIR(dst);
    nd = sappend(dst, nd, sizeof dst, drop ? "/matte" : "/own"), MAKE_DIR(dst);
    sappend(dst, sappend(dst, sappend(dst, nd, sizeof dst, "/moby_"), sizeof dst, num), sizeof dst, ".glb");
    if (!(f = fopen(src, "rb"))) return -1;
    n = (int)fread(glb, 1, sizeof glb, f);
    fclose(f);
    if (n < 20 || n >= (int)sizeof glb) return -1;
    jl = (int)((uint8_t)glb[12] | (uint8_t)glb[13] << 8 | (uint8_t)glb[14] << 16 | (uint32_t)(uint8_t)glb[15] << 24);
    if (jl <= 0 || 20 + jl > n) return -1;
    for (k = 20; k + 8 <= 20 + jl; k++) /* {"name":"moby_N_metal","mesh":1,"skin":0}: its mesh and skin blanked */
        if (drop && !memcmp_(glb + k, "_metal\"", 7) && glb[k + 7] == ',') {
            int e = k + 7;
            while (e < 20 + jl && glb[e] != '}' && glb[e] != '{') e++;
            if (e < 20 + jl && glb[e] == '}') {
                for (i = k + 7; i < e; i++) glb[i] = ' ';
                dropped++;
            }
        }
    if (drop && !dropped) return -1; /* no chrome: its own model stands */
    for (o = 20, k = 20; k < 20 + jl && o < (int)sizeof out - 700; k++) { /* the JSON, its textures' paths the level's */
        if (!memcmp_(glb + k, "\"uri\":\"../", 10)) {
            for (i = 0; i < 7; i++) out[o++] = glb[k + i];
            for (i = 0; i < nl; i++) out[o++] = dir[i];
            out[o++] = '/', k += 9;
            continue;
        }
        out[o++] = glb[k];
    }
    while ((o - 20) & 3) out[o++] = ' ';
    jl = o - 20; /* the JSON chunk's new length */
    k = 20 + (int)((uint8_t)glb[12] | (uint8_t)glb[13] << 8 | (uint8_t)glb[14] << 16 | (uint32_t)(uint8_t)glb[15] << 24);
    if (o + (n - k) > (int)sizeof out) return -1;
    for (i = 0; i < 12; i++) out[i] = glb[i];
    for (i = k; i < n; i++) out[o++] = glb[i]; /* the BIN chunk as it was */
    out[8] = (char)o, out[9] = (char)(o >> 8), out[10] = (char)(o >> 16), out[11] = (char)(o >> 24);
    out[12] = (char)jl, out[13] = (char)(jl >> 8), out[14] = (char)(jl >> 16), out[15] = (char)(jl >> 24);
    out[16] = 'J', out[17] = 'S', out[18] = 'O', out[19] = 'N';
    if (!(f = fopen(dst, "wb"))) return -1;
    fwrite(out, 1, (size_t)o, f);
    fclose(f);
    k = sappend(rel, 0, sizeof rel, "cache/"), k = sappend(rel, k, sizeof rel, lv);
    sappend(rel, sappend(rel, sappend(rel, k, sizeof rel, drop ? "/matte/moby_" : "/own/moby_"), sizeof rel, num), sizeof rel, ".glb");
    k = g_api->model_create(g_mod, rel);
    if (k < 0) log_("a model without chrome was refused: ", rel);
    return k < 0 ? -1 : k;
}
#define matte_model(cls) level_model(cls, 1)
static int g_gold_model = -2, g_gold_model_level = -2;
static int gold_model(void) {
    if (g_gold_model_level != g_level) g_gold_model_level = g_level, g_gold_model = -2;
    if (g_gold_model == -2) {
        g_gold_model = matte_model(BOLT_CLASS);
        log_(g_gold_model >= 0 ? "Gold Bolt: its chrome taken off" : "Gold Bolt: no model without chrome here (its shine kept)", 0);
    }
    return g_gold_model;
}
/* The slot's model: the Gold Bolt's without chrome (on), or the class's own again (off). */
static void gold_shine_off(int slot, int on) {
    openrac_moby_model mm;
    int j, model = on ? gold_model() : -1;
    if (slot < 0 || (on && model < 0) || g_api->api_minor < 33 || g_api->size < offsetof(openrac_api, moby_model_slot) + sizeof(void*) ||
        !g_api->moby_model_slot)
        return;
    for (j = 0; j < (int)sizeof mm; j++) ((uint8_t*)&mm)[j] = 0;
    mm.size = sizeof mm, mm.model = model;
    mm.matrix[0] = mm.matrix[5] = mm.matrix[10] = mm.matrix[15] = 1.0f;
    g_api->moby_model_slot(g_mod, slot, &mm);
}

/* The Gold Bolts (0.0.18): the game's own Platinum Bolt (class 1134) at each place the user set,
 * as 0.9.11 made them on Barlow, -1 at +4 and +8, its home at +0x10, then the game's own update (moby_drive off).
 * 1.0.1: the game marks a bolt caught with g_level_progress_flags[pvars[0] + 4 * level] = 1, and 0.0.18-1.0.0 made
 * that entry 3 of the planet's row and cleared entry 3 on every planet each tick, so a planet's real fourth Platinum
 * Bolt (Endako, Dobbo, Grelbin ...) was uncollected on each load (testers, 26 Dec). Now pvars[0] points that byte at
 * the bolt's own pvars +0xE (the unused top of +0xC, as Model Swap Framework's flight parts do): the Platinum Bolt
 * table and the save are never touched, and the bolt is marked got when its byte is set; a got
 * bolt gone is collected (its Gold bit, kept when the game next saves); gone and not got (a restart),
 * it is made again. Gold (TINT) with the race item box's glow.
 * Notak's (level 6): over Thermanator-frozen water. The level's Therm Water mobys (class 4018, pvars
 * +0x14 "frozen", Wrench's update4018): the nearest to the bolt says. Not frozen: no bolt (taken away
 * if it was up), its glow at 15%. */
#define THERM_WATER 4018
#define THERM_POOL 4054 /* the fountain's wading pool the Notak Gold Bolt sits over: the same update (effect_group_update), the same pvars */
static int g_frozen_was = -1;
static int water_frozen(const float at[3]) {
    uint32_t m, end = moby_end(), best = 0, v;
    float bd = 1e12f;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        float dx, dy;
        int c = rd16(m + 0xAA);
        if ((c != THERM_WATER && c != THERM_POOL) || rd8(m + 0x20) >= 0x80) continue;
        dx = rdf(m + 0x10) - at[0], dy = rdf(m + 0x14) - at[1];
        if (dx * dx + dy * dy < bd) bd = dx * dx + dy * dy, best = m;
    }
    if (!best || !in_ram(v = rd32(best + 0x68))) return 0;
    return rd8(v + 0x14) != 0;
}
static void displays_tick_inner(void);
static void displays_tick(void) {
    static int level = -2;
    if (level != g_level) level = g_level, g_colour_on = 0; /* a new level: its own copy of the table */
    displays_tick_inner();
    gold_colour((g_gold_near && g_gold_prompt == g_gold_prompt_buf) || g_relic_on || g_now - g_gold_popup <= 4 * SECOND);
}
/* 1.0.2 (the user: Oozla's Gold Bolt too easily caught breaking the crates beside it): on Oozla it is moved 1 unit (1.0.6, the
 * user: halfway back from 1.0.2's 2)
 * along the ground away from the middle of the crates (classes 500-512) within 6 units of its place, once a level
 * visit, at its first spawn (the level's crates whole then). Elsewhere, and with no crate near, its place as set. */
static void gold_place(int i) {
    uint32_t m, end = moby_end();
    float cx = 0.0f, cy = 0.0f, dx, dy, l;
    int k, n = 0;
    if (g_gold_at_level[i] == g_level) return;
    g_gold_at_level[i] = g_level;
    for (k = 0; k < 3; k++) g_gold_at[i][k] = g_gb[i].at[k];
    if (g_gb[i].level != 1) return;
    for (m = moby_base(); in_ram(m) && m + 0x100u <= end; m += 0x100u) {
        int c = rd16(m + 0xAA);
        if (c < 500 || c > 512 || rd8(m + 0x20) >= 0x80) continue;
        dx = rdf(m + 0x10) - g_gb[i].at[0], dy = rdf(m + 0x14) - g_gb[i].at[1];
        if (dx * dx + dy * dy <= 36.0f && rdf(m + 0x18) - g_gb[i].at[2] < 4.0f && g_gb[i].at[2] - rdf(m + 0x18) < 4.0f) cx += rdf(m + 0x10), cy += rdf(m + 0x14), n++;
    }
    if (!n) return;
    dx = g_gb[i].at[0] - cx / (float)n, dy = g_gb[i].at[1] - cy / (float)n;
    if ((l = sqrtf_(dx * dx + dy * dy)) < 0.05f) return;
    g_gold_at[i][0] += dx / l * 1.0f, g_gold_at[i][1] += dy / l * 1.0f;
    {
        char b[96];
        int q = sappend(b, 0, sizeof b, "Oozla Gold Bolt: moved 1 unit off ");
        put_int(b, &q, n), q = sappend(b, q, sizeof b, " crate(s), now x100 "), put_int(b, &q, (int)(g_gold_at[i][0] * 100.0f));
        q = sappend(b, q, sizeof b, " "), put_int(b, &q, (int)(g_gold_at[i][1] * 100.0f));
        b[q] = 0, log_(b, 0);
    }
}
static void gold_material(uint32_t m);
/* 1.0.2 (a tester: "an old Gadgetron relic was on Oozla" in Challenge Mode 1 with every Gold Bolt collected): a challenge
 * mode game has no save clock until it is first saved, so watch_clock holds the carried bits aside (g_carried) and the
 * mod's bits read 0 until then: Oozla's notice showed and its Gold Bolt would have come back. Until that first save,
 * neither. */
static int gold_carry_pending(void) { return g_from_nothing && g_carried; }
static void gold_bolt_spawn(int i) {
    openrac_moby pose;
    uint32_t m, pv;
    int k;
    for (k = 0; k < (int)sizeof pose; k++) ((uint8_t*)&pose)[k] = 0;
    pose.size = sizeof pose, pose.scale = 0.1477f;
    gold_place(i);
    for (k = 0; k < 3; k++) pose.position[k] = g_gold_at[i][k];
    g_gold_slot[i] = g_api->moby_spawn(g_mod, BOLT_CLASS, &pose), g_gold_got[i] = 0;
    if (g_gold_slot[i] < 0) { g_gold_slot[i] = -2; return; }
    m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
    pv = rd32(m + 0x68);
    if (!in_ram(pv)) { g_api->moby_kill(g_mod, g_gold_slot[i]), g_gold_slot[i] = -2; return; }
    wr32(pv + 0x0, pv + GOLD_CAUGHT - D->pb_flags - 4u * (uint32_t)g_level);
    wr32(pv + 0x4, 0xFFFFFFFFu), wr32(pv + 0x8, 0xFFFFFFFFu), wr32(pv + 0xC, GOLD_ENTRY);
    for (k = 0; k < 3; k++) wrf(pv + 0x10 + 4u * (uint32_t)k, g_gold_at[i][k]);
    g_api->moby_drive(g_mod, g_gold_slot[i], 0); /* the game's own code from here */
}
/* The Platinum Bolt's glow made gold (0.0.24, the user's way): the bolt's update draws four fading
 * rings each tick (part_draw_bolt_glow_rings, func_L01_00397A28), coloured between two of its level's
 * words (FastTweenColor(a, b, t)); every ring is made from them as it is spawned. On the planets with
 * a Gold Bolt or a Gold weapon display (Oozla, Barlow, Notak, Dobbo, Boldan, Smolg) the two words are
 * made gold (each its brightness and alpha kept) for the level's stay, so the Platinum Bolts there
 * glow gold too. The words are found in the function itself, in game memory: the two globals it
 * loads into a0 and a1 for the call that takes two loaded words (gp-relative, $gp 0x1AEFF0, PAL
 * 0x1AF070, rac2-decomp tools/levels.py), then placed for the level (relocate_level_data: Oozla's
 * data sits 0x40 on). Its places: config/{,us2/,pal/}levels/functions.tsv (fingerprints 907d5a1f...,
 * PAL 84f5b640...). Oozla's second copy (func_L01_00416C08) is another glow (0x4040FFFF), left alone.
 * The Platinum Bolt's words, read from the install's level programs: 0x50807070 and 0x20404020 (Oozla,
 * Barlow, Notak). Nothing found: nothing changed, and logged. */
static const uint8_t GLOW_LEVELS[6] = {1, 4, 6, 9, 13, 17};
static const uint32_t GLOW_RINGS[3][6] = {
    {0x397A28u, 0x3C7DA0u, 0x3E6A18u, 0x3A10F0u, 0x3AD9A8u, 0x3A60E0u},
    {0x398E18u, 0x3C9180u, 0x3E7F50u, 0x3A2450u, 0x3AEE50u, 0x3A7590u},
    {0x39AE48u, 0x3CB418u, 0x3EA0C0u, 0x3A46F0u, 0x3B0FE0u, 0x3A9798u}};
static const uint32_t GLOW_GP[3] = {0x1AEFF0u, 0x1AEFF0u, 0x1AF070u};
static int g_glow_level = -2;
static uint32_t g_glow_w[2], g_glow_plat[2], g_glow_gold[2];
static int g_glow_w_level = -2, g_glow_swapped;
static int g_puff_gate_ok; /* bronze.h: the moby gate is ours */
/* 0.0.102 (the user, 23 Dec: a real Platinum Bolt on Oozla glowing gold): 0.0.24-0.0.101 made the level's two words gold
 * for its whole stay, so every Platinum Bolt there glowed gold (the user's choice then). Now the words stay the game's,
 * and are gold only around a Gold Bolt's own update (the moby gate, bronze_gate) and the displays' and Notak ghost's
 * rings, put back after. The rings take their colour from the words as they are made. */
static void glow_set(int gold) {
    if (g_glow_w_level != g_level) return;
    wr32(g_glow_w[0], gold ? g_glow_gold[0] : g_glow_plat[0]), wr32(g_glow_w[1], gold ? g_glow_gold[1] : g_glow_plat[1]);
}
static int gold_bolt_slot(int slot) {
    int i;
    for (i = 0; i < GOLD_COUNT; i++)
        if (g_gold_slot[i] == slot && g_gb[i].level == g_level) return 1;
    return 0;
}
static int glow_level_index(void) {
    int i;
    for (i = 0; i < 6; i++) if (GLOW_LEVELS[i] == g_level) return i;
    return -1;
}
/* The two colour words' game addresses in the function at fn (620 bytes); 0 when not found. */
static int glow_words(uint32_t fn, uint32_t out[2]) {
    uint32_t src[32] = {0}, hi[32] = {0}, k;
    int pend = -1;
    for (k = 0; k < 620u / 4u; k++) {
        uint32_t w = rd32(fn + 4u * k), op = w >> 26, rs = w >> 21 & 31, rt = w >> 16 & 31, rd = w >> 11 & 31;
        int32_t imm = (int16_t)(w & 0xFFFF);
        if (pend >= 0 && (int)k == pend + 1) { /* the delay slot done: a call with two loaded words */
            if (src[4] && src[5] && src[4] != src[5]) { out[0] = src[4], out[1] = src[5]; return 1; }
            pend = -1;
        }
        if (op == 0x0F) hi[rt] = (uint32_t)(w & 0xFFFF) << 16, src[rt] = 0;                   /* lui */
        else if (op == 0x23 && rs == 28) src[rt] = GLOW_GP[D - DISCS] + (uint32_t)imm, hi[rt] = 0; /* lw (gp) */
        else if (op == 0x23 && hi[rs]) src[rt] = hi[rs] + (uint32_t)imm, hi[rt] = 0;              /* lw (lui) */
        else if (op == 0 && rt == 0 && ((w & 63) == 0x21 || (w & 63) == 0x25 || (w & 63) == 0x2D)) src[rd] = src[rs], hi[rd] = hi[rs]; /* move */
        else if (op == 0x03) pend = (int)k;                                                     /* jal */
        else if (op == 0 && (w & 63) == 0x09) pend = (int)k;                                    /* jalr */
        else if (!(op >= 0x28 && op <= 0x2F) && !(op >= 0x38 && op <= 0x3F && op != 0x37) && op != 0x1F && op != 0x31 && op != 0x35 &&
                 !(op >= 0x04 && op <= 0x07) && !(op >= 0x14 && op <= 0x17) && op != 0x01 && op != 0x02) {
            uint32_t t = op == 0 ? rd : rt; /* anything else writing a register: not a loaded word now */
            if (t) src[t] = 0, hi[t] = 0;
        }
    }
    return 0;
}
static void put_hex_(char* b, int cap, int* n, uint32_t v) {
    int k;
    if (*n + 10 >= cap) return; /* "0x" and 8 digits, or nothing */
    b[(*n)++] = '0', b[(*n)++] = 'x';
    for (k = 28; k >= 0; k -= 4) b[(*n)++] = "0123456789ABCDEF"[v >> k & 15];
    b[*n] = 0;
}
static uint32_t gold_of(uint32_t c) { /* 0xAABBGGRR: gold (0xD9, 0xA1, 0x22) at c's brightness, c's alpha */
    uint32_t r = c & 0xFF, g = c >> 8 & 0xFF, b = c >> 16 & 0xFF, m = r > g ? (r > b ? r : b) : (g > b ? g : b);
    return (c & 0xFF000000u) | (0x22u * m / 0xD9u) << 16 | (0xA1u * m / 0xD9u) << 8 | m;
}
static void glow_tick(void) {
    int i, j, done = 0;
    char b[120];
    if (g_level == g_glow_level || g_level < 0 || (int32_t)rd32(R(D->game_mode)) != 0 || !in_ram(hero_moby())) return;
    g_glow_level = g_level;
    for (i = 0; i < 6 && GLOW_LEVELS[i] != g_level; i++) {}
    if (i == 6) return;
    for (j = 0; j < 1; j++) {
        uint32_t fn = GLOW_RINGS[D - DISCS][i], a[2];
        int n;
        if (!glow_words(fn, a)) continue;
        a[0] = g_api->relocate_level_data(g_level, a[0]), a[1] = g_api->relocate_level_data(g_level, a[1]);
        if (!in_ram(a[0]) || !in_ram(a[1]) || rd32(a[0]) >> 24 > 0x80u || rd32(a[1]) >> 24 > 0x80u) continue; /* colours: alpha 0x80 or less */
        g_glow_w[0] = a[0], g_glow_w[1] = a[1], g_glow_w_level = g_level; /* 0.0.49: the Notak ghost's faint rings */
        g_glow_plat[0] = rd32(a[0]), g_glow_plat[1] = rd32(a[1]), g_glow_gold[0] = gold_of(g_glow_plat[0]), g_glow_gold[1] = gold_of(g_glow_plat[1]);
        n = sappend(b, 0, sizeof b, "Gold glow: level "), put_int(b, &n, g_level);
        n = sappend(b, n, sizeof b, " words "), put_hex(b, &n, a[0]), n = sappend(b, n, sizeof b, " "), put_hex(b, &n, a[1]);
        n = sappend(b, n, sizeof b, " were "), put_hex(b, &n, rd32(a[0])), n = sappend(b, n, sizeof b, " "), put_hex(b, &n, rd32(a[1]));
        n = sappend(b, n, sizeof b, g_puff_gate_ok ? ", gold for the Gold Bolts only" : ", gold for the level (the moby gate is another mod's)");
        b[n] = 0, log_(b, 0);
        if (!g_puff_gate_ok) g_glow_plat[0] = g_glow_gold[0], g_glow_plat[1] = g_glow_gold[1], glow_set(0); /* as 0.0.24-0.0.101 */
        done = 1;
    }
    if (!done) log_("Gold glow: the glow's colours not found on this level", 0);
}

static void gold_bolts_tick(void) {
    int i;
    if (g_level < 0 || g_level >= 28 || !g_api->moby_spawn || !g_api->moby_drive) return;
    for (i = 0; i < GOLD_COUNT; i++) /* caught (its own byte; 1.0.1: never the Platinum Bolt table) */
        if (g_gb[i].level == g_level && !g_gold_got[i] && gold_caught(i)) g_gold_got[i] = 1, g_gold_popup = g_now;
    if ((int32_t)rd32(R(D->game_mode)) != 0) return;
    for (i = 0; i < GOLD_COUNT; i++) {
        uint32_t m;
        int notak = g_gb[i].level == 6, frozen = 1;
        if (g_gb[i].level != g_level) continue;
        if (g_gold_slot[i] >= 0) {
            m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
            if (rd16(m + 0xAA) != BOLT_CLASS || rd8(m + 0x20) >= 0x80) { /* gone */
                if (g_gold_got[i]) {
                    g_platinum |= (uint64_t)1 << (GOLD_BIT + i); /* collected: kept when the game next saves */
                    log_("Gold Bolt collected", 0);
                    se_event(SE_EVENT_GOLD_BOLT, i, 0);
                }
                { /* its slot's gold taken off for half a second (0.0.29: the next moby in the slot, the
                   * wrench in hand, kept it), as the weapons' looks are (looks(), g_clear) */
                    int j;
                    for (j = 0; j < CLEAR_MAX && g_clear[j][1]; j++) {}
                    if (j < CLEAR_MAX) g_clear[j][0] = m, g_clear[j][1] = 30;
                    if (g_material) g_material(g_mod, m, MATERIAL_NONE, NO_TINT);
                }
                if (g_gold_shine[i] >= 0) gold_shine_off(g_gold_shine[i], 0), g_gold_shine[i] = -1; /* the slot's own model back */
                g_gold_slot[i] = g_gold_got[i] ? -2 : -1;
                continue;
            }
        }
        if (g_gold_slot[i] == -2 || ((g_platinum >> (GOLD_BIT + i)) & 1u)) continue;
        if (notak) {
            frozen = water_frozen(g_gb[i].at);
            if (frozen != g_frozen_was) g_frozen_was = frozen, log_(frozen ? "Notak Gold Bolt: water frozen" : "Notak Gold Bolt: water not frozen", 0);
        }
        if (!frozen) {
            if (g_gold_slot[i] >= 0 && !g_gold_got[i]) {
                uint32_t mk = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
                if (g_material) g_material(g_mod, mk, MATERIAL_NONE, NO_TINT); /* its gold off before the slot is reused */
                if (g_gold_shine[i] >= 0) gold_shine_off(g_gold_shine[i], 0), g_gold_shine[i] = -1;
                g_api->moby_kill(g_mod, g_gold_slot[i]), g_gold_slot[i] = -1;
            }
            continue;
        }
        if (g_gold_slot[i] == -1 && !gold_carry_pending()) gold_bolt_spawn(i);
        if (g_gold_slot[i] < 0) continue;
        m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
        gold_material(m);
        if (g_gold_shine[i] != g_gold_slot[i]) g_gold_shine[i] = g_gold_slot[i], gold_shine_off(g_gold_slot[i], 1); /* 0.0.37 */
    }
}
/* 1.0.2 (the user: the Gold Bolt's glow was the Platinum Bolt's): its halo and sparkles are its glow packets and the
 * effects tied to it, drawn by its draw callbacks (not inside its update, where 0.0.102's word swap is), so the gold
 * words never reached them. Paint (OpenRAC 1.34) draws the bolt in gold and its glow packets in gold; with the effects
 * bit (1.39) the particles tied to it too. A port without them: the tint, as before. */
#define MAT_PAINT_FX (5u | 0x2000000u) /* OPENRAC_MOBY_MATERIAL_PAINT_AT(0) | OPENRAC_MOBY_MATERIAL_PAINT_EFFECTS */
#define MAT_PAINT 5u
static void gold_material(uint32_t m) {
    if (!g_material) return;
    if (g_gold_mat <= 1 && g_material(g_mod, m, MAT_PAINT_FX, GOLD_RGB) == OPENRAC_HOOK_OK) { g_gold_mat = 1; return; }
    if (g_gold_mat <= 2 && g_material(g_mod, m, MAT_PAINT, GOLD_RGB) == OPENRAC_HOOK_OK) { g_gold_mat = 2; return; }
    g_gold_mat = 3, g_material(g_mod, m, 1u /* tint */, GOLD_RGB);
}
static void hud_tick(void);
static void name_tick(void);

/* --- drawing ------------------------------------------------------------------------------------- */
static void display_draw(int k, float pulse) {
    const gdisp* d = &g_disp[k];
    uint32_t hm = hero_moby();
    float s = in_ram(hm) ? rdf(hm + 0x2C) : 0.0f, th = d->face + 1.5707963f + g_spin, c, sn, a2, t, mx, my;
    int j, layer;
    openrac_prop_pose pp;
    if (!(s > 0.01f && s < 1.0f)) s = 0.15f; /* the scale Ratchet's held weapons are drawn at: his */
    if (th > 3.14159265f) th -= 6.2831853f * (float)(int)((th + 3.14159265f) / 6.2831853f);
    a2 = th * th, sn = th, c = 1.0f;
    for (t = th, j = 1; j < 10; j++) t *= -a2 / (float)((2 * j) * (2 * j + 1)), sn += t;
    for (t = 1.0f, j = 1; j < 10; j++) t *= -a2 / (float)((2 * j - 1) * (2 * j)), c += t;
    for (layer = 0; layer < 1; layer++) { /* 0.0.28: the see-through gold shell (layer 1) dropped: the weapon as Ratchet holds it Gold */
        float sc = s * (layer ? 1.08f : 1.0f);
        if (g_disp_prop[k][layer] < 0) continue;
        for (j = 0; j < 16; j++) pp.matrix[j] = 0.0f;
        pp.size = sizeof pp;
        pp.flags = OPENRAC_PROP_MATRIX | OPENRAC_PROP_TINT;
        /* barrel (the model's -y) along the facing, turned about z; its middle at the place */
        pp.matrix[0] = c * sc, pp.matrix[1] = sn * sc, pp.matrix[4] = -sn * sc, pp.matrix[5] = c * sc, pp.matrix[10] = sc;
        mx = c * GOLD_MID[d->g][0] - sn * GOLD_MID[d->g][1], my = sn * GOLD_MID[d->g][0] + c * GOLD_MID[d->g][1];
        pp.matrix[12] = d->at[0] - mx * sc, pp.matrix[13] = d->at[1] - my * sc, pp.matrix[14] = d->at[2] - GOLD_MID[d->g][2] * sc;
        pp.matrix[15] = 1.0f;
        pp.tint[0] = 1.25f, pp.tint[1] = 0.9f, pp.tint[2] = 0.12f; /* 0.0.30: a stronger gold than the Gold Bolts' tint (D9 A1 22) */
        pp.tint[3] = layer ? 0.3f + 0.25f * pulse : 1.0f;
        pp.blend = layer ? OPENRAC_PROP_ADD : OPENRAC_PROP_OPAQUE;
        if (g_api->prop_pose(g_mod, g_disp_prop[k][layer], &pp) == OPENRAC_HOOK_UNKNOWN) /* gone with a reload of this level: made again next frame */
            g_disp_prop[k][layer] = -1;
    }
    /* a spark now and then, as the Gold Bolts' */
    if ((g_now + k * 7) % 20 == 0 && g_api->api_minor >= 33 && g_api->size >= offsetof(openrac_api, particle_spawn_ex) + sizeof(void*) &&
        g_api->particle_spawn_ex) {
        openrac_particle_spawn sp;
        uint8_t* z = (uint8_t*)&sp;
        for (j = 0; j < (int)sizeof sp; j++) z[j] = 0;
        sp.size = sizeof sp, sp.kind = OPENRAC_PARTICLE_SPARK;
        g_rng = g_rng * 1103515245u + 12345u;
        sp.position[0] = d->at[0] + ((float)(g_rng >> 16 & 255) - 128.0f) / 400.0f;
        sp.position[1] = d->at[1] + ((float)(g_rng >> 8 & 255) - 128.0f) / 400.0f;
        sp.position[2] = d->at[2] + 0.1f;
        sp.velocity[2] = 0.01f;
        sp.particle_size = 0.08f, sp.life_ticks = 30u;
        sp.color = 0x80106080u, sp.color_end = 0x00084060u; /* 0xAABBGGRR, 0x80 full: gold */
        sp.texture = -1, sp.blend = -1;
        g_api->particle_spawn_ex(g_mod, &sp);
    }
}
/* The displays' Gold Bolt aura (0.0.30, the user's option 1): the game's own glow, as the Gold Bolts
 * have it. A Platinum Bolt (class 1134) at each display, made almost nothing in size and driven (its
 * update never runs: it can't be picked up), and each game tick (Hero_ApproachSpeed's hook, where the
 * game's stack is its own) the level's part_draw_bolt_glow_rings is called on it: its four rings from
 * its pvars (+0x20 phases, +0x30 rates, +0x40 timers, +0x50 sizes), at its bounding sphere (state 1:
 * the sphere / 1024, as the bolt is drawn), in the level's two glow colours, which glow_tick makes gold
 * on these planets. Rates and sizes: a live Gold Bolt's here if there is one, else the race box's. */
static int glow_level_index(void);
static void disp_glow_kill(int k) {
    if (g_disp_glow[k] < 0) return;
    if (g_api->moby_kill) g_api->moby_kill(g_mod, g_disp_glow[k]);
    g_disp_glow[k] = -1;
}
static void disp_glow_make(int k) {
    static const float RATE[4] = {-1.0f, -2.25f, 1.25f, 2.5f}, SIZE[4] = {2.0f, 2.5f, 2.5f, 2.0f};
    openrac_moby pose;
    uint32_t m, pv;
    int j, i;
    if (g_disp_glow[k] != -1 || glow_level_index() < 0 || !g_api->moby_spawn || !g_api->moby_drive) return;
    for (j = 0; j < (int)sizeof pose; j++) ((uint8_t*)&pose)[j] = 0;
    pose.size = sizeof pose, pose.scale = 0.0001f;
    for (j = 0; j < 3; j++) pose.position[j] = g_disp[k].at[j];
    g_disp_glow[k] = g_api->moby_spawn(g_mod, BOLT_CLASS, &pose);
    if (g_disp_glow[k] < 0) { g_disp_glow[k] = -2; return; } /* not again this load */
    m = moby_base() + 0x100u * (uint32_t)g_disp_glow[k];
    pv = rd32(m + 0x68);
    if (!in_ram(pv) || g_api->moby_drive(g_mod, g_disp_glow[k], 1) != OPENRAC_HOOK_OK) { disp_glow_kill(k); g_disp_glow[k] = -2; return; }
    wr32(pv, 0xFFFFFFFFu); /* no bolt entry of its own */
    for (j = 0; j < 4; j++) {
        float rate = RATE[j], size = SIZE[j];
        for (i = 0; i < GOLD_COUNT; i++) { /* a live Gold Bolt's own, when one is here */
            uint32_t b, bv;
            if (g_gold_slot[i] < 0) continue;
            b = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
            if (rd16(b + 0xAA) != BOLT_CLASS || !in_ram(bv = rd32(b + 0x68))) continue;
            if (rdf(bv + 0x50) > 0.1f && rdf(bv + 0x50) < 10.0f) rate = rdf(bv + 0x30 + 4u * (uint32_t)j), size = rdf(bv + 0x50 + 4u * (uint32_t)j);
            break;
        }
        wrf(pv + 0x20 + 4u * (uint32_t)j, (float)((k * 53 + j * 91) & 0xFF));
        wrf(pv + 0x30 + 4u * (uint32_t)j, rate);
        wr32(pv + 0x40 + 4u * (uint32_t)j, (uint32_t)(255 - 64 * j));
        wrf(pv + 0x50 + 4u * (uint32_t)j, size);
    }
}
/* 0.0.49 (the user, 14 Dec): Notak's Gold Bolt, hidden while its water isn't frozen, keeps a faint glow:
 * a ghost bolt as the displays' (driven, almost no size), its rings drawn with the level's two glow
 * words at 15% of their alpha for that call only. g_notak_ghost: -1 none yet, -2 refused this load. */
static void gold_near(const float p[3]); /* bronze.h (1.1.1): the rings made gold where they are */
static int g_notak_ghost = -1, g_notak_ghost_level = -2;
#define NOTAK_GLOW_PERCENT 15u
static void notak_ghost_run(uint32_t fn_addr) {
    typedef void (*rings_fn)(uint32_t);
    rings_fn f = (rings_fn)g_api->function_at(fn_addr);
    uint32_t m, w0, w1;
    int i, j, want = -1;
    if (g_notak_ghost_level != g_level) g_notak_ghost_level = g_level, g_notak_ghost = -1;
    if (g_level == 6)
        for (i = 0; i < GOLD_COUNT; i++)
            if (g_gb[i].level == 6 && g_gold_slot[i] == -1 && !((g_platinum >> (GOLD_BIT + i)) & 1u) && !g_gold_got[i]) want = i;
    if (want < 0 || !f || g_glow_w_level != g_level || !in_ram(g_glow_w[0]) || !in_ram(g_glow_w[1])) {
        if (g_notak_ghost >= 0 && g_api->moby_kill) g_api->moby_kill(g_mod, g_notak_ghost);
        if (g_notak_ghost >= 0) g_notak_ghost = -1;
        return;
    }
    if (g_notak_ghost == -1) {
        static const float RATE[4] = {-1.0f, -2.25f, 1.25f, 2.5f}, SIZE[4] = {2.0f, 2.5f, 2.5f, 2.0f};
        openrac_moby pose;
        uint32_t pv;
        if (!g_api->moby_spawn || !g_api->moby_drive) return;
        for (j = 0; j < (int)sizeof pose; j++) ((uint8_t*)&pose)[j] = 0;
        pose.size = sizeof pose, pose.scale = 0.0001f;
        for (j = 0; j < 3; j++) pose.position[j] = g_gb[want].at[j];
        g_notak_ghost = g_api->moby_spawn(g_mod, BOLT_CLASS, &pose);
        if (g_notak_ghost < 0) { g_notak_ghost = -2; return; }
        m = moby_base() + 0x100u * (uint32_t)g_notak_ghost;
        pv = rd32(m + 0x68);
        if (!in_ram(pv) || g_api->moby_drive(g_mod, g_notak_ghost, 1) != OPENRAC_HOOK_OK) {
            if (g_api->moby_kill) g_api->moby_kill(g_mod, g_notak_ghost);
            g_notak_ghost = -2;
            return;
        }
        wr32(pv, 0xFFFFFFFFu);
        for (j = 0; j < 4; j++) {
            wrf(pv + 0x20 + 4u * (uint32_t)j, (float)((j * 91) & 0xFF));
            wrf(pv + 0x30 + 4u * (uint32_t)j, RATE[j]);
            wr32(pv + 0x40 + 4u * (uint32_t)j, (uint32_t)(255 - 64 * j));
            wrf(pv + 0x50 + 4u * (uint32_t)j, SIZE[j]);
        }
        log_("Notak Gold Bolt: faint glow while hidden", 0);
    }
    if (g_notak_ghost < 0) return;
    m = moby_base() + 0x100u * (uint32_t)g_notak_ghost;
    if (rd16(m + 0xAA) != BOLT_CLASS || !in_ram(rd32(m + 0x68))) { g_notak_ghost = -1; return; }
    wr8(m + 0x20, 1);
    for (j = 0; j < 3; j++) wrf(m + 4u * (uint32_t)j, g_gb[want].at[j] * 1024.0f);
    w0 = g_glow_gold[0], w1 = g_glow_gold[1];
    wr32(g_glow_w[0], (w0 & 0xFFFFFFu) | ((w0 >> 24) * NOTAK_GLOW_PERCENT / 100u) << 24);
    wr32(g_glow_w[1], (w1 & 0xFFFFFFu) | ((w1 >> 24) * NOTAK_GLOW_PERCENT / 100u) << 24);
    f(m);
    glow_set(0);
    gold_near(g_gb[want].at);
}
/* From the game tick: each display's rings. */
static void disp_glow_run(void) {
    typedef void (*rings_fn)(uint32_t);
    rings_fn f;
    int k, i = glow_level_index();
    if (i < 0) return;
    notak_ghost_run(GLOW_RINGS[D - DISCS][i]);
    f = (rings_fn)g_api->function_at(GLOW_RINGS[D - DISCS][i]);
    if (!f) return;
    glow_set(1); /* 0.0.102: gold for these rings only */
    for (k = 0; k < GOLD_COUNT; k++) {
        uint32_t m;
        int j;
        if (g_disp_glow[k] < 0 || g_disp[k].level != g_level) continue;
        m = moby_base() + 0x100u * (uint32_t)g_disp_glow[k];
        if (rd16(m + 0xAA) != BOLT_CLASS || !in_ram(rd32(m + 0x68))) { g_disp_glow[k] = -1; continue; } /* gone: made again */
        wr8(m + 0x20, 1); /* the bolt's own state: the rings at its sphere */
        for (j = 0; j < 3; j++) wrf(m + 4u * (uint32_t)j, g_disp[k].at[j] * 1024.0f);
        f(m);
        gold_near(g_disp[k].at);
    }
    glow_set(0);
}

static void displays_draw(void) {
    int k, j;
    float pulse;
    if (g_level != g_disp_level) { /* a new load: the props went with the last; the models copied again */
        g_disp_level = g_level;
        for (k = 0; k < GOLD_COUNT; k++) g_disp_prop[k][0] = g_disp_prop[k][1] = -1, g_disp_glow[k] = -1;
        for (k = 0; k < GOLD_COUNT; k++) g_cached[k] = g_cache_tried[k] = 0;
    }
    if (!g_api->prop_create || !g_api->prop_pose) return;
    g_spin += DISP_SPIN * 60.0f / (float)SECOND;
    if (g_spin > 6.2831853f) g_spin -= 6.2831853f;
    pulse = (float)((g_now % 90) < 45 ? g_now % 90 : 90 - g_now % 90) / 45.0f;
    for (k = 0; k < GOLD_COUNT; k++) {
        const gdisp* d = &g_disp[k];
        int show = d->level == g_level && !(g_platinum & bit(GOLD_ITEMS[d->g])); /* bought: gone */
        if (!show) {
            for (j = 0; j < 2; j++) if (g_disp_prop[k][j] >= 0) g_api->prop_hide(g_mod, g_disp_prop[k][j], 1);
            disp_glow_kill(k);
            continue;
        }
        disp_glow_make(k);
        if (g_disp_prop[k][0] < 0 && cache_model(d->g)) {
            char path[40], lv[3] = {(char)('0' + g_level / 10), (char)('0' + g_level % 10), 0};
            int n = sappend(path, 0, sizeof path, "cache/");
            n = sappend(path, n, sizeof path, lv);
            n = sappend(path, n, sizeof path, "/mobys/moby_");
            put_int(path, &n, GOLD_CLASS[d->g]);
            path[n] = 0, sappend(path, n, sizeof path, ".glb");
            g_disp_prop[k][0] = g_api->prop_create(g_mod, path), g_disp_prop[k][1] = -1;
        }
        for (j = 0; j < 2; j++) if (g_disp_prop[k][j] >= 0) g_api->prop_hide(g_mod, g_disp_prop[k][j], 0);
        display_draw(k, pulse);
    }
}

static void displays_tick_inner(void) {
    typedef int (*notice_fn)(int, int, int);
    int i, best = -1, mode = (int32_t)rd32(R(D->game_mode));
    float bd = DISPLAY_REACH * DISPLAY_REACH;
    g_gold_prompt = 0, g_gold_near = 0;
    if (mode != 0) return;
    displays_draw();
    for (i = 0; i < GOLD_COUNT; i++) { /* the prompt: a display here of a weapon not Gold yet */
        const gdisp* d = &g_disp[i];
        if (d->level == g_level && !(g_platinum & bit(GOLD_ITEMS[d->g]))) {
            float dx = d->at[0] - rdf(D->hero + 0x80), dy = d->at[1] - rdf(D->hero + 0x84);
            float dz = d->at[2] - DISP_KNEE - rdf(D->hero + 0x88);
            if (dz > -1.0f && dz < 3.0f && dx * dx + dy * dy < bd) bd = dx * dx + dy * dy, best = d->g;
        }
    }
    if (best >= 0 && g_level >= 0 && g_level < 31 && LV_NOTICE[D - DISCS][g_level]) {
        notice_fn notice = (notice_fn)g_api->function_at(LV_NOTICE[D - DISCS][g_level]);
        int press = g_tri_down && !g_gold_tri_was;
        g_gold_near = 1;
        if (!owns(GOLD_ITEMS[best]) || rd8(row_of(GOLD_ITEMS[best]) + ROW_VERSION) < 1) { /* not owned at Mega: no sale yet */
            g_gold_prompt = "Check back later";
            if (notice) notice(1, D->prompt_text, 1);
            g_gold_tri_was = g_tri_down;
            return;
        }
        gold_prompt(best);
        if (notice) notice(1, D->prompt_text, 1);
        if (press) {
            uint32_t bolts = R(D->progress);
            if ((int32_t)rd32(bolts) >= gold_price(best) && gold_available() >= 1) {
                wr32(bolts, (uint32_t)((int32_t)rd32(bolts) - gold_price(best)));
                g_platinum |= bit(GOLD_ITEMS[best]); /* kept in the book when the game next saves */
                update_effective();
                se_event(SE_EVENT_GOLD, GOLD_ITEMS[best], 0);
                log_("Gold weapon bought: ", GOLD_NAME[best]);
            }
        }
    }
    g_gold_tri_was = g_tri_down;
}

/* Ratchet at one of ours: the game reads the pickup's text before it sets the bolt's entry. */
static int gold_bolt_near(void) {
    int i;
    for (i = 0; i < GOLD_COUNT; i++) {
        uint32_t m;
        float dx, dy, dz;
        if (g_gold_slot[i] < 0) continue;
        m = moby_base() + 0x100u * (uint32_t)g_gold_slot[i];
        if (rd16(m + 0xAA) != BOLT_CLASS) continue;
        dx = rdf(m + 0x10) - rdf(D->hero + 0x80), dy = rdf(m + 0x14) - rdf(D->hero + 0x84), dz = rdf(m + 0x18) - rdf(D->hero + 0x88);
        if (dx * dx + dy * dy < 16.0f && dz * dz < 9.0f) return 1;
    }
    return 0;
}
static openrac_gaddr gold_text(int32_t id, uint32_t original) {
    if (g_gold_prompt && id == D->prompt_text && g_guest_text) return g_guest_text(g_mod, g_gold_prompt);
    if (!g_guest_text || !gold_here() || original < 0x100000u || !D) return 0;
    if (gold_entry_set() || gold_bolt_near()) g_gold_popup = g_now;
    if (g_now - g_gold_popup <= 4 * SECOND && (int32_t)rd32(R(D->game_mode)) == 0) {
        uint32_t a;
        int k;
        for (a = original; a < original + 200u && rd8(a); a++) {
            static const char W[] = "latin";
            for (k = 0; W[k] && (rd8(a + (uint32_t)k) | 0x20) == (uint8_t)W[k]; k++) {}
            if (W[k]) continue;
            if (!g_popup_logged) {
                char buf[48];
                int n = 0;
                const char* c;
                for (c = "Gold Bolt message: text "; *c; c++) buf[n++] = *c;
                put_int(buf, &n, id);
                buf[n] = 0;
                log_(buf, 0);
                g_popup_logged = 1;
            }
            return g_guest_text(g_mod, colour_table() ? "You found an old \x0FGold Bolt\x08!" : "You found an old Gold Bolt!"); /* "Gold Bolt" in gold (0.0.29) */
        }
    }
    return 0;
}

#include "pictures.h"

static void gold_tick(void) {
    int level = g_api->loaded_level(), i;
    if (!((g_platinum >> GOLD_MARK) & 1u)) /* a save from before: its Gold bits cleared once */
        g_platinum = (g_platinum & ~((uint64_t)0x1F << GOLD_BIT)) | (uint64_t)1 << GOLD_MARK;
    if (!((g_platinum >> GOLD_RESET) & 1u)) { /* 0.10.3, once a save: Gold Bolts back on Barlow, its Gold weapons not Gold */
        for (i = 0; i < GOLD_COUNT; i++) g_platinum &= ~bit(GOLD_ITEMS[i]);
        g_platinum = (g_platinum & ~((uint64_t)0x1F << GOLD_BIT)) | (uint64_t)1 << GOLD_RESET;
        update_effective();
    }
    if (!((g_platinum >> GOLD_RESET2) & 1u)) /* 0.0.13, once a save: the Gold Bolt count back to 0 */
        g_platinum = (g_platinum & ~((uint64_t)0x1F << GOLD_BIT)) | (uint64_t)1 << GOLD_RESET2;
    if (level != g_gold_level) {
        g_gold_level = level;
        for (i = 0; i < GOLD_COUNT; i++) g_gold_slot[i] = -1, g_gold_got[i] = 0, g_gold_shine[i] = -1;
    }
    displays_tick(); /* any level: the Gold weapons' displays */
    glow_tick();
    gold_bolts_tick(); /* the Gold Bolts' places (placeholders until they are real ones) */
    hud_tick();
    pictures_tick(); /* the weapons menu's pictures */
    name_tick();     /* its name line */
}

/* --- the Platinum Weapons Vendors' bodies: Todano and Grelbin ------------------------------------ *
 * The game's own Megacorp Vendor (class 11, posed as the level's placed one: its model comes from the
 * player's disc, with its collision) at each place (found with the Vendor Placement Tool). It looks as
 * the game's weapon vendors but for its colours, as Model Swap Framework's Cosmetics Stations: once
 * started its update is out of the game's list (moby +0x64 cleared) and the mod runs it inside the tick,
 * from the hero's update (Hero_ApproachSpeed: after the mobys' updates, before the picture), so the beam
 * it asks for is drawn and its colours are the mod's to change: its screens (+0x78) and its logo (class
 * 1143, +0x78) platinum, and the beam (DrawVendorEffects reads its colours from one table a level when
 * it draws: 9 words for any mode but 2, which Model Swap Framework's stations use) platinum while this
 * vendor's beam is up (its logo's grow, pvars +0x90; only near) and no other weapon vendor's is. The
 * logo's lettering (joint 2) is dropped out of sight and glawks' PLATINUM lettering
 * (assets/platinum_letters.glb) is posed at the logo each tick at its size, turning. Mode 0 always (a
 * weapon vendor: coming near marks the planet's weapon vendor seen, as a real one does). Its prompt and
 * Triangle are vendor()'s; Triangle is kept from the game near it, so its own never opens it. */
typedef struct { int level; float at[3], face; int all; } pv_place;
#define PV_COUNT 3
static const pv_place PV_PLACES[PV_COUNT] = {
    {12, {131.34f, 314.08f, 172.25f}, -0.37f, 0}, /* Todano: the 2-Platinum-Bolt weapons */
    {19, {367.93f, 322.03f, 306.08f}, -1.41f, 1}, /* Grelbin: all 16 */
    {20, {501.39f, 178.98f, 101.64f}, 1.00f, 2}, /* Yeedil, the lab before the Mutant Protopet: the Carbonox vendor */
};
typedef int (*set_joints_fn)(openrac_mod*, int, const openrac_joint_offset*, int);
typedef void (*moby_update_fn)(uint32_t moby);
#define OFF_SET_JOINTS (uint32_t)offsetof(openrac_api, moby_set_joints) /* 1.35 */
#define PV_REACH 4.0f      /* the vendor's own reach: 4 across, 2 up or down */
#define STAND_DROP 4000.0f /* model units the lettering's joint is dropped (out of sight, as tested) */
#define STAND_SPIN 0.035f  /* the lettering's turn a tick at 60 a second (glawks' measure) */
#define STAND_SIZE 3.07f   /* the game draws the logo about 3.07 times its scale (measured against the vendor) */
static set_joints_fn g_set_joints;
static int g_pvs_level = -2, g_pvs_place = -1, g_pvs_slot = -1, g_pvs_wait, g_pvs_prop = -1, g_pvs_dropped;
static uint32_t g_pvs_update, g_pvs_ran = 0xFFFFFFFFu, g_pvs_tick, g_beam;
#include "vendor_pace.h"
static float g_pvs_angle, g_pvs_pulse, g_pvs_scale;
static const uint32_t BEAM_GAME[2] = {0x10800000u, 0x70800000u}, BEAM_PLAT[2] = {0x10806A60u, 0x70806A60u},
                      BEAM_OBS[2] = {0x10282A24u, 0x70282A24u}; /* obsidian (#242A28) */
static int g_pv_kind_of_place(void);

static int g_pv_kind_of_place(void) { return g_pvs_place >= 0 ? PV_PLACES[g_pvs_place].all : 0; }
static uint32_t pvs_moby(void) { return g_pvs_slot >= 0 ? moby_base() + 0x100u * (uint32_t)g_pvs_slot : 0; }
static void* pvs_fn(int which) {
    uint32_t a = g_pvs_place < 0 || g_level < 0 || g_level > 30 ? 0 : (which ? LV_NOTICE : LV_REQUEST)[D - DISCS][g_level];
    return a ? g_api->function_at(a) : 0;
}
/* Ratchet within the vendor's reach (whichever way he faces), the vendor near (state 2). */
static int pvs_near(void) {
    uint32_t m = pvs_moby();
    float dx, dy, dz;
    if (!m || rd16(m + 0xAA) != 11 || rd8(m + 0x20) != 2) return 0;
    dx = rdf(m + 0x10) - rdf(D->hero + 0x80), dy = rdf(m + 0x14) - rdf(D->hero + 0x84), dz = rdf(m + 0x18) - rdf(D->hero + 0x88);
    if (dx * dx + dy * dy > PV_REACH * PV_REACH || dz > 2.0f || dz < -2.0f) return 0;
    g_pv_kind = PV_PLACES[g_pvs_place].all;
    g_pv_all = g_pv_kind == 1;
    return 1;
}

static void pvs_spawn(void) {
    static openrac_moby list[1024];
    int i, n, ref = -1;
    openrac_moby pose;
    const pv_place* p = &PV_PLACES[g_pvs_place];
    for (i = 0; i < 1024; i++) list[i].size = sizeof(openrac_moby);
    n = g_api->moby_list(list, 1024);
    if (n > 1024) n = 1024;
    for (i = 0; i < n; i++)
        if (list[i].oclass == 11 && (list[i].flags & OPENRAC_MOBY_PLACED) && !(list[i].flags & OPENRAC_MOBY_DEAD)) { ref = i; break; }
    if (ref >= 0) pose = list[ref];
    else {
        for (i = 0; i < (int)(sizeof pose / 4); i++) ((uint32_t*)&pose)[i] = 0;
        pose.scale = 0.06f; /* the placed vendors' */
    }
    pose.size = sizeof pose;
    for (i = 0; i < 3; i++) pose.position[i] = p->at[i];
    pose.rotation[0] = pose.rotation[1] = 0.0f, pose.rotation[2] = p->face;
    g_pvs_slot = g_api->moby_spawn(g_mod, 11, &pose);
    /* 1.0.12 (found by the MSF chat, MSF 3.1.2): CreateMoby gives a spawned moby 0x80 bytes of pvars (the pool's base +
     * its slot x 0x80), and a Megacorp Vendor's are 0xA0 (its glow +0x90, its bit and hide-when-done to +0x9F): ours
     * wrote over the next spawned moby's pvars +0x10-0x1F (Tabora's mining vehicle marker's owner: a crash). The vendor
     * gets 0xA0 zeroed, 16-aligned bytes of the mod's own game memory (guest_text), once, zeroed again each spawn. */
    if (g_pvs_slot >= 0) {
        static uint32_t vars;
        uint32_t k;
        if (!vars && g_guest_text) {
            char fill[0xB1];
            for (k = 0; k < 0xB0u; k++) fill[k] = "PlatinumVendorVars"[k % 18];
            fill[0xB0] = 0;
            if ((vars = (uint32_t)g_guest_text(g_mod, fill))) vars = (vars + 15u) & ~15u;
        }
        if (in_ram(vars)) {
            for (k = 0; k < 0xA0u; k += 4) wr32(vars + k, 0);
            wr32(pvs_moby() + 0x68u, vars);
        } else log_("Platinum Weapons Vendor: no memory of its own for its 0xA0 bytes (left in the spawn pool's 0x80)", 0);
    }
    g_pvs_update = 0, g_pvs_dropped = 0;
    if (g_pvs_slot < 0) log_("the Platinum Weapons Vendor could not be made here", 0);
}

/* The level's beam tables (0.0.33: every copy, as the Cosmetics Stations' beam_green finds them; the first
 * alone left the one drawn blue), found once a level by their weapon half (the game's blue, or ours from
 * before; the mode-2 half may be anyone's: the stations make it green), and that half set to platinum or
 * put back. The mode-2 half is never touched. */
#define BEAMS_MAX 8
static uint32_t g_beams[BEAMS_MAX];
static int g_beams_n;
static int beam_half(uint32_t a, const uint32_t* c) {
    int i;
    for (i = 0; i < 9 && rd32(a + 4u * (uint32_t)i) == c[i >= 3]; i++) {}
    return i == 9;
}
static void beam_set(int platinum) {
    static int looked = -2;
    uint32_t a;
    int i, k;
    if (looked != g_level) {
        looked = g_level, g_beams_n = 0;
        for (a = 0x100000u; a < 0x1FFFF00u && g_beams_n < BEAMS_MAX; a += 4) {
            if (!beam_half(a, BEAM_GAME) && !beam_half(a, BEAM_PLAT) && !beam_half(a, BEAM_OBS)) continue;
            for (i = 9; i < 18; i++)
                if ((rd32(a + 4u * (uint32_t)i) & 0xFF000000u) != (i < 12 ? 0x10000000u : 0x70000000u)) break;
            if (i < 18) continue;
            g_beams[g_beams_n++] = a, a += 68;
        }
        g_beam = g_beams_n ? g_beams[0] : 0;
    }
    {
        const uint32_t* want = !platinum ? BEAM_GAME : g_pv_kind_of_place() == 2 ? BEAM_OBS : BEAM_PLAT;
        for (k = 0; k < g_beams_n; k++)
            if (rd32(g_beams[k]) != want[0])
                for (i = 0; i < 9; i++) wr32(g_beams[k] + 4u * (uint32_t)i, want[i >= 3]);
    }
}

/* Its update, run by the mod once a tick (in play), then its colours. */
static void pvs_run(void) {
    uint32_t m = pvs_moby(), v, logo, p;
    moby_update_fn run;
    float d;
    int s;
    static int why_level = -2, why_was = -1;
    int why = 0;
    if (g_pvs_ran == g_pvs_tick) return;
    if (!g_pvs_update) why = 1;
    else if (!m || rd16(m + 0xAA) != 11) why = 2;
    else if (!in_ram(v = rd32(m + 0x68))) why = 3;
    if (!why) {
        g_pvs_ran = g_pvs_tick;
        s = rd8(m + 0x20);
        if (s < 1 || s > 2) why = 4;
        else if (!(run = (moby_update_fn)g_api->function_at(g_pvs_update))) why = 5;
        else { /* its update reads its logo and the logo's class every tick: never with the logo gone */
            uint32_t lg = rd32(v + 0xC);
            if (!in_ram(lg) || rd16(lg + 0xAA) != 1143) why = 6;
            else if (rd8(lg + 0x20) >= 0x80) why = 7;
            else if (!in_ram(rd32(lg + 0x24))) why = 8;
        }
    }
    if (why != why_was || why_level != g_level) { /* 0.0.30: why the vendor's own update isn't run (the user: logo still, beam blue) */
        static const char* const WHY[9] = {"running", "no update captured", "the vendor gone", "no pvars", "its state not 1 or 2",
                                           "function_at refused its update", "no logo", "the logo's state 0x80 or more", "the logo's class missing"};
        log_("Platinum vendor update: ", WHY[why]);
        why_was = why, why_level = g_level;
    }
    if (why) return;
    wr32(v + 0x94, 0);
    run(m);
    if (rd8(m + 0x20) == 4) wr8(m + 0x20, 2); /* its own Triangle: never (the mod's opens the menu) */
    if ((g_pvs_pulse += 0.05f) > 3.14f) g_pvs_pulse = -3.14f;
    d = g_pvs_pulse < 0 ? -g_pvs_pulse : g_pvs_pulse;
    d = 16.0f * d * (3.1416f - d) / (49.348f - 4.0f * d * (3.1416f - d)); /* sin, Bhaskara's */
    p = (uint32_t)(96 + (int)(24.0f * (g_pvs_pulse < 0 ? -d : d))); /* 72 to 120, as the game's */
    /* the game's blue (0, 1, 2 x the pulse) as platinum (RGB C0 D4 FF: 1.5, 1.66, 2 x the pulse) */
    if (g_pv_kind_of_place() == 2) /* obsidian (#242A28), dimmed with the pulse */
        wr32(m + 0x78, 0x80000000u | (p * 9u / 20u) | (p * 21u / 40u) << 8 | (p * 1u / 2u) << 16);
    else
        wr32(m + 0x78, 0x80000000u | (p * 3u / 2u) | (p * 5u / 3u) << 8 | (p * 2u) << 16);
    logo = rd32(v + 0xC);
    if (in_ram(logo) && rd16(logo + 0xAA) == 1143) /* the game's 0x80F0F0B0 */
        wr32(logo + 0x78, g_pv_kind_of_place() == 2 ? 0x80383E3Au : 0x80F0C7B4u);
    beam_set(rdf(v + 0x90) > 0.0f); /* 0.0.36: over any game weapon vendor's (the user: never on screen together) */
}

/* 0.0.34: from the hero's whole update (Hero_Update), not Hero_ApproachSpeed: the game calls that only
 * while he is on the ground, so in a jump the vendor's beam and the Gold aura went (the user, 13 Dec).
 * The same place in the tick: after the mobys' updates, before the picture. */
static openrac_rac2_Hero_Update g_speed_original;
static void bronze_glow(void);
static void gold_glow_pass(void);
static void sf_tick(void);
static void se_tick(void);
static void flash_pre(void), flash_post(void); /* bronze.h: the Blitz Cannon's and the Zodiac's screen flashes (1.0.20) */
static void approach_speed(void) {
    flash_pre();
    g_speed_original();
    if ((int32_t)rd32(R(D->game_mode)) == 0) flash_post();
    if (g_pvs_slot >= 0 && (int32_t)rd32(R(D->game_mode)) == 0) pvs_run();
    if ((int32_t)rd32(R(D->game_mode)) == 0) disp_glow_run(); /* the Gold displays' aura, in the game's tick */
    bronze_glow(); /* 0.0.37: the Bronze coins' glow bronze (bronze.h) */
    gold_glow_pass(); /* 1.1.1: the Gold Bolts' glow gold (bronze.h) */
    sf_tick(); /* 1.1.1: the flashes held back (bronze.h) */
    se_tick(); /* 1.1.1: what other mods are told (api.h) */
    crystals_tick(); /* 0.0.46: Desert Crystals and moonstones feeding their enemies (crystals.h) */
    zodiac_hero(); /* 0.0.66: the Zodiac's pulse, the mod's (zodiac.h) */
    zap_credit(); /* 1.0.2: the Clank Zapper's kill credit */
}

/* The lettering at the logo: its joint 2 dropped once, the prop posed at its size and place, turning. */
static void pvs_letters(void) {
    uint32_t m = pvs_moby(), v, logo;
    int slot, k;
    float sc, c, sn, a2, t;
    openrac_prop_pose pp;
    if (!m || !in_ram(v = rd32(m + 0x68)) || !in_ram(logo = rd32(v + 0xC)) || rd16(logo + 0xAA) != 1143) return;
    slot = (int)((logo - moby_base()) >> 8);
    if (!g_pvs_dropped) {
        openrac_joint_offset o;
        if (!g_set_joints || !g_api->prop_pose) return; /* older OpenRAC: the logo keeps its own lettering */
        o.joint = 2;
        o.rotation[0] = o.rotation[1] = o.rotation[2] = 0.0f, o.rotation[3] = 1.0f;
        o.translation[0] = o.translation[1] = 0.0f, o.translation[2] = -STAND_DROP;
        { /* its size as 0.8.2 had it: the logo's scale as it is made (its class's, class header +0x24;
           * 0.8.2 read the logo in the moby list as it appeared), times STAND_SIZE */
            uint32_t cls = rd32(logo + 0x24);
            g_pvs_scale = in_ram(cls) ? rdf(cls + 0x24) * STAND_SIZE : 0.0f;
            if (!(g_pvs_scale > 0.0f && g_pvs_scale < 1.0f)) return; /* not yet: tried again next tick */
        }
        if (g_set_joints(g_mod, slot, &o, 1) != OPENRAC_HOOK_OK) return;
        g_pvs_dropped = 1;
        if (g_pvs_prop < 0 && g_pv_kind_of_place() != 2) g_pvs_prop = g_api->prop_create(g_mod, "assets/platinum_letters.glb");
    }
    { /* 0.0.33: the logo's spin as the mod's own joint offsets too. The vendor's update turns the logo
       * with two manipulators (AttachManipulator(logo, 0/1, pvars +0x10 / +0x50): their quaternions at
       * +0x20 / +0x60, their joint record at +4). With a mod's offsets on a moby the port poses it
       * itself, and the logo was drawn still (Platinum since the lettering's joint was dropped, the
       * Carbonox vendor always): so the same turns go with the drop, every tick. */
        static int logged = -2;
        openrac_joint_offset o[3];
        int n = 0, j;
        for (k = 0; k < 2; k++) {
            uint32_t rec = rd32(v + 0x14u + 0x40u * (uint32_t)k), q = v + 0x20u + 0x40u * (uint32_t)k;
            int joint = rec >= 0x70000000u && rec < 0x70004000u && !((rec - 0x70000000u) & 0x3Fu) ? (int)((rec - 0x70000000u) / 0x40u) : k;
            if (logged != g_level) {
                char b[96];
                int m2 = sappend(b, 0, sizeof b, "vendor logo spin: manipulator ");
                put_int(b, &m2, k), m2 = sappend(b, m2, sizeof b, " record "), put_hex(b, &m2, rec);
                m2 = sappend(b, m2, sizeof b, " joint "), put_int(b, &m2, joint);
                b[m2] = 0, log_(b, 0);
            }
            if (joint == 2) continue; /* the lettering's: dropped below */
            o[n].joint = (uint32_t)joint;
            for (j = 0; j < 4; j++) o[n].rotation[j] = rdf(q + 4u * (uint32_t)j);
            o[n].translation[0] = o[n].translation[1] = o[n].translation[2] = 0.0f;
            if (o[n].rotation[0] * o[n].rotation[0] + o[n].rotation[1] * o[n].rotation[1] + o[n].rotation[2] * o[n].rotation[2] +
                    o[n].rotation[3] * o[n].rotation[3] > 0.5f)
                n++;
        }
        logged = g_level;
        o[n].joint = 2;
        o[n].rotation[0] = o[n].rotation[1] = o[n].rotation[2] = 0.0f, o[n].rotation[3] = 1.0f;
        o[n].translation[0] = o[n].translation[1] = 0.0f, o[n].translation[2] = -STAND_DROP;
        n++;
        g_set_joints(g_mod, slot, o, n);
    }
    if (g_pvs_prop < 0) return;
    sc = g_pvs_scale;
    if (rd16(logo + 0x34) & 1) {
        g_api->prop_hide(g_mod, g_pvs_prop, 1);
        return;
    }
    g_api->prop_hide(g_mod, g_pvs_prop, 0);
    g_pvs_angle -= STAND_SPIN * 60.0f / (float)SECOND;
    if (g_pvs_angle < -3.14159265f) g_pvs_angle += 6.2831853f;
    a2 = g_pvs_angle * g_pvs_angle, sn = g_pvs_angle, c = 1.0f;
    for (t = g_pvs_angle, k = 1; k < 10; k++) t *= -a2 / (float)((2 * k) * (2 * k + 1)), sn += t;
    for (t = 1.0f, k = 1; k < 10; k++) t *= -a2 / (float)((2 * k - 1) * (2 * k)), c += t;
    for (k = 0; k < 16; k++) pp.matrix[k] = 0.0f;
    pp.size = sizeof pp;
    pp.flags = OPENRAC_PROP_MATRIX;
    pp.matrix[0] = c * sc, pp.matrix[1] = sn * sc;
    pp.matrix[4] = -sn * sc, pp.matrix[5] = c * sc;
    pp.matrix[10] = sc, pp.matrix[15] = 1.0f;
    pp.matrix[12] = rdf(logo + 0x10), pp.matrix[13] = rdf(logo + 0x14), pp.matrix[14] = rdf(logo + 0x18);
    g_api->prop_pose(g_mod, g_pvs_prop, &pp);
}

static void pvs_tick_(void);
static void pvs_tick(void) {
    pvs_tick_();
    g_pvs_tick++; /* after this tick's run: the hero's update runs it next tick (its beam drawn) */
}
static void pvs_tick_(void) {
    uint32_t m, u;
    int k, s;
    if (g_level != g_pvs_level) { /* a new load: the vendor, its logo and the prop went with the last */
        g_pvs_level = g_level, g_pvs_place = -1, g_pvs_slot = -1, g_pvs_prop = -1, g_pvs_wait = 30;
        for (k = 0; k < PV_COUNT; k++)
            if (PV_PLACES[k].level == g_level) g_pvs_place = k;
    }
    if (g_pvs_place < 0 || !g_api->moby_spawn || !g_api->moby_list || (int32_t)rd32(R(D->game_mode)) != 0) return;
    if (g_pvs_slot < 0) {
        if (--g_pvs_wait <= 0) pvs_spawn();
        if (g_pvs_slot < 0 && g_pvs_wait <= 0) g_pvs_place = -1; /* no vendor class here: given up */
        return;
    }
    m = pvs_moby();
    if (rd16(m + 0xAA) != 11) { /* the level's mobys were made again (a death): the vendor too */
        g_pvs_slot = -1, g_pvs_wait = 30;
        return;
    }
    s = rd8(m + 0x20);
    u = rd32(m + 0x64);
    if (!g_pvs_update && s >= 1 && s <= 2 && u >= 0x100000u && u < 0x2000000u) g_pvs_update = u, wr32(m + 0x64, 0);
    pvs_run(); /* if the hero's update didn't this tick: after the tick, its beam left out this once */
    if (g_pvs_update) { /* 0.0.34: the beams and logos at the game's pace (vendor_pace.h) */
        static int said = -2, was = -1;
        vendor_pace_find(g_level, g_pvs_update, D == &DISCS[2] ? 0x1AF070u : 0x1AEFF0u);
        if (said != g_level || was != g_vp_ok) said = g_level, was = g_vp_ok, log_(g_vp_ok ? "vendor pace: the beam's scroll and the logos' turns found" : "vendor pace: not found (the beams keep the mods' extra speed)", 0);
        if (g_vp_level == g_level) vendor_pace_tick();
    }
    pvs_letters();
    { /* a state line once a level and every 20 s near it (0.0.28: the user saw its logo still and no lettering) */
        static int logged = -2, at;
        if (logged != g_level || (pvs_near() && g_now - at > 2 * SECOND)) {
            char b[320];
            uint32_t v = rd32(m + 0x68), lg = in_ram(v) ? rd32(v + 0xC) : 0;
            int n = sappend(b, 0, sizeof b, "Platinum vendor: slot ");
            put_int(b, &n, g_pvs_slot), n = sappend(b, n, sizeof b, " state "), put_int(b, &n, s);
            n = sappend(b, n, sizeof b, " update "), put_int(b, &n, (int)g_pvs_update);
            n = sappend(b, n, sizeof b, " logo "), put_int(b, &n, in_ram(lg) ? (int)rd16(lg + 0xAA) : -1);
            n = sappend(b, n, sizeof b, " dropped "), put_int(b, &n, g_pvs_dropped);
            n = sappend(b, n, sizeof b, " prop "), put_int(b, &n, g_pvs_prop);
            n = sappend(b, n, sizeof b, " joints "), put_int(b, &n, g_set_joints != 0);
            /* 0.0.32: the spin the game's update makes (the logo's manipulators: pvars +0x20 quaternion x1000),
             * the logo's colour, the grow (+0x90) and the beam's first word, to see which part is lost */
            if (in_ram(v)) {
                n = sappend(b, n, sizeof b, " spin "), put_int(b, &n, (int)(rdf(v + 0x20) * 1000.0f)), n = sappend(b, n, sizeof b, "/");
                put_int(b, &n, (int)(rdf(v + 0x2C) * 1000.0f));
                n = sappend(b, n, sizeof b, " grow "), put_int(b, &n, (int)(rdf(v + 0x90) * 100.0f));
            }
            if (in_ram(lg)) n = sappend(b, n, sizeof b, " colour "), put_hex(b, &n, rd32(lg + 0x78));
            if (g_beam) n = sappend(b, n, sizeof b, " beams "), put_int(b, &n, g_beams_n), n = sappend(b, n, sizeof b, " "), put_hex(b, &n, rd32(g_beam));
            b[n] = 0, log_(b, 0);
            logged = g_level, at = g_now;
        }
    }
}

#include "ngpp.h"
#include "endgame.h"
#include "overhealth.h"
#include "outlines.h" /* 1.0.24: the tier outlines drawn by the game */
#include "rcounter.h" /* 1.0.6: the Raritanium counter in the Mining Vehicle */
#include "hudbox.h"
#include "space.h"
#include "bronze.h"
#include "maktar.h"
#include "runstats.h"
#include "runkills.h"
#include "shocker.h"

static void on_frame(void* user) {
    int level = g_api->loaded_level();
    (void)user;
    watch_clock();
    hc_badge_tick();
    if (level != g_level) {
        g_level = level;
        g_disp_level = -2, g_gold_level = -2; /* a reload of the same level passes through -1: props and bolts made again */
        g_drawn_n = 0;
        g_looked = 0;
        {
            int k;
            for (k = 0; k < CLEAR_MAX; k++) g_clear[k][1] = 0;
        }
        g_vehicle_at = 0;
        tiers_cap_reset(); /* 0.0.64: the held XP taken afresh on a new level */
        em_reset();        /* 0.0.75 */
        g_ol_n = 0, g_ol_ui = 0; /* 1.0.24: the new level's UI given the outline tables afresh (outlines.h) */
        oh_reset();        /* 0.0.79 */
    }
    shack_unswap(); /* 0.0.73: the raritanium back before anything else (space.h) */
    if (level < 0) {
        g_table = 0;
        g_shop = 0;
        g_formats = 0;
        return;
    }
    g_table = R(D->table);
    g_slot = R(D->slot);
    g_owned = R(D->owned);
    update_effective();
    em_tick(); /* 0.0.75: which weapons have the tier outline (emblems.h) */
    ol_tick(); /* 1.0.24: the game draws it (outlines.h) */
    oh_tick(); /* 0.0.79: health past 80 (overhealth.h) */
    tiers_rows();
    tiers_xp();
    mech_tick();
    arena_tick();
    maktar_tick(); /* 0.0.55 */
    goals_tick();
    bronze_tick();
    endgame_tick();
    rs_tick(); /* 0.0.84: the playthrough's stats and rewards (runstats.h) */
    looks();
    vehicle();
    boost_vehicle();
    shop();
    pvs_tick();
    vendor();
    gold_tick();
    fx_tick();
    vapor_burst(); /* 0.0.64 */
    zodiac_tick(); /* 0.0.65 */
    ryno_tick();   /* 0.0.67 */
    ct_tick();     /* 0.0.85: the Clank Shocker's turret (shocker.h) */
    space_tick();  /* 0.0.73: Mega space weapons (space.h) */
}

/* 0.0.49 (the user, 14 Dec): Platinum Weapons (this mod's older self) and any NG++ can't run beside
 * Slim's Endgame: each found is logged and named in a box over the game (clash_overlay, hudbox.h). */
static int same_text(const char* a, const char* b) {
    while (*a && *a == *b) a++, b++;
    return *a == *b;
}
static void check_order(void) {
    static const char* const ID[2] = {"rac2-platinum-weapons", "ng-plus-plus"};
    static const char* const NAME[2] = {"Platinum Weapons", "NG++"};
    int i, k, count, self = -1, aim = -1, msf = -1;
    if (g_api->api_minor < 14 || !g_api->mod_count) return;
    count = g_api->mod_count();
    for (i = 0; i < count; i++) {
        openrac_mod_entry e;
        e.size = sizeof e;
        if (g_api->mod_entry(i, &e) != OPENRAC_HOOK_OK || !e.id) continue;
        if (same_text(e.id, "rac2-slims-endgame")) self = i;
        if (same_text(e.id, "rac2-dead-aim")) aim = i;
        if (same_text(e.id, "rac2-model-swap-framework")) msf = i;
        for (k = 0; k < 2; k++) {
            const char* id;
            int j, hit = 0;
            for (id = e.id; *id && !hit; id++) { /* the id holds it (NG++ under any id that names it) */
                for (j = 0; ID[k][j] && id[j] == ID[k][j]; j++) {}
                hit = !ID[k][j];
            }
            if (!hit || (k == 0 && e.id[0] != 'r')) continue;
            if (g_clash_n < 2 && (g_clash_n == 0 || g_clash[0] != NAME[k])) g_clash[g_clash_n++] = NAME[k];
            if (k == 1) g_ngpp_on = 1; /* no NG++ refund while it runs (ngpp.h) */
            g_api->log(g_mod, OPENRAC_LOG_WARN, k ? "NG++ is on: Slim's Endgame and NG++ are incompatible, turn one off in the Mods tab"
                                                 : "Platinum Weapons is on: Slim's Endgame replaces it, turn it off in the Mods tab");
        }
    }
    /* 1.0.28 (the user, 31 Dec): Model Swap Framework's Carbonox judges a hit by the points it is handed, after this
     * mod's difficulty has raised them: its Hero_TakeDamage hook must run inside this one, so it loads first (the
     * mod loaded last runs first). The manifest asks the launcher for that order; this says so if it isn't. */
    if (self >= 0 && msf > self) {
        g_order_msf = 1;
        g_api->log(g_mod, OPENRAC_LOG_WARN, "Model Swap Framework loads after Slim's Endgame: Carbonox's protection would judge hits before "
                                            "the difficulty raises them; switch Slim's Endgame off and on in the Mods tab to load it after");
    }
    g_deadaim_on = aim >= 0;
    if (self >= 0 && aim > self) /* 1.0.2: the pad callbacks in load order (see pad()) */
        g_api->log(g_mod, OPENRAC_LOG_WARN, "Dead Aim loads after Slim's Endgame: the Platinum Multi-Star's throw on the move and the bots' "
                                            "detonate can miss its buttons; switch Slim's Endgame off and on in the Mods tab to load it after");
}

static void mods_loaded(void* user) { (void)user; check_order(); }

/* 1.0.30 (the user, 1 Jan): other mods can ask whether the loaded save's run is held at the game's own difficulty (the
 * hold prompt's "Hold the difficulty until the next run", kept per save in the book's record): its enemies' damage is
 * then the game's own, so Model Swap Framework's Carbonox scaling stops. Service "rac2-slims-endgame/difficulty" 1
 * (OpenRAC 1.42 on): { uint32_t size; int (*vanilla_damage)(void); }, 1 while held, else 0. Game thread. */
typedef struct se_difficulty { uint32_t size; int (*vanilla_damage)(void); } se_difficulty;
static int se_vanilla_damage(void) { return D && g_dhold && g_dhold == cycle() + 1; }
static const se_difficulty g_se_difficulty = {sizeof g_se_difficulty, se_vanilla_damage};

#include "api.h" /* 1.1.1: the service other mods use */

OPENRAC_MOD_EXPORT int openrac_mod_load(const openrac_api* api, openrac_mod* mod) {
    int i;
    g_api = api;
    g_mod = mod;
    if (api->api_major != 1 || api->api_minor < 16) {
        api->fail(mod, "needs OpenRAC's mod interface 1.16 or newer");
        return 1;
    }
    if (!api->game || api->game[0] != 'r' || api->game[3] != '2' || !api->version) {
        api->fail(mod, "only for Going Commando");
        return 1;
    }
    for (i = 0; i < 3 && !D; i++) {
        const char *v = api->version, *w = DISCS[i].version;
        while (*v && *v == *w) v++, w++;
        if (!*v && !*w) D = &DISCS[i];
    }
    if (!D) {
        api->fail(mod, "unknown Going Commando disc (needs ntsc, ntsc2 or pal)");
        return 1;
    }
    g_guest_text = (guest_text_fn)entry(api, OFF_GUEST_TEXT, 22);
    g_material = (moby_material_fn)entry(api, OFF_MOBY_MATERIAL, 23);
    g_material_class = (material_class_fn)entry(api, OFF_MOBY_MATERIAL_CLASS, 34);
    g_weapon_look = (weapon_look_fn)entry(api, OFF_WEAPON_LOOK, 29);
    g_ol_block = (ol_block_fn)entry(api, (uint32_t)offsetof(openrac_api, guest_block), 43); /* 1.0.24: outlines.h */
    g_set_joints = (set_joints_fn)entry(api, OFF_SET_JOINTS, 35);
    if (api->api_minor >= 21 && api->hook_entry)
        g_take_damage = (openrac_rac2_Hero_TakeDamage)api->hook_entry(OPENRAC_RAC2_HOOK_Hero_TakeDamage, OPENRAC_RAC2_SIG_Hero_TakeDamage);
    if (api->api_minor >= 21 && api->hook_entry) /* 1.0.7: the Maktar mod challenges' one weapon (maktar.h) */
        g_mk_equip = (openrac_rac2_Item_Equip)api->hook_entry(OPENRAC_RAC2_HOOK_Item_Equip, OPENRAC_RAC2_SIG_Item_Equip);
    if (OPENRAC_RAC2_HOOK(api, mod, Text_ById, text_by_id, &g_text_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Text_ById hook point: no Platinum names");
    if (OPENRAC_RAC2_HOOK(api, mod, Vendor_BuildList, build_list, &g_build_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Vendor_Price, vendor_price, &g_price_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Item_Upgrade, item_upgrade, &g_upgrade_original) != OPENRAC_HOOK_OK) {
        api->fail(mod, "no vendor hook points");
        return 1;
    }
    api->on_pad(mod, pad, 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Hero_Update, approach_speed, &g_speed_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Hero_Update hook point: the Platinum vendors' beam keeps its colour");
    /* 0.0.98: the game's recount (overhealth.h oh_recount): 0.0.103 the level-up past 80 */
    if (OPENRAC_RAC2_HOOK(api, mod, Hero_UpdateCollectionProgress, oh_recount, &g_recount_original) != OPENRAC_HOOK_OK)
        log_("no Hero_UpdateCollectionProgress hook point: no level-up past 80", 0);
    /* 0.0.103: the mod's health levels in the game's own count (overhealth.h oh_steps) */
    if (OPENRAC_RAC2_HOOK(api, mod, Hero_NanotechSteps, oh_steps, &g_steps_original) != OPENRAC_HOOK_OK)
        log_("no Hero_NanotechSteps hook point: XP past the game's table only past 80, boosts as the game has them", 0);
    OPENRAC_RAC2_HOOK(api, mod, Vendor_DrawList, draw_list, &g_draw_list_original);
    if (OPENRAC_RAC2_HOOK(api, mod, Item_VersionColor, version_color, &g_version_color_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Item_VersionColor hook point: the vendor's icons keep their colour");
    if (OPENRAC_RAC2_HOOK(api, mod, Item_Colors, item_colors, &g_colors_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Item_Colors hook point: no Platinum icons");
    if (OPENRAC_RAC2_HOOK(api, mod, Bolt_SpawnPickup, coin_spawn, &g_coin_original) != OPENRAC_HOOK_OK ||
        OPENRAC_RAC2_HOOK(api, mod, Bolt_Collect, coin_collect, &g_collect_original) != OPENRAC_HOOK_OK)
        log_("no bolt coin hooks: no Bronze Bolts", 0);
    if (api->api_minor >= 9 && api->on_moby_update && api->on_moby_update(mod, bronze_gate, 0) == OPENRAC_HOOK_OK)
        g_puff_gate_ok = 1;
    else
        log_("Bronze glow: the moby gate is another mod's (or missing): the glow is made bronze after the coin makes it", 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_GetHitMessage, get_hit, &g_get_hit_original) != OPENRAC_HOOK_OK)
        api->log(mod, OPENRAC_LOG_WARN, "no Moby_GetHitMessage hook point: the Mining Vehicle has no resistance");
    if (OPENRAC_RAC2_HOOK(api, mod, Level_Load, level_load, &g_load_original) != OPENRAC_HOOK_OK) {
        api->fail(mod, "no Level_Load hook point");
        return 1;
    }
    /* 0.0.91: the SDK's hook points of 1.42.5 */
    if (OPENRAC_RAC2_HOOK(api, mod, Hud_QuickSelect_Draw, qs_draw, &g_qs_draw_original) != OPENRAC_HOOK_OK)
        log_("no Hud_QuickSelect_Draw hook point (OpenRAC before SDK 1.42.5): the quick select shows the game's own name lines", 0);
    if (OPENRAC_RAC2_HOOK(api, mod, Moby_CrystalPickup_Update, crystal_update, &g_crystal_original) != OPENRAC_HOOK_OK)
        log_("no Moby_CrystalPickup_Update hook point (OpenRAC before SDK 1.42.5): no Raritanium x3", 0);
    if (!g_weapon_look)
        api->log(mod, OPENRAC_LOG_WARN, "OpenRAC older than mod interface 1.29: shots keep their look");
    fx_start(api, mod);
    read_settings(0);
    api->on_settings(mod, read_settings, 0);
    api->on_frame(mod, on_frame, 0);
    if (api->api_minor >= 41 && api->size >= offsetof(openrac_api, on_overlay_phases) + sizeof(void*) && api->on_overlay_phases)
        api->on_overlay_phases(mod, overlays, 0, OPENRAC_OVERLAY_PLAYING | OPENRAC_OVERLAY_MENU | OPENRAC_OVERLAY_SCENE | OPENRAC_OVERLAY_UNDER_HUD); /* the health layers over, the HUD box under; 0.0.49: menus and scenes for the incompatible-mod box */
    book_file(0);
    /* 0.0.49: every mod is there only after the last load (on_mods_loaded, 1.42); before it, the ones above */
    if (api->api_minor >= 42 && api->size >= offsetof(openrac_api, on_mods_loaded) + sizeof(void*) && api->on_mods_loaded &&
        api->on_mods_loaded(mod, mods_loaded, 0) == OPENRAC_OK) {}
    else check_order();
    if (api->api_minor >= 42 && api->size >= offsetof(openrac_api, service_provide) + sizeof(void*) && api->service_provide)
        g_se_api.version = se_ver(), /* 1.1.1 (api.h) */
        api->service_provide(mod, "rac2-slims-endgame/difficulty", 1, &g_se_difficulty, sizeof g_se_difficulty),
        api->service_provide(mod, SE_API_SERVICE, SE_API_VERSION, &g_se_api, sizeof g_se_api);
    rs_page_make(api); /* 1.0.5: the deaths on the pause menu's Specials page (OpenRAC 1.43 on) */
    log_(VERSION_LINE, 0);
    log_(D->name, 0);
    return 0;
}

/* Only for a build without the C runtime (clang -ffreestanding, lld-link /noentry /nodefaultlib);
 * the SDK's CMake build links the runtime, which has its own. */
#ifdef OPENRAC_FREESTANDING
int _fltused = 0;
int __stdcall _DllMainCRTStartup(void* h, unsigned reason, void* p) {
    (void)h; (void)reason; (void)p;
    return 1;
}
#endif

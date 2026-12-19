/* Horde for Plutonium T6 r5369. Based on the bo2-maxactors project.
 * This plugin is for a separate, single-player LAN profile only.
 * The plugin ABI uses MSVC-layout vtables with thiscall methods. */
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "size.h"
#include <shellapi.h>

/* ------------------------------------------------------------ new tables */
__attribute__((aligned(64))) uint8_t actor_block[N * STRIDE + PREFIX_BYTES];
#define g_actors (actor_block + PREFIX_BYTES)
__attribute__((aligned(64))) uint8_t g_sv_ainfo[N * 0x4f4];
__attribute__((aligned(64))) uint8_t g_cg_ainfo[N * 0x4f4];
__attribute__((aligned(64))) uint32_t g_tree[N];
__attribute__((aligned(64))) uint8_t g_ext0[(N-32)*100];
__attribute__((aligned(64))) uint8_t g_ext1[(N-32)*100];
/* client per-frame entity draw list (16-byte entries, the game's holds ~175 and
   has no bound check; 3 entries max per entity x 1024 entities fits in 4096) */
__attribute__((aligned(64))) uint8_t g_drawlist[4096 * 16];
/* client per-actor state [localClient*32 + actor], 0x14 bytes; the game's array
   (0x10718a8) ends at the draw list count, which actor 32 overwrote */
__attribute__((aligned(64))) uint8_t g_cl_actstate[4 * (1 << BITS) * 0x14];

void zm_cave1(void);
void zm_cave2(void);
void zm_cave3(void);
void zm_cave4(void);
void zm_cave5(void);
void zm_cave6(void);

/* ------------------------------------------------------------ log file */
static char g_log_path[MAX_PATH];

static void logf_(const char *fmt, ...)
{
    if (!g_log_path[0])
        return;
    FILE *f = fopen(g_log_path, "a");
    if (!f)
        return;
    fprintf(f, "[%lu] ", GetTickCount());
    va_list ap;
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}


/* ------------------------------------------------------------ patch table */

typedef struct {

    uint32_t addr;
    uint8_t len;
    uint8_t old[16];
    uint8_t new_[16];
    const char *why;
} patch_t;

static patch_t g_patches[512];
static int g_npatches;

static void add(uint32_t addr, const char *old_hex, const uint8_t *new_, int new_len, const char *why)
{
    if (g_npatches >= 512 || strlen(old_hex)>32 || new_len*2>(int)strlen(old_hex)) abort();
    patch_t *p = &g_patches[g_npatches++];
    int n = (int)strlen(old_hex) / 2;
    p->addr = addr;
    p->len = (uint8_t)n;
    p->why = why;
    for (int i = 0; i < n; i++) {
        unsigned v;
        sscanf(old_hex + i * 2, "%2x", &v);
        p->old[i] = (uint8_t)v;
    }
    memcpy(p->new_, p->old, n);
    if (new_)
        memcpy(p->new_, new_, new_len);
    for (int i = new_ ? new_len : n; i < n && new_; i++)
        p->new_[i] = 0x90;
}

/* same instruction, one dword replaced at byte offset `at` (rest kept) */
static void add_imm32(uint32_t addr, const char *old_hex, int at, uint32_t v, const char *why)
{
    add(addr, old_hex, NULL, 0, why);
    memcpy(&g_patches[g_npatches - 1].new_[at], &v, 4);
}

static void add_imm8(uint32_t addr, const char *old_hex, int at, uint8_t v, const char *why)
{
    add(addr, old_hex, NULL, 0, why);
    g_patches[g_npatches - 1].new_[at] = v;
}

static void add_rel(uint32_t addr, const char *old_hex, uint8_t op, void *target, const char *why)
{
    uint8_t b[5];
    uint32_t rel = (uint32_t)(uintptr_t)target - (addr + 5);
    b[0] = op;
    memcpy(b + 1, &rel, 4);
    add(addr, old_hex, b, 5, why);
}

enum { EAX, ECX, EDX, EBX, ESP_, EBP, ESI, EDI };

/* lea dst,[idx+cg+disp] -> lea dst,[idx+table+disp-0x72af0] */
static void add_cglea(uint32_t addr, const char *old_hex, int dst, int idx, uint32_t disp)
{
    uint8_t b[6];
    uint32_t v = (uint32_t)(uintptr_t)g_cg_ainfo + disp - 0x72af0;
    b[0] = 0x8d;
    b[1] = (uint8_t)(0x80 | (dst << 3) | idx);
    memcpy(b + 2, &v, 4);
    add(addr, old_hex, b, 6, "cg.bgs.actorInfo -> new table");
}

#ifndef COMPACT
#include "large.h"
#endif
static void build(void)
{
    uint8_t b[8];
    uint32_t v;

    /* ---------------- server */
#ifndef COMPACT
    // This build allocates 0x40000 child records of 28 bytes. Its free
    // list initializer truncates indices at 65536. Keep the full index
    // when linking the existing records, including the tail sentinel.
    const uint8_t full_index[] = {0x8b,0xd1};
    add(0x8f18d0,"0fb7d1",full_index,2,"child variable index");
    add(0x8f18d7,"0fb7ff0fb7d2",full_index,0,"child variable links");
    add(0x8f18fc,"0fb7c9",full_index,0,"child variable tail");
#endif
#ifndef COMPACT
    expand_ai();
#endif
    add_imm32(0x67ee38, "c705ac87330210573a02", 6, (uint32_t)(uintptr_t)g_actors, "level.actors = new array");

    static const uint32_t bounds[] = {0x4aee29, 0x584407, 0x8fa972, 0x53fd91};
    for (int i = 0; i < 4; i++) {
        char hex[16];
        sprintf(hex, "81%02x00e40400", i == 2 ? 0xfd : 0xfe);
        add_imm32(bounds[i], hex, 2, N * STRIDE, "actor loop byte bound");
    }
    add_imm32(0x40b7b4, "3d00e40400", 1, N * STRIDE, "actor init byte bound");

#ifdef XL
    #include "bounds.h"
#else
    static const struct { uint32_t a; uint8_t r; } cnt[] = {
        {0x6ce78d, 0xf8}, {0x615952, 0xf8}, {0x61597e, 0xf8}, {0x60f8d1, 0xfe}, {0x644dcc, 0xf8},
        {0x4a8cd5, 0xf8}, {0x4a8d8e, 0xf8}, {0x4a8dbd, 0xf8}, {0x4a8dff, 0xf8}, {0x4a8eda, 0xf8},
        {0x4a8f0d, 0xf8}, {0x4a8f63, 0xf8}, {0x4a906c, 0xf8}, {0x4a909d, 0xf8}, {0x46eb7c, 0xfe},
        {0x6624c3, 0xfe}, {0x6628a0, 0xf8}, {0x44cd65, 0xfd}};
    for (unsigned i = 0; i < sizeof cnt / sizeof cnt[0]; i++) {
        char hex[8];
        sprintf(hex, "83%02x20", cnt[i].r);
        add_imm8(cnt[i].a, hex, 2, N, "actor loop count");
    }
#endif
    add_imm8(0x4443ef, "8d7008", 2, N / 4, "getfreeactorcount (unrolled x4)");

    static const struct { uint32_t a; const char *old; int at; } svai[] = {
        {0x43c3f1, "0598643202", 1}, {0x4d4d4c, "0598643202", 1}, {0x51459b, "0598643202", 1},
        {0x5a4f33, "81c798643202", 2}, {0x5fa855, "0598643202", 1}, {0x6d6235, "0598643202", 1},
        {0x8f9204, "81c598643202", 2}};
    for (unsigned i = 0; i < sizeof svai / sizeof svai[0]; i++)
        add_imm32(svai[i].a, svai[i].old, svai[i].at, (uint32_t)(uintptr_t)g_sv_ainfo, "level_bgs.actorInfo -> new table");

    add_rel(0x4d83c0, "ba2000000068", 0xe9, zm_cave6, "actor entity: reserved range, then G_Spawn");
    add_imm32(0x4554ad, "8b048558ec3f02", 3, (uint32_t)(uintptr_t)g_tree, "per-actor tree table -> new table");

    /* ---------------- network: actor number 5 -> BITS bits */
    add_imm8(0xd49a88 + 12, "05000000", 0, BITS, "netfield lerp.u.actor.index.actorNum bits");
    add_imm8(0x5efb32, "6a05", 1, BITS, "server actor remove: number bits");
    add_imm8(0x5efb64, "6a05", 1, BITS, "server actor delta: number bits");
    add_imm8(0x683b01, "6a05", 1, BITS, "client actor parse: number bits");

    /* ---------------- client snapshot */
#ifndef XL
    add_imm8(0x4c36d7, "83f820", 2, N, "CL_GetSnapshot actor clamp");
#endif
    add_imm32(0x4c36dc, "c744241820000000", 4, N, "CL_GetSnapshot actor clamp");
    add_rel(0x4c3726, "8344241064", 0xe8, zm_cave1, "snapshot copy -> ext buffer");
    add_rel(0x54210d, "8344241864", 0xe8, zm_cave2, "cg actor loop A -> ext buffer");
    add_rel(0x542c30, "8344241064", 0xe8, zm_cave3, "cg actor loop B -> ext buffer");

    /* ---------------- client actorInfo table */
    add_cglea(0x541ec2, "8dac02f02a0700", EBP, EDX, 0x72af0);
    add_cglea(0x542c1e, "8d9408f02a0700", EDX, EAX, 0x72af0);
    add_cglea(0x46dacb, "8d9401f02a0700", EDX, ECX, 0x72af0);
    add_cglea(0x4b48fe, "8db408f02a0700", ESI, EAX, 0x72af0);
    add_cglea(0x684f7f, "8d8411f02a0700", EAX, ECX, 0x72af0);
    add_cglea(0x594ef8, "8dbc01f02a0700", EDI, ECX, 0x72af0);
    add_cglea(0x5c4227, "8d8408f02a0700", EAX, EAX, 0x72af0);
    add_cglea(0x7d2b60, "8dbc3af02a0700", EDI, EDX, 0x72af0);
    add_cglea(0x6957eb, "8dbc30dc2e0700", EDI, EAX, 0x72edc);

    add_rel(0x5c4219, "8d840828910000c3", 0xe9, zm_cave4, "bgs actorInfo accessor -> cave");

    add_rel(0x7aa526, "81c6e02f0700", 0xe8, zm_cave5, "cg tree alloc: clear + new base");
    add_imm32(0x7aa52c, "bb20000000", 1, N, "cg tree alloc count");
    b[0] = 0xbe;
    v = (uint32_t)(uintptr_t)g_cg_ainfo + 0x4f0;
    memcpy(b + 1, &v, 4);
    add(0x7a9e35, "8db3e02f0700", b, 5, "cg tree free base");
    add_imm32(0x7a9e3b, "bf20000000", 1, N, "cg tree free count");
    b[0] = 0xbb;
    v = (uint32_t)(uintptr_t)g_cg_ainfo + 0x3ac;
    memcpy(b + 1, &v, 4);
    add(0x929331, "81c39c2e0700", b, 5, "cg actor sound handle reset -> new table");

    uint32_t dl = (uint32_t)(uintptr_t)g_drawlist;
    add_imm32(0x79bd93, "89b038100701", 2, dl, "draw list append -> new array");
    add_imm32(0x79bd9f, "f30f11803c100701", 4, dl + 4, "draw list append -> new array");
    add_imm32(0x79bda7, "898840100701", 2, dl + 8, "draw list append -> new array");
    add_imm32(0x79bdfb, "f30f118844100701", 4, dl + 12, "draw list append -> new array");
    add_imm32(0x6c37a6, "6838100701", 1, dl, "draw list sort -> new array");
    add_imm32(0x6c37c4, "bf3c100701", 1, dl + 4, "draw list walk -> new array");

    uint32_t as = (uint32_t)(uintptr_t)g_cl_actstate;
    add_imm32(0x54dd21, "6880020000", 1, N * 0x14, "cl actor state clear size");
    add_imm32(0x54dd28, "68a8180701", 1, as, "cl actor state clear -> new array");
    add_imm8(0x6f4aa1, "c1e705", 2, BITS, "cl actor state: client stride");
    add_imm8(0x6f4ab8, "c1e005", 2, BITS, "cl actor state: client stride");
    add_imm8(0x7db598, "c1e005", 2, BITS, "cl actor state: client stride");
    add_imm32(0x6f4aac, "c60485b418070100", 3, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4ac4, "80beb418070100", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4acd, "8b8ea8180701", 2, as, "cl actor state -> new array");
    add_imm32(0x6f4af0, "80beb418070100", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4af9, "c686b418070101", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4b06, "8996b0180701", 2, as + 8, "cl actor state -> new array");
    add_imm32(0x6f4b0e, "c686b418070100", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4b15, "80beb418070100", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4b48, "898ea8180701", 2, as, "cl actor state -> new array");
    add_imm32(0x6f4b4e, "80beb418070100", 2, as + 0xc, "cl actor state -> new array");
    add_imm32(0x6f4b5d, "8996ac180701", 2, as + 4, "cl actor state -> new array");
    add_imm32(0x7db5a4, "803c85b418070100", 3, as + 0xc, "cl actor state -> new array");
}

static int g_applied;

static int apply(void)
{
    if (g_applied)
        return 1;
    build();

    // Verify all sites before reserving write access to any pages.
    DWORD old[512];
    for (int i=0; i<g_npatches; ++i) {
        patch_t *p = &g_patches[i];
        void *at = (void *)(uintptr_t)p->addr;
        if (IsBadReadPtr(at,p->len) || memcmp(at,p->old,p->len)) {
            logf_("Horde inactive. Mismatch at %08x (%s)", p->addr, p->why);
            return 0;
        }
        for (int j=0; j<i; ++j) {
            patch_t *q=&g_patches[j];
            if (p->addr < q->addr+q->len && q->addr < p->addr+p->len) {
                logf_("Horde inactive. Overlap at %08x", p->addr);
                return 0;
            }
        }
    }
    int i=0;
    for (; i<g_npatches; ++i) {
        patch_t *p=&g_patches[i];
        if (!VirtualProtect((void *)p->addr,p->len,PAGE_EXECUTE_READWRITE,&old[i]))
            break;
    }
    if (i==g_npatches) {
        for (int j=0; j<i; ++j) {
            patch_t *p=&g_patches[j];
            memcpy((void *)p->addr,p->new_,p->len);
        }
        FlushInstructionCache(GetCurrentProcess(),NULL,0);
        g_applied=1;
    }
    // Reverse order matters when multiple sites share a page.
    while (i>0) {
        patch_t *p=&g_patches[--i];
        DWORD ignored;
        VirtualProtect((void *)p->addr,p->len,old[i],&ignored);
    }
    if (g_applied)
        logf_("Enabled %d actor slots. Checked %d sites.",N,g_npatches);
    else
        logf_("Horde inactive. Cannot prepare all pages.");
    return g_applied;
}

/* ------------------------------------------------------------ SDK glue (MSVC ABI) */
typedef struct iinterface iinterface;
typedef struct { void *self_vt; } logging_obj;

typedef struct {
    void *dtor;
    void *callbacks, *client_command, *gsc;
    logging_obj *(__thiscall *logging)(iinterface *);
    void *scheduler;
} iinterface_vt;
struct iinterface { const iinterface_vt *vt; };

typedef struct {
    void (__thiscall *info)(logging_obj *, const char *);
    void (__thiscall *warn)(logging_obj *, const char *);
    void (__thiscall *error)(logging_obj *, const char *);
} logging_vt;

typedef struct plugin plugin;
typedef struct {
    void *(__thiscall *dtor)(plugin *, unsigned);
    uint32_t (__thiscall *plugin_version)(plugin *);
    const char *(__thiscall *plugin_name)(plugin *);
    int (__thiscall *is_game_supported)(plugin *, int);
    void (__thiscall *on_startup)(plugin *, iinterface *, int);
    void (__thiscall *on_shutdown)(plugin *);
} plugin_vt;
struct plugin { const plugin_vt *vt; };

static void plutonium_log(iinterface *api, const char *msg)
{
    logging_obj *lg = api->vt->logging(api);
    const logging_vt *vt = *(const logging_vt **)lg;
    vt->info(lg, msg);
}

static void *__thiscall p_dtor(plugin *self, unsigned flags) { (void)flags; return self; }
static uint32_t __thiscall p_version(plugin *self) { (void)self; return 1; }
static const char *__thiscall p_name(plugin *self) { (void)self; return "horde"; }
static int __thiscall p_supported(plugin *self, int game) { (void)self; return game == 3; /* t6 */ }

static void __thiscall p_startup(plugin *self, iinterface *api, int game)
{
    (void)self;
    (void)game;
    wchar_t opt[4];
    if (GetEnvironmentVariableW(L"HORDE_PROFILE",opt,4)!=1 || opt[0]!=L'1') return;
    int argc=0;
    LPWSTR *args=CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!args) return;
    int lan=0;
    for (int i=2;i<argc;i++) if (!_wcsicmp(args[i],L"-lan")) lan=1;
    int ok=argc>2 && !_wcsicmp(args[1],L"t6zm") && lan;
    LocalFree(args);
    if (!ok) return;
    if (apply())
        plutonium_log(api,"Horde enabled for offline Zombies\n");
    else
        plutonium_log(api,"Horde inactive. Version mismatch or incompatible plugin\n");
}

static void __thiscall p_shutdown(plugin *self) { (void)self; }

static const plugin_vt g_vt = {p_dtor, p_version, p_name, p_supported, p_startup, p_shutdown};
static plugin g_plugin = {&g_vt};

__declspec(dllexport) plugin *__cdecl on_initialize(void)
{
    return &g_plugin;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        GetModuleFileNameA(inst, g_log_path, MAX_PATH);
        char *dot = strrchr(g_log_path, '.');
        if (dot && dot-g_log_path < MAX_PATH-4)
            strcpy(dot, ".log");
    }
    return TRUE;
}

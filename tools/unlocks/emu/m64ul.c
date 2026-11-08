/* m64ul: deterministic frame-scripted mupen64plus driver (unlocks agent copy of tools/frontend/m64fe.c).
 * Change: logs EVERY frame (not only changes) the words the cheat code matcher
 * and the CHEATS screen read/write, so the C can be replayed on them.
 * usage: m64fe rom.z64 script.txt outdir
 * script lines: "<frame> btn <hex>" | "<frame> dump <name>" | "<frame> shot <name>"
 *               "<frame> save <name>" | "<frame> load <path>" | "<frame> quit"
 * Every frame, logs changes of watched words to outdir/trace.log:
 *   state 0x801174B4/B8/BC, mode-sel 0x803B469C, confirm 0x803B46A0,
 *   game mode 0x8014A110, ui count 0x801613AC, ctl 0x8015694C */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m64p_common.h"
#include "m64p_frontend.h"
#include "m64p_plugin.h"
typedef m64p_error (*pfn_CoreStartup)(int, const char*, const char*, void*, ptr_DebugCallback, void*, ptr_StateCallback);
typedef m64p_error (*pfn_CoreDoCommand)(m64p_command, int, void*);
typedef m64p_error (*pfn_CoreAttachPlugin)(m64p_plugin_type, m64p_dynlib_handle);
typedef void* (*pfn_DebugMemGetPointer)(int);
typedef m64p_error (*pfn_PluginStartup)(m64p_dynlib_handle, void*, ptr_DebugCallback);
__attribute__((visibility("default"))) volatile unsigned ul_buttons = 0;
static pfn_CoreDoCommand DoCommand; static pfn_DebugMemGetPointer MemGetPointer;
static char outdir[512]; static FILE *trace;
typedef struct { unsigned frame; char op[8]; char arg[400]; } Act;
static Act acts[4096]; static int nact, cur;
/* 0 state, 1 0x801164A0 (byte 1 = CHEATS menu on), 2 main-menu sel, 3 cheat sel,
 * 4 edge, 5 held, 6 up/down, 7 timer f32, 8 code idx, 9 code ptr, 10-14 revealed[21]
 * (0x8011648C..), 15-25 cheat value mirror 0x801164A4.., 26 0x8017A4D8 (car coll),
 * 27 0x801427A0 (fog/env byte 0), 28 0x80142B00 (invincible), 29 0x8013FECC (mines),
 * 30 frame counter 0x80143FF4, 31 CHEATS-screen init byte word, 32 exit word */
static unsigned W[] = {0x801174B4,0x801164A0,0x803B6A68,0x803B3094,0x8015694C,0x80156944,0x80149784,0x8002EB90,
  0x803B4280,0x803B4278,0x8011648C,0x80116490,0x80116494,0x80116498,0x8011649C,
  0x801164A4,0x801164A8,0x801164AC,0x801164B0,0x801164B4,0x801164B8,0x801164BC,0x801164C0,0x801164C4,0x801164C8,0x801164CC,
  0x8017A4D8,0x801427A0,0x80142B00,0x8013FECC,0x80143FF4,0x803B308C,0x803B3098};
#define NW (sizeof W / sizeof W[0])
static unsigned last[NW]; static int first = 1;
static unsigned rd32(unsigned char *r, unsigned a) { a &= 0x7FFFFF; /* RDRAM host order = word-swapped */
  return *(unsigned *)(r + (a & ~3u)); }
static void shot(const char *name) {
  static unsigned char buf[640*480*4]; char p[1024]; snprintf(p, sizeof p, "%s/%s.raw", outdir, name);
  m64p_error e = DoCommand(M64CMD_READ_SCREEN, 1, buf); FILE *o = fopen(p, "wb");
  if (o) { fwrite(buf, 1, 640*480*3, o); fclose(o); } fprintf(trace, "SHOT %s rc=%d\n", name, (int)e); }
static void dump(const char *name) {
  unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM); char p[1024]; snprintf(p, sizeof p, "%s/%s.bin", outdir, name);
  FILE *o = fopen(p, "wb"); if (o && r) { fwrite(r, 1, 0x800000, o); fclose(o); } fprintf(trace, "DUMP %s\n", name); }
static void FrameCallback(unsigned frame) {
  unsigned char *r = MemGetPointer ? MemGetPointer(M64P_DBG_PTR_RDRAM) : 0;
  if (r) { unsigned v[NW];
    for (unsigned i = 0; i < NW; i++) v[i] = rd32(r, W[i]);
    fprintf(trace, "F %u", frame); for (unsigned i = 0; i < NW; i++) fprintf(trace, " %08X", v[i]); fprintf(trace, "\n"); fflush(trace);
    memcpy(last, v, sizeof v); first = 0; }
  while (cur < nact && acts[cur].frame <= frame) {
    Act *a = &acts[cur++];
    if (!strcmp(a->op, "btn")) ul_buttons = (unsigned)strtoul(a->arg, 0, 16);
    else if (!strcmp(a->op, "dump")) dump(a->arg);
    else if (!strcmp(a->op, "shot")) shot(a->arg);
    else if (!strcmp(a->op, "save")) { char p[1024]; snprintf(p, sizeof p, "%s/%s.st", outdir, a->arg); DoCommand(M64CMD_STATE_SAVE, 1, p); }
    else if (!strcmp(a->op, "load")) DoCommand(M64CMD_STATE_LOAD, 1, a->arg);
    else if (!strcmp(a->op, "quit")) DoCommand(M64CMD_STOP, 0, NULL);
    fprintf(trace, "ACT %u %s %s\n", frame, a->op, a->arg); fflush(trace);
  }
}
static void Dbg(void *c, int l, const char *m) { (void)c; if (l <= M64MSG_WARNING) fprintf(stderr, "[m64 %d] %s\n", l, m); }
static void St(void *c, m64p_core_param p, int v) { (void)c;(void)p;(void)v; }
static void *sym(void *h, const char *n) { void *p = dlsym(h, n); if (!p) { fprintf(stderr, "missing %s\n", n); exit(1); } return p; }
int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: m64fe rom script outdir\n"); return 1; }
  snprintf(outdir, sizeof outdir, "%s", argv[3]);
  char tp[600]; snprintf(tp, sizeof tp, "%s/trace.log", outdir); trace = fopen(tp, "w");
  FILE *sf = fopen(argv[2], "r"); char line[512];
  while (sf && fgets(line, sizeof line, sf) && nact < 4096) { Act a = {0}; if (line[0] == '#') continue;
    if (sscanf(line, "%u %7s %399s", &a.frame, a.op, a.arg) >= 2) acts[nact++] = a; }
  if (sf) fclose(sf);
  void *core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
  pfn_CoreStartup Startup = sym(core, "CoreStartup"); DoCommand = sym(core, "CoreDoCommand");
  pfn_CoreAttachPlugin Attach = sym(core, "CoreAttachPlugin"); MemGetPointer = sym(core, "DebugMemGetPointer");
  FILE *rf = fopen(argv[1], "rb"); fseek(rf, 0, SEEK_END); long n = ftell(rf); fseek(rf, 0, SEEK_SET);
  unsigned char *rom = malloc(n); if (fread(rom, 1, n, rf) != (size_t)n) return 1; fclose(rf);
  if (Startup(0x020000, "/tmp/m64-unlocks/cfg", "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, Dbg, NULL, St)) return 1;
  if (DoCommand(M64CMD_ROM_OPEN, (int)n, rom)) return 1;
  const char *pl[] = { "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib", "/tmp/m64-unlocks/m64ulinput.dylib",
    "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
  m64p_plugin_type ty[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
  for (int i = 0; i < 3; i++) { void *h = dlopen(pl[i], RTLD_NOW); if (!h) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    pfn_PluginStartup ps = dlsym(h, "PluginStartup"); if (ps) ps(core, NULL, Dbg); if (Attach(ty[i], h)) return 1; }
  DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
  int lim = getenv("M64FE_LIMIT") ? 1 : 0; DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
  DoCommand(M64CMD_EXECUTE, 0, NULL);
  DoCommand(M64CMD_STOP, 0, NULL); ((void (*)(void))sym(core, "CoreShutdown"))(); fclose(trace); return 0;
}

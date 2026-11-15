/* m64cov: frame-scripted mupen64plus driver for oracle coverage captures (coverage/1); copy of tools/debugmenu/m64dm.c.
 * Copy of tools/frontend/m64fe.c (frontend agent) with byte pokes and a private
 * config dir (/tmp/m64-cov1/cfg). Never touches /tmp/m64ctl.
 * usage: m64dm rom.z64 script.txt outdir
 * script lines (frame-ordered):
 *   <f> btn <hex>          m64p BUTTONS value for controller 1 (R=1 L=2 D=4 U=8 START=0x10 Z=0x20
 *                          B=0x40 A=0x80 CR=0x100 CL=0x200 CD=0x400 CU=0x800 RT=0x1000 LT=0x2000)
 *   <f> poke8 ADDR:VAL     write one byte (N64 virtual/physical address, hex) once
 *   <f> force8 ADDR:VAL    write the byte every frame from now on (max 16)
 *   <f> dump <name> | shot <name> | save <name> | load <path> | quit
 * trace.log: a line whenever a watched word changes:
 *   state 801174B4, next 801174B8, latch 801174BC, mainSel 803B6A68, w801164A0,
 *   anyCur 80156944, anyEdge 8015694C, tbl 803B65E8, ui-count 801613AC */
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
__attribute__((visibility("default"))) volatile unsigned fe_buttons = 0;
static pfn_CoreDoCommand DoCommand; static pfn_DebugMemGetPointer MemGetPointer;
static char outdir[512]; static FILE *trace;
typedef struct { unsigned frame; char op[8]; char arg[400]; } Act;
static Act acts[4096]; static int nact, cur;
#define NW 9
static unsigned W[NW] = {0x801174B4,0x801174B8,0x801174BC,0x803B6A68,0x801164A0,0x80156944,0x8015694C,0x803B65E8,0x801613AC};
static unsigned last[NW]; static int first = 1;
static unsigned fa[16], fv[16]; static int nf;
static unsigned rd32(unsigned char *r, unsigned a) { a &= 0x7FFFFF; return *(unsigned *)(r + (a & ~3u)); }
static void wr8(unsigned char *r, unsigned a, unsigned v) { a &= 0x7FFFFF; r[(a & ~3u) | (3 - (a & 3))] = (unsigned char)v; }
static void shot(const char *name) {
  static unsigned char buf[640*480*4]; char p[1024]; snprintf(p, sizeof p, "%s/%s.raw", outdir, name);
  m64p_error e = DoCommand(M64CMD_READ_SCREEN, 1, buf); FILE *o = fopen(p, "wb");
  if (o) { fwrite(buf, 1, 640*480*3, o); fclose(o); } fprintf(trace, "SHOT %s rc=%d\n", name, (int)e); }
static void dump(const char *name) {
  unsigned char *r = MemGetPointer(M64P_DBG_PTR_RDRAM); char p[1024]; snprintf(p, sizeof p, "%s/%s.bin", outdir, name);
  FILE *o = fopen(p, "wb"); if (o && r) { fwrite(r, 1, 0x800000, o); fclose(o); } fprintf(trace, "DUMP %s\n", name); }
static void FrameCallback(unsigned frame) {
  unsigned char *r = MemGetPointer ? MemGetPointer(M64P_DBG_PTR_RDRAM) : 0;
  if (r) for (int i = 0; i < nf; i++) wr8(r, fa[i], fv[i]);
  if (r) { int ch = first; unsigned v[NW];
    for (int i = 0; i < NW; i++) { v[i] = rd32(r, W[i]); if (v[i] != last[i]) ch = 1; }
    if (ch) { fprintf(trace, "F %u", frame); for (int i = 0; i < NW; i++) fprintf(trace, " %08X", v[i]); fprintf(trace, "\n"); fflush(trace);
      memcpy(last, v, sizeof v); first = 0; } }
  while (cur < nact && acts[cur].frame <= frame) {
    Act *a = &acts[cur++];
    if (!strcmp(a->op, "btn")) fe_buttons = (unsigned)strtoul(a->arg, 0, 16);
    else if (!strcmp(a->op, "poke8") || !strcmp(a->op, "force8")) {
      unsigned ad = 0, vv = 0; if (sscanf(a->arg, "%x:%x", &ad, &vv) == 2 && r) {
        wr8(r, ad, vv); if (a->op[0] == 'f' && nf < 16) { fa[nf] = ad; fv[nf] = vv; nf++; } } }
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
  if (argc < 4) { fprintf(stderr, "usage: m64dm rom script outdir\n"); return 1; }
  snprintf(outdir, sizeof outdir, "%s", argv[3]);
  char tp[600]; snprintf(tp, sizeof tp, "%s/trace.log", outdir); trace = fopen(tp, "w");
  if (!trace) { perror(tp); return 1; }
  FILE *sf = fopen(argv[2], "r"); char line[512];
  while (sf && fgets(line, sizeof line, sf) && nact < 4096) { Act a = {0}; if (line[0] == '#') continue;
    if (sscanf(line, "%u %7s %399s", &a.frame, a.op, a.arg) >= 2) acts[nact++] = a; }
  if (sf) fclose(sf);
  void *core = dlopen("/opt/homebrew/opt/mupen64plus/lib/libmupen64plus.dylib", RTLD_NOW);
  if (!core) { fprintf(stderr, "%s\n", dlerror()); return 1; }
  pfn_CoreStartup Startup = sym(core, "CoreStartup"); DoCommand = sym(core, "CoreDoCommand");
  pfn_CoreAttachPlugin Attach = sym(core, "CoreAttachPlugin"); MemGetPointer = sym(core, "DebugMemGetPointer");
  FILE *rf = fopen(argv[1], "rb"); if (!rf) { perror(argv[1]); return 1; }
  fseek(rf, 0, SEEK_END); long n = ftell(rf); fseek(rf, 0, SEEK_SET);
  unsigned char *rom = malloc(n); if (fread(rom, 1, n, rf) != (size_t)n) return 1; fclose(rf);
  const char *cfg = getenv("M64COV_CFG") ? getenv("M64COV_CFG") : "/tmp/m64-cov1/cfg";
  if (Startup(0x020000, cfg, "/opt/homebrew/Cellar/mupen64plus/2.6.0/share/mupen64plus", NULL, Dbg, NULL, St)) return 1;
  if (DoCommand(M64CMD_ROM_OPEN, (int)n, rom)) return 1;
  const char *inp = getenv("M64COV_INPUT") ? getenv("M64COV_INPUT") : "/tmp/m64-cov1/m64covinput.dylib";
  const char *pl[] = { "/opt/homebrew/lib/mupen64plus/mupen64plus-video-glide64mk2.dylib", inp,
    "/opt/homebrew/Cellar/mupen64plus/2.6.0/lib/mupen64plus/mupen64plus-rsp-hle.dylib" };
  m64p_plugin_type ty[] = { M64PLUGIN_GFX, M64PLUGIN_INPUT, M64PLUGIN_RSP };
  for (int i = 0; i < 3; i++) { void *h = dlopen(pl[i], RTLD_NOW); if (!h) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    pfn_PluginStartup ps = dlsym(h, "PluginStartup"); if (ps) ps(core, NULL, Dbg); if (Attach(ty[i], h)) return 1; }
  DoCommand(M64CMD_SET_FRAME_CALLBACK, 1, (void *)FrameCallback);
  int lim = getenv("M64COV_LIMIT") ? 1 : 0; DoCommand(M64CMD_CORE_STATE_SET, M64CORE_SPEED_LIMITER, &lim);
  DoCommand(M64CMD_EXECUTE, 0, NULL);
  DoCommand(M64CMD_STOP, 0, NULL); ((void (*)(void))sym(core, "CoreShutdown"))(); fclose(trace); return 0;
}

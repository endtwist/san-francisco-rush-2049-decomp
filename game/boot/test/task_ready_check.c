/* game/boot/test/task_ready_check.c — __scTaskReady (ROM 0x80000BA4) in the MIPS interpreter against the native bs_task_ready (boot_sched.c).
 *
 * The scheduler's "may this graphics task draw now" test: t when the VI's current and next frame buffers are the same and, with a frame
 * pending (pending_fb 0x8002AFA4), at least two retraces have passed since the last swap (sc->retrace_count at sched + 0x27C, lastswap
 * 0x8002AFA8); else NULL. The ROM reads the frame buffers through osViGetCurrentFramebuffer / osViGetNextFramebuffer (the framep of the
 * contexts __osViCurr 0x8002C460 / __osViNext 0x8002C464 name); the native one through the platform layer's VI contexts
 * (native/nat_hw.c, written here through nat_hw_vi_view). Both sides get the same inputs; the return value is compared (t, NULL).
 * Inputs: current / next frame buffer equal or not (both the boot value 0x80000000 and frame buffer addresses), pending_fb NULL or not,
 * retrace_count - lastswap over 0, 1, 2, 3, large and wrapping (unsigned), t NULL or not.
 *   task_ready_check IMAGE.gz     (a big-endian 8 MB image: dumps/fA/caps/fA_ghost2_f8000697C_0.bin.gz); exit 0 iff every case agrees.
 * Build: as inflate_check in game/boot/test.sh (the boot sources, $INFL_LINK, the production library). On merge-6 53b3aac52: 420 cases (the ROM
 * answers t in 72, NULL in 348), 0 differ. */
#include "runtime/pp_rt.h"
#include "runtime/test/mipsi.h"
#include "runtime/pp_registry.h"
#include "native/types.h"
#include "native/nat_kernel_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "boot.h"
#include "../tools/native/harness/dc_iface.h"
/* zlib's reader, declared here: native/types.h defines the game's own z_stream_s, which <zlib.h> would redefine */
typedef void *gzFile;
gzFile gzopen(const char *path, const char *mode);
int gzread(gzFile f, void *buf, unsigned len);
int gzclose(gzFile f);

OSScTask *bs_task_ready(OSSched *sc, OSScTask *t);
BootStats boot_stats;
const PPPortInfo *const pp_registry[] = { 0 };   /* no registry: every function here is the native one */
const int pp_registry_count = 0;
void boot_os_spin(void) { pp_fault("task_ready_check: not reached", 0); }
void boot_os_idle(void) { pp_fault("task_ready_check: not reached", 0); for (;;) { } }
int (*boot_os_si_read_hook)(u8 *block);
/* the replay engine's hooks the native state module (harness/state_native.c, linked for the platform layer) calls: no recorded case here */
const DcPtrRoot dc_ptr_roots[1];
const unsigned dc_nptr_roots = 0;
void dc_assume_word(u32 n64, u32 v) { (void)n64; (void)v; }
void dc_assume_entry_word(u32 n64, u32 v) { (void)n64; (void)v; }
int dc_seed_word(u32 n64, u32 v) { (void)n64; (void)v; return 0; }
int dc_case_exit_word(u32 n64, u32 *val) { (void)n64; (void)val; return 0; }
const u32 *dc_real_callee_words(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
const u32 *dc_si_recorded_read(u32 *n, u32 lo, u32 hi) { (void)lo; (void)hi; *n = 0; return NULL; }
int dc_si_answer(u8 *block) { (void)block; return 0; }
u32 dc_case_running_function(void) { return 0; }   /* no diffcheck case runs here: no function under test */

#define SC 0x8002E8E8u
#define VI_CURR 0x8002C460u
#define VI_NEXT 0x8002C464u
#define PENDING 0x8002AFA4u
#define LASTSWAP 0x8002AFA8u

static u32 img_rd(u32 a) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3]; }
static void img_wr(u32 a, u32 v) { u8 *b = mipsi_mem + (a & 0x1FFFFFFFu); b[0] = (u8)(v >> 24); b[1] = (u8)(v >> 16); b[2] = (u8)(v >> 8); b[3] = (u8)v; }

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: task_ready_check IMAGE.gz\n"); return 2; }
    mipsi_mem = calloc(1, MIPSI_MEM_SIZE);
    u8 *base = malloc(MIPSI_MEM_SIZE);
    gzFile z = gzopen(argv[1], "rb");
    if (!z || gzread(z, mipsi_mem, MIPSI_RAM_SIZE) != (int)MIPSI_RAM_SIZE) { fprintf(stderr, "image %s\n", argv[1]); return 2; }
    gzclose(z);
    memcpy(base, mipsi_mem, MIPSI_MEM_SIZE);
    NatViView vv;
    nat_hw_vi_view(&vv);
    static OSSched sc_native;
    static OSScTask task_native;
    static u16 frame_native[4];
    const u32 fbs[][2] = { { 0x80000000u, 0x80000000u }, { 0x80200000u, 0x80200000u }, { 0x80200000u, 0x80225800u }, { 0x80225800u, 0x80200000u },
                           { 0x80000000u, 0x80200000u } };
    const u32 deltas[] = { 0, 1, 2, 3, 100, 0xFFFFFFFFu, 0x80000000u };
    const u32 retraces[] = { 5, 0x10000, 0xFFFFFFFEu };
    long n = 0, bad = 0, nt = 0;
    for (unsigned f = 0; f < sizeof fbs / sizeof *fbs; f++)
        for (int pend = 0; pend < 2; pend++)
            for (unsigned d = 0; d < sizeof deltas / sizeof *deltas; d++)
                for (unsigned r = 0; r < sizeof retraces / sizeof *retraces; r++)
                    for (int tn = 0; tn < 2; tn++) {
                        u32 retrace = retraces[r], last = retrace - deltas[d], t = tn ? 0x80300000u : 0;
                        memcpy(mipsi_mem, base, MIPSI_MEM_SIZE);
                        img_wr(img_rd(VI_CURR) + 4, fbs[f][0]);
                        img_wr(img_rd(VI_NEXT) + 4, fbs[f][1]);
                        img_wr(PENDING, pend ? 0x80200000u : 0);
                        img_wr(LASTSWAP, last);
                        img_wr(SC + 0x27C, retrace);
                        MipsCpu c; mipsi_init(&c);
                        c.r[29] = (u64)(s64)(s32)(MIPSI_STACK_TOP - 0x800);
                        c.r[4] = (u64)(s64)(s32)SC; c.r[5] = (u64)(s64)(s32)t;
                        if (mipsi_call(&c, 0x80000BA4u, 1000000ull)) { printf("FAIL ROM fault %s\n", c.fault_msg); bad++; n++; continue; }
                        u32 rv = (u32)c.r[2];
                        /* native: the same inputs */
                        ((u32 *)vv.curr)[1] = fbs[f][0];                 /* ViContext.framep (state, retrace_count u16, then framep) */
                        ((u32 *)vv.next)[1] = fbs[f][1];
                        pending_fb = pend ? frame_native : NULL;
                        lastswap = last;
                        sc_native.retrace_count = retrace;
                        OSScTask *cv = bs_task_ready(&sc_native, tn ? &task_native : NULL);
                        int same = (rv == 0) == (cv == NULL) && (rv == 0 || rv == t);
                        n++;
                        nt += rv != 0;
                        if (!same) { bad++; if (bad < 20) printf("FAIL fb %08X/%08X pending %d retrace %08X lastswap %08X t %08X: ROM %08X native %s\n",
                                                                   fbs[f][0], fbs[f][1], pend, retrace, last, t, rv, cv ? "t" : "NULL"); }
                    }
    printf("%s task_ready_check: %ld cases (the ROM answers t in %ld, NULL in %ld), ROM = native, %ld differ\n", bad ? "FAIL" : "PASS", n, nt, n - nt, bad);
    return bad ? 1 : 0;
}

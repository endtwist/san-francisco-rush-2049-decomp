/* tools/gate/crash_compare.c — DEVELOPMENT / validation tool (docs/078): frame-by-frame
 * comparison of our build with an emulator wreck capture (tools/gate/crash_capture.py ->
 * NAME.crf.gz, every poll's RDRAM + the pad words the game read).
 *
 * Two starts:
 *   --from POLL     the captured RDRAM of that poll is loaded into the app's library
 *                   (gcb_load_snapshot: a development fixture, never the app's path);
 *   --grid V        the app's own standalone start (gcb_standalone_start, venue V, no
 *                   snapshot) aligned with the stream's first race frame (--grid-poll P:
 *                   the poll of the emulator's first race frame, from NAME.log).
 * Then one gcb_step per poll with that poll's recorded pad words (mupen BUTTONS ->
 * OSContPad bits, stick bytes), the app's flags (input + race + AI), and after every
 * step the mirror is compared with the next captured poll over the key structures:
 *   car records 0x8014A250 + i*0x808 (i < 8), player records 0x80152818 + i*0x3B8,
 *   the per-car effect records 0x80154660 + i*0x190, game state / race globals
 *   0x801174B4, 0x8014A110, 0x801525F0.
 * Output: per tick the number of differing bytes per structure (player car first), the
 * crash-chain fields of the player car (crash byte +0x640, wreck state rec+0x358,
 * rec+0xED, +0x6C4, +0x71C, position) on both sides, and the FIRST tick / field at
 * which each structure differs ("FIRSTDIFF"), with the differing offsets listed.
 * --mask FILE: byte ranges excluded from the comparison ("ADDR LEN # reason" lines,
 * documented there).
 * usage: crash_compare --resources DIR STREAM (--from POLL | --grid V --grid-poll P)
 *                      [--ticks N] [--player I] [--every N] [--mask FILE] [--rom LIST] [--sched emu|host]
 * --sched emu (default): between two captured polls run as many sim ticks (gcb_step with input
 * + AI, no race flag) as the emulator's tick counter 0x80143FF4 advanced and as many game
 * frames (race_frame_update 0x800FA9B4 through pp_call) as its game-loop counter 0x80142AFC
 * stepped (a 3-field frame is run one poll early, see the loop): the ROM's thread schedule, read from the capture (a mid-race capture leaves the
 * game thread inside its frame, so gcb's own frame-sync phase never starts from it). --sched
 * host: gcb_step(input + race + AI) once per poll (the app's own schedule). Not run in either:
 * the live frame draw (render) - the explosion's draw is checked in the app (docs/078).
 * --rom LIST (with --from only): run those ROM addresses as ROM code in mipsi
 * (tools/gate/walls_rom.c method; code bytes come from the loaded capture itself). */
#include "gcb.h"
#include "pp_rt.h"
#include "mipsi.h"
#include "core.h"
#include <zlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define RAM 0x800000u
typedef struct { u32 poll, state, pad[4], trig; } Hdr;
static gzFile g_f;
static u8 *g_prev, *g_cur;
static int next_frame(Hdr *h)
{
    u32 w[8];
    if (gzread(g_f, w, sizeof w) != (int)sizeof w) return 0;
    if (w[0] != 0x31465243u) { fprintf(stderr, "bad frame magic\n"); return 0; }
    h->poll = w[1]; h->state = w[2]; memcpy(h->pad, w + 3, 16); h->trig = w[7];
    if (gzread(g_f, g_cur, RAM) != (int)RAM) return 0;
    for (u32 i = 0; i < RAM; i++) g_cur[i] ^= g_prev[i];
    memcpy(g_prev, g_cur, RAM);
    return 1;
}
static u32 be32(const u8 *m, u32 a) { a &= 0x7FFFFFu; return (u32)m[a] << 24 | m[a + 1] << 16 | m[a + 2] << 8 | m[a + 3]; }
static f32 bef(const u8 *m, u32 a) { u32 u = be32(m, a); f32 f; memcpy(&f, &u, 4); return f; }
static s16 bes16(const u8 *m, u32 a) { a &= 0x7FFFFFu; return (s16)(m[a] << 8 | m[a + 1]); }
static s8 bes8(const u8 *m, u32 a) { return (s8)m[a & 0x7FFFFFu]; }

/* mupen BUTTONS.Value -> OSContPad button word (sfinput passes BUTTONS through) */
static u16 n64_buttons(u32 v) { return (u16)(((v & 0xFFu) << 8) | ((v >> 8) & 0xFFu)); }

#define NMASK 256
static u32 mask_lo[NMASK], mask_hi[NMASK]; static int nmask;
static int masked(u32 a) { for (int i = 0; i < nmask; i++) if (a >= mask_lo[i] && a < mask_hi[i]) return 1; return 0; }

typedef struct { const char *name; u32 base, stride, size; int n; long first_tick; char first[512]; long fi[8]; } Struct;
static Struct S[] = {
    { "car",  0x8014A250u, 0x808u, 0x808u, 8, -1, "" },
    { "rec",  0x80152818u, 0x3B8u, 0x3B8u, 8, -1, "" },
    { "fx",   0x80154660u, 0x190u, 0x190u, 8, -1, "" },
    { "glob", 0x801174B4u, 4, 4, 1, -1, "" },
    { "mode", 0x8014A110u, 4, 4, 1, -1, "" },
    { "run",  0x801525F0u, 2, 2, 1, -1, "" },
    { "tick", 0x80143FF4u, 4, 4, 1, -1, "" },     /* sim tick counter */
    { "rr",   0x80153F24u, 2, 2, 1, -1, "" },     /* AI round-robin column */
    { "rrc",  0x80153F40u, 2, 2, 1, -1, "" },     /* AI round-robin cursor */
    { "clk",  0x801543CCu, 4, 4, 1, -1, "" },     /* race clock */
};
#define NS (int)(sizeof S / sizeof S[0])

static void line(const char *tag, const u8 *m, int p)
{
    u32 c = 0x8014A250u + (u32)p * 0x808u, r = 0x80152818u + (u32)p * 0x3B8u;
    printf("  %s crash %d w358 %d ed %d 6C4 %d 71C %d t714 %.3f pos %.3f %.3f %.3f v %.3f %.3f %.3f\n", tag,
           bes8(m, c + 0x640), bes8(m, r + 0x358), bes8(m, r + 0xED), bes16(m, c + 0x6C4), bes16(m, c + 0x71C),
           bef(m, c + 0x714), bef(m, c + 0x22C), bef(m, c + 0x230), bef(m, c + 0x234), bef(m, c + 0x220), bef(m, c + 0x224),
           bef(m, c + 0x228));
}

PPRet pp_rom_unported_call(u32 addr, const char *sig, const char *label, int n, const PPArg *args);
#define NROM 16
static u32 rom_addr[NROM]; static char rom_sig[NROM][16], rom_name[NROM][32]; static PPPortInfo rom_info[NROM];
#define R(i) static PPRet rom##i(const PPArg *a) { return pp_rom_unported_call(rom_addr[i], rom_sig[i], rom_name[i], (int)strlen(rom_sig[i]), a); }
R(0)R(1)R(2)R(3)R(4)R(5)R(6)R(7)R(8)R(9)R(10)R(11)R(12)R(13)R(14)R(15)
static PPRet (*rom_fn[NROM])(const PPArg *) = { rom0,rom1,rom2,rom3,rom4,rom5,rom6,rom7,rom8,rom9,rom10,rom11,rom12,rom13,rom14,rom15 };

/* the game thread's per-frame race update (ROM 0x800FA9B4 race_frame_update, the hand port in
 * gamecore/race through the production dispatch), as the race state handler calls it once per
 * game frame. HOST (this tool): the frame sync / frame draw around it are not run here. */
static int sched_host, frames_marker = 1;
static int frame_objects;
static void frame_update(void)
{
    pp_call_v(0x800FA9B4u, "", "race_frame_update", 0);
    if (frame_objects) {   /* --objects: the game loop's next statements (gamecore/boot/boot_spine.c, ROM 0x800FD464) */
        pp_call_v(0x800F733Cu, "", "UpdateActiveObjects", 0);
        pp_call_v(0x800B0868u, "", "PhysicsObjectList_Update", 0);
        if (frame_objects > 1) pp_call_v(0x800B811Cu, "", "Effects_UpdateEmitters", 0);
    }
}

int main(int argc, char **argv)
{
    const char *res = getenv("RUSH_RESOURCES"), *stream = NULL, *maskf = NULL, *roml = NULL;
    long from = -1, ticks = 1000000; int grid = -1, gridpoll = -1, player = 0, every = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--resources") && i + 1 < argc) res = argv[++i];
        else if (!strcmp(argv[i], "--from") && i + 1 < argc) from = atol(argv[++i]);
        else if (!strcmp(argv[i], "--grid") && i + 1 < argc) grid = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--grid-poll") && i + 1 < argc) gridpoll = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ticks") && i + 1 < argc) ticks = atol(argv[++i]);
        else if (!strcmp(argv[i], "--player") && i + 1 < argc) player = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--every") && i + 1 < argc) every = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--mask") && i + 1 < argc) maskf = argv[++i];
        else if (!strcmp(argv[i], "--rom") && i + 1 < argc) roml = argv[++i];
        else if (!strcmp(argv[i], "--objects") && i + 1 < argc) frame_objects = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames_marker = strcmp(argv[++i], "counter") != 0;
        else if (!strcmp(argv[i], "--sched") && i + 1 < argc) sched_host = !strcmp(argv[++i], "host");
        else if (argv[i][0] != '-') stream = argv[i];
        else { fprintf(stderr, "crash_compare: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!res || !stream || (from < 0 && grid < 0)) { fprintf(stderr, "usage: crash_compare --resources DIR STREAM (--from POLL | --grid V --grid-poll P)\n"); return 2; }
    if (maskf) {
        FILE *mf = fopen(maskf, "r"); char l[512];
        while (mf && fgets(l, sizeof l, mf) && nmask < NMASK) {
            char *h = strchr(l, '#'); if (h) *h = 0;
            unsigned a, n; if (sscanf(l, "%x %x", &a, &n) == 2) { mask_lo[nmask] = a; mask_hi[nmask] = a + n; nmask++; }
        }
        if (mf) fclose(mf);
    }
    if (roml) { u8 *buf = calloc(1, MIPSI_MEM_SIZE); gc_rdram = buf; pp_scratch = buf + 0x800000; mipsi_mem = buf; }
    g_prev = calloc(1, RAM); g_cur = malloc(RAM);
    g_f = gzopen(stream, "rb");
    if (!g_f) { perror(stream); return 2; }
    gcb_init();
    gcb_resources_init(res);
    Hdr h; int have = 0;
    if (from >= 0) {
        while ((have = next_frame(&h)) && (long)h.poll < from) {}
        if (!have) { printf("poll %ld not in the stream\n", from); return 1; }
        char tmp[256]; snprintf(tmp, sizeof tmp, "/tmp/crash_compare_%d.bin", (int)getpid());
        FILE *o = fopen(tmp, "wb"); fwrite(g_cur, 1, RAM, o); fclose(o);
        long n = gcb_load_snapshot(tmp); unlink(tmp);
        if (n != (long)RAM) { printf("load failed\n"); return 1; }
        printf("start: captured poll %u (state %08X)\n", h.poll, h.state);
        if (roml) {
            char t2[512]; snprintf(t2, sizeof t2, "%s", roml); int nr = 0;
            for (char *tok = strtok(t2, ","); tok && nr < NROM; tok = strtok(NULL, ","), nr++) {
                char *c = strchr(tok, ':');
                snprintf(rom_sig[nr], sizeof rom_sig[nr], "%s", c ? c + 1 : ""); if (c) *c = 0;
                rom_addr[nr] = (u32)strtoul(tok, NULL, 16);
                snprintf(rom_name[nr], sizeof rom_name[nr], "ROM_%08X", rom_addr[nr]);
                rom_info[nr] = (PPPortInfo){ rom_name[nr], rom_addr[nr], rom_sig[nr], 'i', 32, rom_fn[nr], 'h' };
                pp_hand_add(&rom_info[nr]);
            }
            printf("ROM code for %d functions (bytes of the loaded capture)\n", nr);
        }
    } else {
        GcbStandaloneReq rq; gcb_standalone_venue(grid, 0, &rq);
        GcbStandaloneInfo in;
        if (gcb_standalone_start(res, &rq, &in) != 0) { printf("standalone start failed: %s\n", in.error); return 1; }
        /* the stream starts PRE polls before the trigger: run the standalone start with the
         * recorded pads of the polls before the stream (A from the grid: the capture's
         * program; crash_capture.py SCEN) is not possible from the stream alone, so --grid
         * needs a stream recorded from the grid (PRE large enough) */
        while ((have = next_frame(&h)) && (long)h.poll < gridpoll) {}
        if (!have) { printf("grid poll %d not in the stream (record with PRE >= trigger - grid)\n", gridpoll); return 1; }
        printf("start: standalone venue %d, aligned with captured poll %u\n", grid, h.poll);
    }
    int pc = player;
    long t = 0;
    int flags = GCB_STEP_INPUT | GCB_STEP_RACE | GCB_STEP_AI;
    long nfirst = 0;
    long nsim = 0, nfrm = 0; int owed = 0;
    for (; t < ticks; t++) {
        /* the emulator's own schedule between this poll and the next one: sim ticks = steps of
         * the sim step's tick counter 0x80143FF4 (race_sim_step: +1 per gated tick; a poll
         * without a tick happens about every 31 polls), game frames = frame begins. --sched
         * host instead runs the app's gcb_step (one tick per poll, frames by gcb's own phase). */
        u32 k0 = be32(g_cur, 0x80143FF4u), f0 = be32(g_cur, 0x80142AFCu), r0 = be32(g_cur, 0x80151AE0u), m0 = be32(g_cur, 0x80118E30u);
        Hdr hp = h;
        if (!next_frame(&h)) break;
        for (int p = 0; p < 4; p++) gcb_set_pad(p, n64_buttons(hp.pad[p]), (int8_t)((hp.pad[p] >> 16) & 0xFF), (int8_t)((hp.pad[p] >> 24) & 0xFF));
        if (sched_host) gcb_step(flags);
        else {
            int dt = (int)(be32(g_cur, 0x80143FF4u) - k0);
            /* game frames: steps of the game-loop counter 0x80142AFC. A frame that takes 3 fields
             * shows its race update one poll before the counter steps: at that poll the frame
             * sync's "frame pending" flag 0x80035471 is 1 with the field count since the frame
             * begin 0x80151AE0 at 0 (the snapshot fell inside the frame's work); the frame is
             * run there and the counter step at the next poll is consumed (owed). */
            int df = (int)(be32(g_cur, 0x80142AFCu) - f0);
            if (frames_marker) df = be32(g_cur, 0x80118E30u) != m0;
            else {
                if (df > 0 && owed) { df--; owed = 0; }
                if (df == 0 && g_cur[0x35471] == 1 && be32(g_cur, 0x80151AE0u) == 0) { df = 1; owed = 1; }
            }
            (void)r0;
            if (dt < 0 || dt > 4) dt = 1;    /* (never seen) */
            if (df < 0 || df > 4) df = 0;
            for (int k = 0; k < dt; k++) { gcb_step(GCB_STEP_INPUT | GCB_STEP_AI); nsim++; }
            for (int k = 0; k < df; k++) { frame_update(); nfrm++; }
        }
        const u8 *ours = gc_rdram;
        /* gc_rdram holds big-endian bytes (the mirror) */
        char summary[512]; int sl = 0; long tot = 0;
        for (int s = 0; s < NS; s++) {
            Struct *st = &S[s];
            for (int i = 0; i < st->n; i++) {
                u32 b = st->base + (u32)i * st->stride; long nd = 0; char offs[400]; int ol = 0; offs[0] = 0;
                for (u32 o = 0; o < st->size; o++) {
                    u32 a = b + o;
                    if (masked(a)) continue;
                    if (ours[a & 0x7FFFFFu] != g_cur[a & 0x7FFFFFu]) {
                        nd++;
                        if (ol < 360 && (o == 0 || ours[(a - 1) & 0x7FFFFFu] == g_cur[(a - 1) & 0x7FFFFFu] || masked(a - 1)))
                            ol += snprintf(offs + ol, sizeof offs - (size_t)ol, " +%X", o);
                    }
                }
                if (nd && st->n > 1 && i != pc && !st->fi[i]) {   /* first difference of the other instances */
                    st->fi[i] = t + 1;
                    printf("FIRSTDIFF-OTHER %s %d at tick %ld (poll %u): %ld bytes at%s\n", st->name, i, t + 1, h.poll, nd, offs);
                }
                if (nd) {
                    tot += nd;
                    if (i == pc || st->n == 1) sl += snprintf(summary + sl, sizeof summary - (size_t)sl, " %s%d:%ld", st->name, i, nd);
                    if (st->first_tick < 0 && (i == pc || st->n == 1)) {
                        st->first_tick = t + 1; nfirst++;
                        snprintf(st->first, sizeof st->first, "%s %d at tick %ld (poll %u): %ld bytes at%s", st->name, i, t + 1, h.poll, nd, offs);
                        printf("FIRSTDIFF %s\n", st->first);
                        int shown = 0; u32 lastw = 0xFFFFFFFFu;
                        for (u32 o = 0; o < st->size && shown < 8; o++) {
                            u32 a = b + o;
                            if (masked(a) || ours[a & 0x7FFFFFu] == g_cur[a & 0x7FFFFFu] || ((a & ~3u) == lastw)) continue;
                            lastw = a & ~3u;
                            printf("    +%03X ours %08X emu %08X (%g / %g)\n", lastw - b, be32(ours, lastw), be32(g_cur, lastw), bef(ours, lastw), bef(g_cur, lastw));
                            shown++;
                        }
                    }
                }
            }
        }
        if ((t + 1) % every == 0 || h.trig) {
            printf("tick %ld poll %u%s diff%s (total %ld)\n", t + 1, h.poll, h.trig ? " TRIGGER" : "", sl ? summary : " none", tot);
            line("ours", ours, pc);
            line("emu ", g_cur, pc);
        }
    }
    printf("polls %ld, sim ticks %ld, game frames %ld, faults %ld (%s); frame sync calls %ld blocks %ld not-taken %ld early %ld phase %d\n", t, nsim, nfrm, gcb_fault_count(), gcb_last_fault(),
           gcb_framesync_calls(), gcb_framesync_blocks(), gcb_framesync_notaken(), gcb_framesync_early(), gcb_framesync_phase());
    for (int s = 0; s < NS; s++)
        printf("SUMMARY %-4s %s\n", S[s].name, S[s].first_tick < 0 ? "identical (player / single) through the stream" : S[s].first);
    fflush(stdout);
    _exit(0);
}

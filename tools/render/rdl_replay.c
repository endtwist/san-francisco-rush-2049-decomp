/* tools/render/rdl_replay.c — object identity at emission time from the
 * decompiled scene draw driver.
 *
 *   rdl_replay DUMP [--json OUT.json] [--objmap OUT.tsv] [-q]
 *
 * The scene is drawn by Input_ProcessGameplayPad (0x800A04C4, which builds the
 * frame) calling, per viewport i < *(u8*)0x80146204,
 *     render_view(i, 0x80150B70 + i*152)          (wave2/loop, PASS)
 * which builds the view's camera/matrices, runs the scenery mask 0x8009EBC0 and
 * walks the scene tree through 0x8009DD88 (scene walker) -> 0x8009C8F0
 * (scene_node_model_draw: distance cull, LOD select incl. child nodes, DL
 * emission). All three are oracle-validated C ports (game/runtime, game/render,
 * game/tests/oracle_loop); this tool links the PRODUCTION ported library
 * (unported callee = loud stub, never ROM code).
 *
 * On a private copy of the dump's RDRAM it re-runs that per-view loop into a
 * scratch display list (gfx pointer 0x801497C8 moved to the pp scratch area,
 * so nothing in RDRAM the walker reads is overwritten by its own output), and
 * records every G_DL the driver emitted into a model level stream. Each
 * emitted stream is attributed to the model record whose level table holds it
 * (record +0x20 + 16*level; record +0 = OBJS name).
 *
 * Validation: the emitted stream sequence is compared with the object-call
 * sequence the frame's display list actually contains (game/render
 * interpreter, every G_DL into an identified stream, in execution order), for
 * each gfx task in the dump. A match means the decompiled driver, run on the
 * frame's state, emitted exactly the frame's objects at exactly the frame's
 * LOD levels, child nodes (wheels, SHEEN layers) included.
 *
 * --objmap writes the emission map (stream record level name), the
 * RdlObjMapEntry list a production build hands the renderer
 * (RdlParams.objmap, source RDL_OBJSRC_EMIT).
 */
#include "rdl.h"
#include "pp_rt.h"
#include "../../game/core/test/rdram_mirror.h"   /* the memory image of the test and export tools (gc_r* / gc_w*, dumps, fixtures) */
#if __has_include("pp_mem.h")
#include "pp_mem.h"   /* the address accessors (a tree before game/runtime/pp_mem.h has them in pp_rt.h) */
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <zlib.h>

PPRet pp_thunk_render_view(const PPArg *a);   /* game/render/render_view.c: render_view(view, eye) with the eye (a View) given as its N64 address */
extern jmp_buf *pp_fault_jmp;
extern char pp_fault_msg[200];
extern long pp_shim_unported_calls;          /* game/runtime/shims: loud-stub fall-throughs */
extern long pp_shim_calls;                   /* libultra/libc host shims (gu*, memcpy) */

/* 0x8009EBC0 (per-road-stretch scenery mask) has no generated port; its hand
 * port is game/track trk_scenery_cull, reached through the render lane's
 * host-view wrapper (rdl_hostcull.c) so the widescreen force_all decision is
 * applied at the ROM call site. Installed as a hand-port dispatch target
 * (pp_hand_table: hand ports are primary). */
static long g_cull_calls;
static PPRet hand_scenery_cull(const PPArg *a)
{
    float eye[3];
    for (int i = 0; i < 3; i++) eye[i] = pp_ld_f32(a[1].v.i + 4u * (u32)i);
    g_cull_calls++;
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)rdl_host_scenery_cull_rom((int)a[0].v.i, eye, (int)a[2].v.i);
    return r;
}
static const PPPortInfo k_hand_cull = { "trk_scenery_cull", 0x8009EBC0u, "iii", 'v', 0, hand_scenery_cull, 'h' };
static const PPPortInfo *const k_hand_tab[] = { &k_hand_cull, NULL };

#define GFXP      0x801497C8u   /* Gfx ** : the frame's display-list cursor   */
#define NVIEWS    0x80146204u   /* u8     : viewports drawn this frame         */
#define CAMS      0x80150B70u   /* 152-byte per-view camera blocks            */
#define SCRATCH_DL 0x80800000u  /* pp scratch region (outside the 8 MB image) */
#define SCRATCH_END 0x80830000u /* shadow stack lives above (top 0x8083FF00)  */

static uint32_t be32(const uint8_t *r, uint32_t a)
{
    a &= 0x7FFFFFu;
    return ((uint32_t)r[a] << 24) | ((uint32_t)r[a + 1] << 16) | ((uint32_t)r[a + 2] << 8) | r[a + 3];
}

static uint8_t *load_dump(const char *path)
{
    gzFile f = gzopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    uint8_t *d = calloc(1, 0x800000);
    int n = gzread(f, d, 0x800000);
    gzclose(f);
    if (n < 0x400000) { fprintf(stderr, "%s: short dump\n", path); free(d); return NULL; }
    uint32_t be = ((uint32_t)d[0] << 24) | (d[1] << 16) | (d[2] << 8) | d[3];
    uint32_t le = ((uint32_t)d[3] << 24) | (d[2] << 16) | (d[1] << 8) | d[0];
    if ((be & 0xFFFFFF00u) != 0x3C1A8000u) {
        if ((le & 0xFFFFFF00u) != 0x3C1A8000u) { fprintf(stderr, "%s: byte order?\n", path); free(d); return NULL; }
        for (size_t i = 0; i + 4 <= 0x800000; i += 4) {
            uint8_t a = d[i], b = d[i + 1];
            d[i] = d[i + 3]; d[i + 1] = d[i + 2]; d[i + 2] = b; d[i + 3] = a;
        }
    }
    return d;
}

/* stream -> (record, level) over every model record reachable from the scene
 * nodes: the inverse of the level tables the emitter reads. Ambiguous streams
 * (one stream in two records' tables) are flagged. */
typedef struct { uint32_t stream, record; int lod; int ambiguous; } Inv;
static Inv g_inv[16384];
static int g_ninv;

static void build_inverse(const uint8_t *r)
{
    /* same walk as rdl_driver_track_objmap, without its first-record-wins
     * dedup, so a stream shared by two records is detected */
    g_ninv = 0;
    for (uint32_t i = 0; i < 2048; i++) {
        uint32_t node = 0x8012E700u + i * 0x44u;
        int zero = 1;
        for (uint32_t k = 0; k < 0x44; k += 4) if (be32(r, node + k)) { zero = 0; break; }
        if (zero) break;
        uint16_t id = (uint16_t)(be32(r, node + 0x14) >> 16);
        uint32_t tab = be32(r, 0x801161F4u + (uint32_t)(id >> 10) * 8);
        if ((tab >> 24) != 0x80) continue;
        uint32_t model = tab + (uint32_t)(id & 0x3FF) * 0x58;
        int16_t nl = (int16_t)(be32(r, model + 0x14) & 0xFFFF);
        if (nl <= 0 || nl > 8) continue;
        for (int lv = 0; lv < nl; lv++) {
            uint32_t dl = be32(r, model + 0x20 + 16u * (uint32_t)lv);
            if ((dl >> 24) != 0x80) continue;
            int found = 0;
            for (int k = 0; k < g_ninv; k++)
                if (g_inv[k].stream == dl) {
                    found = 1;
                    if (g_inv[k].record != model) g_inv[k].ambiguous = 1;
                    break;
                }
            if (!found && g_ninv < 16384) g_inv[g_ninv++] = (Inv){ dl, model, lv, 0 };
        }
    }
}
static const Inv *inv_find(uint32_t s)
{
    for (int k = 0; k < g_ninv; k++) if (g_inv[k].stream == s) return &g_inv[k];
    return NULL;
}

static void rec_name(const uint8_t *r, uint32_t rec, char out[17])
{
    int i = 0;
    for (; i < 16; i++) {
        uint8_t c = r[(rec & 0x7FFFFFu) + i];
        if (!c) break;
        out[i] = (c >= 0x20 && c < 0x7F) ? (char)c : '?';
    }
    out[i] = 0;
}

typedef struct { uint32_t stream; int view; } Emit;

int main(int argc, char **argv)
{
    const char *dump = NULL, *json = NULL, *objmap = NULL;
    int quiet = 0, hostcull = 1;
    float aspect = 4.0f / 3.0f;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--json") && i + 1 < argc) json = argv[++i];
        else if (!strcmp(argv[i], "--no-hostcull")) hostcull = 0;
        else if (!strcmp(argv[i], "--aspect") && i + 1 < argc) {
            float w = 4, h = 3;
            if (sscanf(argv[++i], "%f:%f", &w, &h) == 2 && w > 0 && h > 0) aspect = w / h;
        }
        else if (!strcmp(argv[i], "--objmap") && i + 1 < argc) objmap = argv[++i];
        else if (!strcmp(argv[i], "-q")) quiet = 1;
        else dump = argv[i];
    }
    if (!dump) { fprintf(stderr, "usage: rdl_replay DUMP [--json OUT] [--objmap OUT.tsv] [-q]\n"); return 2; }
    uint8_t *orig = load_dump(dump);
    if (!orig) return 1;

    /* ---- 1. replay the decompiled scene-draw loop on a private copy ---- */
    pp_rt_init();
    gc_rdram_init();
    memcpy(gc_rdram, orig, 0x800000);
    if (hostcull) pp_hand_table = k_hand_tab;
    RdlHostView hv = { aspect, 1 };
    rdl_set_host_view(&hv);
    build_inverse(orig);
    int nviews = orig[NVIEWS & 0x7FFFFF];
    static Emit em[8192];
    int nem = 0, fault = 0;
    long stub0 = pp_shim_unported_calls, shim0 = pp_shim_calls;
    pp_st_u32(GFXP, SCRATCH_DL);
    uint32_t vstart[8] = { 0 }, vend[8] = { 0 };
    jmp_buf jb;
    pp_fault_jmp = &jb;
    if (setjmp(jb) == 0) {
        for (int v = 0; v < nviews && v < 8; v++) {
            vstart[v] = pp_ld_u32(GFXP);
            PPArg rv_args[2];
            rv_args[0] = pp_ai((u32)v); rv_args[1] = pp_ai(CAMS + (u32)v * 152u);
            pp_thunk_render_view(rv_args);
            vend[v] = pp_ld_u32(GFXP);
        }
    } else fault = 1;
    pp_fault_jmp = NULL;
    uint32_t gend = pp_ld_u32(GFXP);
    if (gend > SCRATCH_END) { fprintf(stderr, "replay DL overflowed the scratch area\n"); fault = 1; }
    /* every G_DL the driver emitted, in order (filtered per task below) */
    static Emit raw[16384];
    int nraw = 0;
    for (int v = 0; v < nviews && v < 8 && !fault; v++)
        for (uint32_t a = vstart[v]; a + 8 <= vend[v]; a += 8) {
            uint32_t w0 = pp_ld_u32(a), w1 = pp_ld_u32(a + 4);
            if ((w0 >> 24) == 0xDE && nraw < 16384) raw[nraw++] = (Emit){ w1, v };
        }
    long stubs = pp_shim_unported_calls - stub0, shims = pp_shim_calls - shim0;

    /* ---- 2. the frame's own object calls, per gfx task ----
     * Frame side: every G_DL into an identified object stream, identity from
     * the node tables AND the independent OBHD scan (build_objects 3), with
     * no_culldl (the G_DL list as the CPU emitted it; G_CULLDL is the RSP's
     * per-object bounding test, after emission). Replay side: the emitted
     * G_DLs whose target is a model level stream (node tables) or one of the
     * frame's identified streams. Streams the node tables do not hold but the
     * driver emitted are counted as emitted_unattributed. */
    uint32_t tasks[4] = { 0 };
    RdlMemory *omem = rdl_mem_from_image(orig, 0x800000);
    int nt = rdl_find_gfx_tasks(omem, tasks);
    int best_task = -1, best_match = -1, best_nem = 0, best_unattr = 0;
    int task_ncalls[4] = { 0 }, task_same[4] = { 0 };
    static RdlObjMapEntry map[16384];
    uint32_t nmap = rdl_driver_track_objmap(omem, map, 16384);
    for (int t = 0; t < nt && t < 4; t++) {
        uint32_t dp, ds, uc, ud;
        rdl_task_dl(omem, tasks[t], &dp, &ds, &uc, &ud);
        RdlParams p = { omem, dp, 3, 0, 0, NULL, 1, 0, map, nmap, 0, 0, 0, 0 };
        RdlFrame fr;
        if (rdl_run_frame(&p, &fr) < 0) continue;
        int tn = 0, unattr = 0;
        for (int i = 0; i < nraw; i++) {
            int ok = inv_find(raw[i].stream) != NULL;
            if (!ok)
                for (uint32_t c = 0; c < fr.ncalls; c++) if (fr.calls[c].stream == raw[i].stream) { ok = 1; unattr++; break; }
            if (ok && tn < 8192) em[tn++] = raw[i];
        }
        int n = (int)fr.ncalls, k = 0;
        while (k < n && k < tn && fr.calls[k].stream == em[k].stream) k++;
        task_ncalls[t] = n;
        task_same[t] = (k == n && k == tn);
        if (!quiet && !task_same[t] && k < n && k < tn) {
            char a[17], b[17];
            const Inv *ia = inv_find(fr.calls[k].stream), *ib = inv_find(em[k].stream);
            rec_name(orig, ia ? ia->record : 0, a);
            rec_name(orig, ib ? ib->record : 0, b);
            fprintf(stderr, "task %d (%08X) first difference at call %d of %d/%d: frame %08X %s L%d, replay %08X %s L%d\n", t, tasks[t], k,
                    n, tn, fr.calls[k].stream, a, ia ? ia->lod : -1, em[k].stream, b, ib ? ib->lod : -1);
        }
        if (k > best_match || (k == best_match && task_same[t])) { best_match = k; best_task = t; best_nem = tn; best_unattr = unattr; }
        rdl_frame_free(&fr);
    }
    /* em[] = the best task's filtered list */
    if (best_task >= 0) {
        int tn = 0;
        for (int i = 0; i < nraw; i++) {
            int ok = inv_find(raw[i].stream) != NULL;
            if (ok && tn < 8192) em[tn++] = raw[i];
        }
        nem = tn;
    }
    (void)best_nem;

    /* ---- 3. production path: emitted bytes -> rdl_emit_objmap -> RdlParams.objmap ----
     * The interpreter runs the matched task's real display list (G_CULLDL
     * honoured) with ONLY the emission map: every object call must be
     * identified, with emission provenance. */
    static RdlObjMapEntry emap[8192];
    uint32_t nemap = 0, amb = 0;
    int id_calls = 0, id_emit = 0, id_nocull = 0, id_nocull_emit = 0;
    if (!fault && gend > SCRATCH_DL) {
        uint32_t len = gend - SCRATCH_DL;
        nemap = rdl_emit_objmap(omem, pp_p(SCRATCH_DL, len), len, emap, 8192, &amb);
    }
    if (best_task >= 0) {
        for (int pass = 0; pass < 2; pass++) {
            uint32_t dp, ds, uc, ud;
            rdl_task_dl(omem, tasks[best_task], &dp, &ds, &uc, &ud);
            RdlParams p = { omem, dp, 1, 0, 0, NULL, pass, 0, emap, nemap, 1, 0, 0, 0 };
            RdlFrame fr;
            if (rdl_run_frame(&p, &fr) < 0) continue;
            int e = 0;
            for (uint32_t c = 0; c < fr.ncalls; c++) if (fr.objects[fr.calls[c].object_idx].source == RDL_OBJSRC_EMIT) e++;
            if (pass == 0) { id_calls = (int)fr.ncalls; id_emit = e; } else { id_nocull = (int)fr.ncalls; id_nocull_emit = e; }
            rdl_frame_free(&fr);
        }
    }
    int ambiguous = (int)amb;
    int match = best_task >= 0 && task_same[best_task];
    printf("%s: replay of the decompiled scene driver (%d view%s, aspect %.3f, scenery mask %s %ld calls): %d emitted object calls, "
           "%ld host-shim calls, %ld stubbed callees%s; frame task %d: %d calls, %s (first %d identical), ambiguous streams %d, "
           "emitted streams outside the node tables %d\n",
           dump, nviews, nviews == 1 ? "" : "s", aspect, hostcull ? "hand port" : "STUB (dump mask)", g_cull_calls, nem,
           shims, stubs, fault ? ", FAULT" : "",
           best_task, best_task >= 0 ? task_ncalls[best_task] : 0, match ? "IDENTICAL" : "DIFFERENT",
           best_match, ambiguous, best_unattr);
    printf("  emission identity (rdl_emit_objmap, %u streams): frame task %d %d/%d object calls identified at emission "
           "(%d/%d before G_CULLDL)\n", nemap, best_task, id_emit, id_calls, id_nocull_emit, id_nocull);
    if (fault) fprintf(stderr, "fault: %s\n", pp_fault_msg);

    if (json) {
        FILE *f = fopen(json, "w");
        if (f) {
            fprintf(f, "{\"dump\": \"%s\", \"views\": %d, \"aspect\": %.4f, \"hostcull\": %d, \"emitted\": %d, \"stubbed_callees\": %ld, \"fault\": %d,\n",
                    dump, nviews, aspect, hostcull, nem, stubs, fault);
            fprintf(f, " \"task\": %d, \"frame_calls\": %d, \"identical_prefix\": %d, \"identical\": %s, \"ambiguous\": %d, \"emitted_unattributed\": %d, \"task_addr\": \"%08X\",\n"
                    " \"emit_map_streams\": %u, \"emit_identified\": %d, \"emit_frame_calls\": %d, \"emit_identified_nocull\": %d, \"emit_frame_calls_nocull\": %d,\n",
                    best_task, best_task >= 0 ? task_ncalls[best_task] : 0, best_match, match ? "true" : "false", ambiguous, best_unattr,
                    best_task >= 0 ? tasks[best_task] : 0, nemap, id_emit, id_calls, id_nocull_emit, id_nocull);
            fprintf(f, " \"calls\": [");
            for (int i = 0; i < nem; i++) {
                const Inv *x = inv_find(em[i].stream);
                char nm[17];
                rec_name(orig, x->record, nm);
                fprintf(f, "%s\n  [%d, \"%08X\", \"%08X\", %d, \"%s\"]", i ? "," : "", em[i].view, em[i].stream, x->record, x->lod, nm);
            }
            fprintf(f, "]}\n");
            fclose(f);
        }
    }
    if (objmap) {
        FILE *f = fopen(objmap, "w");
        if (f) {
            for (uint32_t i = 0; i < nemap; i++) {
                char nm[17];
                rec_name(orig, emap[i].record, nm);
                fprintf(f, "%08X\t%08X\t%d\t%s\n", emap[i].stream, emap[i].record, emap[i].lod, nm);
            }
            fclose(f);
        }
    }
    free(orig);
    rdl_mem_free(omem);
    return (match && !fault && !stubs && id_emit == id_calls && id_nocull_emit == id_nocull) ? 0 : 1;
}

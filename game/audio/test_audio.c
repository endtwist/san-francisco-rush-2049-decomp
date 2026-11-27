/*
 * test_audio — validation harness for the MusyX audio port.
 *
 * usage: test_audio <fixtures dir> [ROM path]
 * Checks the LZ decompressor, the sound-effect chain (ADPCM decode and RSP
 * task), the emulator-captured AI output and, when a ROM is given, the
 * sample and sequencer data read from it. Fixture checks always run; ROM
 * checks run only when the ROM opens (otherwise they print SKIP). Exit 0
 * only if every executed check passes.
 *
 * ROM: none (C helper)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "musyx_adpcm.h"
#include "musyx_data.h"
#include "musyx_rsp.h"
#define MUSYX_AI_BUF_FIRST     0x801A6D20u   /* the first of the AI buffers in the recorded sessions (test check of the output words) */
#include "rush_lz.h"

static int g_fail, g_pass;
#define CHECK(cond, ...) do { if (cond) { g_pass++; } else { g_fail++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static u8* slurp(const char* dir, const char* name, u32* len)
{
    char p[1024];
    FILE* f;
    long n;
    u8* b;
    if (dir) snprintf(p, sizeof p, "%s/%s", dir, name); else snprintf(p, sizeof p, "%s", name);
    f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)n + 1);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return NULL; }
    fclose(f);
    *len = (u32)n;
    return b;
}

static u32 be32(const u8* p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

/* ---------------- fixtures: LZ ---------------- */
static void test_lz(const char* fx)
{
    u32 nl, nr;
    u8 *lz, *ref, *out;
    s32 got;
    u32 i, ndiff, first = 0;

    /* pool: byte-exact */
    lz = slurp(fx, "pool.lz", &nl); ref = slurp(fx, "pool_rdram.bin", &nr);
    CHECK(lz && ref, "pool fixtures missing");
    if (!lz || !ref) return;
    out = malloc(nr + 64);
    got = rush_lz_decompress(lz, nl, out, nr + 64);
    CHECK(got == (s32)nr, "pool size %d != %u", got, nr);
    CHECK(got == (s32)nr && memcmp(out, ref, nr) == 0, "pool bytes differ from RDRAM");
    free(lz); free(ref); free(out);

    /* proj: identical except byte 9 of every SFX entry (ROM 0x00, the
     * driver writes 0x1F at load): exactly one byte per SFX, 119 SFX */
    lz = slurp(fx, "proj.lz", &nl); ref = slurp(fx, "proj_rdram.bin", &nr);
    CHECK(lz && ref, "proj fixtures missing");
    if (!lz || !ref) return;
    out = malloc(nr + 64);
    got = rush_lz_decompress(lz, nl, out, nr + 64);
    CHECK(got == (s32)nr, "proj size %d != %u", got, nr);
    if (got == (s32)nr) {
        MusyxGroup groups[32];
        MusyxSfx sfx[400];
        u8* mask = calloc(nr, 1);
        int ng = musyx_proj_groups(out, nr, groups, 32), g, nsfx = 0, nsongs = 0;
        CHECK(ng == 16, "proj groups %d != 16", ng);
        for (g = 0; g < ng && g < 32; g++) {
            int k, m = musyx_proj_sfx(out, nr, &groups[g], sfx, 400);
            CHECK(m >= 0, "group %d sfx table", g);
            if (groups[g].type == MUSYX_GROUP_SONG) nsongs++;
            for (k = 0; k < m && k < 400; k++) mask[sfx[k].entry_offset + 9] = 1;
            nsfx += m > 0 ? m : 0;
        }
        CHECK(nsongs == 12 && nsfx == 119, "proj: %d song groups, %d sfx", nsongs, nsfx);
        ndiff = 0;
        for (i = 0; i < nr; i++) {
            if (mask[i]) {
                CHECK(out[i] == 0 && ref[i] == 0x1F, "proj sfx byte9 at %#x rom %02x ram %02x", i, out[i], ref[i]);
            } else if (out[i] != ref[i]) {
                ndiff++;
            }
        }
        CHECK(ndiff == 0, "proj: %u unexpected differences", ndiff);
        printf("  proj: 16 groups (12 song, 4 sfx / 119 SFX); matches RDRAM except the 119 driver-set SFX bytes\n");
        (void)first;
        free(mask);
    }
    free(lz); free(ref); free(out);

    /* sdir: identical except +2..3 (driver refcount) and +8..B (driver
     * writes 0xB0000000 | ROM address of the sample = constant + offset) */
    lz = slurp(fx, "sdir.lz", &nl); ref = slurp(fx, "sdir_rdram.bin", &nr);
    CHECK(lz && ref, "sdir fixtures missing");
    if (!lz || !ref) return;
    out = malloc(nr + 64);
    got = rush_lz_decompress(lz, nl, out, nr + 64);
    CHECK(got == (s32)nr, "sdir size %d != %u", got, nr);
    if (got == (s32)nr) {
        u32 o, base = 0;
        int bad = 0, n = 0;
        for (o = 0; o + MUSYX_SDIR_ENTRY_BYTES <= nr; o += MUSYX_SDIR_ENTRY_BYTES) {
            u32 k, patched_addr = be32(ref + o + 8), romaddr = patched_addr - be32(out + o + 4);
            if (out[o] == 0xFF && out[o + 1] == 0xFF) break;
            for (k = 0; k < MUSYX_SDIR_ENTRY_BYTES; k++) {
                int patched = k == 2 || k == 3 || (k >= 8 && k < 12);
                if (!patched && out[o + k] != ref[o + k]) bad++;
                if (patched && out[o + k] != 0) bad++;     /* ROM has 0 there */
            }
            /* samples the driver has not touched keep 0 there */
            if (patched_addr) {
                if (!base) base = romaddr;
                if (romaddr != base) bad++;
            }
            n++;
        }
        CHECK(bad == 0, "sdir: %d unexpected differences", bad);
        CHECK(n == 195, "sdir entries %d != 195", n);
        CHECK(base == 0xB0039B40u, "sdir samp base %#x (expected KSEG1|ROM file 9 = 0xB0039B40)", base);
        printf("  sdir: 195 entries, driver-patched sample address = 0x%08X + offset\n", base);
    }
    free(lz); free(ref); free(out);
}


/* SFX chain: the menu-cursor SFX captured from the emulator (sample 260,
 * native pitch) must be reachable as proj SFX -> pool macro -> StartSample */
static void test_sfx_chain(const char* fx)
{
    u32 npl, npr, npoolraw, nprojraw;
    u8* plz = slurp(fx, "pool.lz", &npl);
    u8* prz = slurp(fx, "proj.lz", &npr);
    u8 *pool, *proj;
    MusyxGroup groups[32];
    MusyxSfx sfx[400];
    int ng, g, found = 0, macros_ok = 0, total = 0;
    if (!plz || !prz) { CHECK(0, "sfx chain fixtures"); return; }
    pool = malloc(0x10000); proj = malloc(0x10000);
    npoolraw = (u32)rush_lz_decompress(plz, npl, pool, 0x10000);
    nprojraw = (u32)rush_lz_decompress(prz, npr, proj, 0x10000);
    ng = musyx_proj_groups(proj, nprojraw, groups, 32);
    for (g = 0; g < ng; g++) {
        int k, m = musyx_proj_sfx(proj, nprojraw, &groups[g], sfx, 400);
        for (k = 0; k < m; k++) {
            const u8* cmds;
            int nc = musyx_pool_macro(pool, npoolraw, sfx[k].object, &cmds);
            int smp = nc > 0 ? musyx_macro_start_sample(cmds, nc) : -1;
            total++;
            if (smp >= 0) macros_ok++;
            if (smp == 260) {
                found++;
                printf("  sfx chain: SFX %u (group %u) -> macro %u -> sample 260, key %u (sample base key 60)\n",
                       sfx[k].id, groups[g].id, sfx[k].object, sfx[k].key);
                CHECK(sfx[k].key == 60, "cursor SFX key %u", sfx[k].key);
            }
        }
    }
    CHECK(total == 119 && macros_ok == 119, "sfx: %d/%d resolve to a sample", macros_ok, total);
    CHECK(found == 1, "sample 260 reached by %d SFX", found);
    free(plz); free(prz); free(pool); free(proj);
}

/* ---------------- fixtures: ADPCM ---------------- */
static s16* decode_s260(const char* fx, u32* n_out)
{
    u32 nb, nr;
    u8* body = slurp(fx, "s260_body.bin", &nb);
    u8* ref = slurp(fx, "s260_ref.s16", &nr);
    s16* pcm;
    u32 n, i, bad = 0;
    CHECK(body && ref, "s260 fixtures missing");
    if (!body || !ref) return NULL;
    n = nr / 2;
    pcm = malloc(n * sizeof(s16));
    CHECK(musyx_decode_sample(body, nb, n, pcm) == 0, "s260 decode failed");
    for (i = 0; i < n; i++) {
        s16 r = (s16)(ref[2 * i] | (ref[2 * i + 1] << 8));
        if (r != pcm[i]) bad++;
    }
    CHECK(bad == 0, "s260: %u of %u samples differ from the reference decoder", bad, n);
    printf("  adpcm: sample 260, %u samples, bit-exact vs reference decoder\n", n);
    free(body); free(ref);
    *n_out = n;
    return pcm;
}

/* end-to-end: the emulator's AI output (menu cursor SFX isolated by diffing
 * two deterministic runs) vs ROM-decoded sample 260 passed through the RSP
 * resampler's phase-0 4-tap kernel (RESAMPLE_LUT[0..3] of the MusyX ucode,
 * as transcribed in mupen64plus-rsp-hle; used here only as a reference).
 * LIMIT: the capture ran with RspPlugin = mupen64plus-rsp-hle, whose MusyX
 * ADPCM decoder is the very reference this decoder was matched against, so
 * this check is NOT an independent (LLE/hardware) test of the ADPCM decode.
 * What it does establish: the real game CPU code chose sample 260 at native
 * pitch for the menu-cursor SFX (identity), consistent with SFX 43 -> 260. */
static void test_emu_capture(const char* fx, const s16* pcm, u32 n)
{
    static const double lut0[4] = { 0x0c39 / 32768.0, 0x66ad / 32768.0, 0x0d46 / 32768.0, -0x21 / 32768.0 };
    u32 nd, i;
    u8* raw = slurp(fx, "emu_blip_diffL.s16", &nd);
    double best = 0;
    int lag, best_lag = 0;
    CHECK(raw != NULL, "emu capture fixture missing");
    if (!raw || !pcm) return;
    nd /= 2;
    for (lag = -8; lag <= 8; lag++) {
        double sxy = 0, sxx = 0, syy = 0;
        for (i = 0; i < nd; i++) {
            double y = (s16)(raw[2 * i] | (raw[2 * i + 1] << 8)), x = 0;
            int j;
            for (j = 0; j < 4; j++) {
                long k = (long)i + lag + j;
                if (k >= 0 && (u32)k < n) x += lut0[j] * pcm[k];
            }
            sxy += x * y; sxx += x * x; syy += y * y;
        }
        if (sxx > 0 && syy > 0 && sxy / sqrt(sxx * syy) > best) { best = sxy / sqrt(sxx * syy); best_lag = lag; }
    }
    printf("  emu capture (HLE RSP; sample identity, not a decode check): corr(sample 260, AI output) = %.4f (lag %d, %u frames)\n",
           best, best_lag, nd);
    CHECK(best >= 0.99, "emulator correlation %.4f < 0.99", best);
    free(raw);
}


/* RSP task interface (race dump): structure-only checks without the ROM;
 * with ROM data (samp/info non-NULL) every active voice's codebook must be a
 * ROM sample's codebook and its cat0 bytes a slice of that sample. */
#define RSP_CB_BASE 0x801AE2A0u
static u32 be16t(const u8* p) { return (u32)((p[0] << 8) | p[1]); }
static void test_rsp_task(const char* fx, const u8* samp, u32 samp_len, const MusyxSampleInfo* info, int ninfo)
{
    u32 nt, nc, k, v;
    u8* t = slurp(fx, "rsp_task.bin", &nt);
    u8* cat = slurp(fx, "rsp_cat0.bin", &nc);
    const u8 *task, *sfd, *cb;
    int active = 0, outs = 0, bad = 0, resolved = 0, sliced = 0;
    u32 co = 0;
    CHECK(t && cat && nt == 0x40 + 2 * MUSYX_SFD_BYTES + 0x6000, "rsp fixtures");
    if (!t || !cat) return;
    task = t; sfd = t + 0x40; cb = sfd + 2 * MUSYX_SFD_BYTES;
    CHECK(be32(task) == 2 && be32(task + 0x10) == 0x8002A050u && be32(task + 0x30) == 0x801A9260u &&
          be32(task + 0x34) == 2, "OSTask: type/ucode/data_ptr/data_size");
    for (k = 0; k < 2; k++) {
        const u8* s = sfd + k * MUSYX_SFD_BYTES;
        CHECK(be32(s + 8) == 0x801ACF20u, "SFD %u state ptr", k);
        for (v = 0; v < MUSYX_SFD_VOICES; v++) {
            const u8* vp = s + offsetof(MusyxSfd, voice) + v * MUSYX_VOICE_BYTES;
            u32 out = be32(vp + offsetof(MusyxVoice, out_ptr));
            u32 tbl = be32(vp + offsetof(MusyxVoice, adpcm_table));
            u32 size1 = be16t(vp + offsetof(MusyxVoice, catsrc) + 8);
            if (out) {
                outs++;
                if (out < MUSYX_AI_BUF_FIRST || (out - MUSYX_AI_BUF_FIRST) % MUSYX_AI_BUF_BYTES ||
                    (out - MUSYX_AI_BUF_FIRST) / MUSYX_AI_BUF_BYTES >= MUSYX_AI_BUF_COUNT) bad++;
            }
            if (!size1) continue;
            active++;
            if (tbl < RSP_CB_BASE || tbl + 0x100 > RSP_CB_BASE + 0x6000) { bad++; continue; }
            if (vp[offsetof(MusyxVoice, adpcm_frames)] == 0) bad++;   /* Rush voices are ADPCM */
            if (samp && info) {
                const u8* book = cb + (tbl - RSP_CB_BASE);
                int i;
                for (i = 0; i < ninfo; i++) {
                    if (info[i].offset + 0x100 <= samp_len && memcmp(samp + info[i].offset, book, 0x100) == 0) break;
                }
                if (i < ninfo) {
                    u32 pl = be32(cat + co), sl = be16t(cat + co + 4);
                    const u8* bytes = cat + co + 6;
                    u32 body = 0x100 + (info[i].num_samples + 63) / 64 * 40 + 0x100, o;
                    resolved++;
                    (void)pl;
                    for (o = info[i].offset; o + sl <= info[i].offset + body && o + sl <= samp_len; o++)
                        if (memcmp(samp + o, bytes, sl) == 0) { sliced++; break; }
                }
            }
            co += 6 + be16t(cat + co + 4);
        }
    }
    CHECK(bad == 0, "rsp: %d bad voice fields", bad);
    CHECK(active == 36 && outs > 0, "rsp: %d active voices, %d out ptrs", active, outs);
    if (samp) {
        CHECK(resolved == active && sliced == active, "rsp: %d/%d codebooks resolved, %d/%d sample slices", resolved, active, sliced, active);
        printf("  rsp task: %d active voices; %d codebooks = ROM sample codebooks; %d cat0 buffers = ROM sample bytes; out -> AI buffers\n",
               active, resolved, sliced);
    } else {
        printf("  rsp task: %d active voices, structure ok (ROM-side resolution skipped)\n", active);
    }
    free(t); free(cat);
}

/* ---------------- ROM checks ---------------- */
#define MAIN_ROM 0xB0CB10u
#define MAIN_VRAM 0x80086A50u
#define MAIN_SIZE 647072u
#define NUM_FILES 183

static void test_rom(const char* fx, const char* rompath)
{
    u32 romlen, i;
    u8* rom = slurp(NULL, rompath, &romlen);
    u8* main_seg;
    z_stream zs;
    u32 off[NUM_FILES + 1], typ[NUM_FILES], size[NUM_FILES];
    int lz_ok = 0, lz_files = 0;
    if (!rom || romlen != 0xC00000) {
        printf("SKIP: ROM not available (%s) — ROM-wide checks skipped\n", rompath);
        test_rsp_task(fx, NULL, 0, NULL, 0);
        free(rom);
        return;
    }
    /* main code segment: raw DEFLATE (inflate_rom 0x80006814's format) */
    main_seg = malloc(MAIN_SIZE);
    memset(&zs, 0, sizeof zs);
    inflateInit2(&zs, -15);
    zs.next_in = rom + MAIN_ROM; zs.avail_in = romlen - MAIN_ROM;
    zs.next_out = main_seg; zs.avail_out = MAIN_SIZE;
    CHECK(inflate(&zs, Z_FINISH) == Z_STREAM_END && zs.total_out == MAIN_SIZE, "main segment inflate");
    inflateEnd(&zs);
    for (i = 0; i < NUM_FILES; i++) {
        off[i] = be32(main_seg + 0x8011B5BCu - MAIN_VRAM + 4 * i);
        typ[i] = be32(main_seg + 0x80123564u - MAIN_VRAM + 4 * i);
        size[i] = be32(rom + 0x1000 + 0x8002E580u - 0x80000400u + 4 * i);
    }
    off[NUM_FILES] = romlen;
    for (i = 0; i < NUM_FILES; i++) {
        if (typ[i] != 1) continue;
        {
            u8* out = malloc(size[i] + 16);
            s32 got = rush_lz_decompress(rom + off[i], off[i + 1] - off[i], out, size[i] + 16);
            lz_files++;
            if (got == (s32)size[i]) lz_ok++;
            else printf("  file %u: lz got %d expected %u\n", i, got, size[i]);
            free(out);
        }
    }
    CHECK(lz_files > 0 && lz_ok == lz_files, "LZ: %d/%d type-1 ROM files hit the ROM size table", lz_ok, lz_files);
    printf("  rom: %d/%d LZ (type 1) files decompress to the exact size in table 0x8002E580\n", lz_ok, lz_files);

    /* all 195 samples vs the reference decoder's CRC32 list */
    {
        u32 nsd = size[8], ncrc;
        u8* sdir = malloc(nsd + 16);
        char* crcs = (char*)slurp(fx, "adpcm_ref_crc.txt", &ncrc);
        MusyxSampleInfo* info = malloc(256 * sizeof *info);
        int n, k, ok = 0;
        const u8* samp = rom + off[9];
        CHECK(rush_lz_decompress(rom + off[8], off[9] - off[8], sdir, nsd + 16) == (s32)nsd, "sdir lz");
        n = musyx_sdir_parse(sdir, nsd, info, 256);
        CHECK(n == 195, "sdir parse %d", n);
        test_rsp_task(fx, samp, off[10] - off[9], info, n > 0 ? n : 0);
        CHECK(crcs != NULL, "adpcm_ref_crc.txt missing");
        if (crcs) {
            char* line;
            crcs[ncrc] = 0;
            for (line = strtok(crcs, "\n"); line; line = strtok(NULL, "\n")) {
                unsigned id, num, crc;
                if (sscanf(line, "%u %u %x", &id, &num, &crc) != 3) continue;
                for (k = 0; k < n; k++) {
                    if (info[k].id != id) continue;
                    {
                        s16* pcm = malloc(info[k].num_samples * sizeof(s16) + 2);
                        u8* le = malloc(info[k].num_samples * 2 + 2);
                        u32 j;
                        CHECK(info[k].format == 3 && info[k].num_samples == num, "sample %u header", id);
                        musyx_decode_sample(samp + info[k].offset, off[10] - off[9] - info[k].offset,
                                            info[k].num_samples, pcm);
                        for (j = 0; j < info[k].num_samples; j++) {
                            le[2 * j] = (u8)(pcm[j] & 0xFF); le[2 * j + 1] = (u8)((u16)pcm[j] >> 8);
                        }
                        if ((u32)crc32(0, le, info[k].num_samples * 2) == crc) ok++;
                        else printf("  sample %u crc mismatch\n", id);
                        free(pcm); free(le);
                    }
                }
            }
            CHECK(ok == 195, "ADPCM: %d/195 samples match the reference decoder", ok);
            printf("  rom: %d/195 samples decode bit-exact vs reference decoder (CRC32)\n", ok);
        }
        free(sdir); free(crcs); free(info);
    }

    /* songs: C parser event counts, structural checks */
    {
        u32 nc;
        char* counts = (char*)slurp(fx, "song_counts.txt", &nc);
        int song_ok = 0;
        MusyxSongEvent* ev = malloc(200000 * sizeof *ev);
        CHECK(counts != NULL, "song_counts.txt missing");
        if (counts) {
            char* line;
            counts[nc] = 0;
            for (line = strtok(counts, "\n"); line; line = strtok(NULL, "\n")) {
                int k, ntr, nev, nnote, t, tracks = 0, events = 0, notes = 0, err = 0;
                u32 fi;
                u8* sd;
                MusyxSong s;
                if (sscanf(line, "%d %d %d %d", &k, &ntr, &nev, &nnote) != 4) continue;
                fi = RUSH_FILE_SONG_FIRST + (u32)k;
                sd = malloc(size[fi] + 16);
                CHECK(rush_lz_decompress(rom + off[fi], off[fi + 1] - off[fi], sd, size[fi] + 16) == (s32)size[fi],
                      "song %d lz", k);
                CHECK(musyx_song_open(&s, sd, size[fi]) == 0, "song %d header", k);
                for (t = 0; t < 64; t++) {
                    int m, e;
                    if (!musyx_song_track_present(&s, t)) continue;
                    tracks++;
                    m = musyx_song_track_events(&s, t, ev, 200000, NULL);
                    if (m < 0) { err = m; break; }
                    events += m;
                    for (e = 0; e < m && e < 200000; e++) notes += ev[e].type == MUSYX_EV_NOTE;
                }
                CHECK(err == 0, "song %d structural error %d", k, err);
                if (err == 0 && tracks == ntr && events == nev && notes == nnote) song_ok++;
                else printf("  song %d: C %d/%d/%d vs py %d/%d/%d\n", k, tracks, events, notes, ntr, nev, nnote);
                free(sd);
            }
        }
        /* Ground truth from the running game: the MusyX sequencer's per-track
         * slots in 12 RDRAM snapshots (songs 0 and 6). Each slot's read
         * pointer must land exactly on a delta boundary produced by the C
         * parser in one of that track's segment regions, the slot's
         * last-event tick must equal the C parser's region-local tick of the
         * event just consumed, and the slot's channel byte must equal the
         * C chanMap entry. Exercises note/cc/program byte lengths and delta
         * accumulation against game-written state (fixture: seq_snapshots.bin). */
        {
            u32 nsn;
            u8* sn = slurp(fx, "seq_snapshots.bin", &nsn);
            int nslot = 0, nok = 0, nnz = 0, ntype[3] = {0, 0, 0}, nlong = 0, songs_seen = 0;
            CHECK(sn && nsn >= 8 && memcmp(sn, "SEQS", 4) == 0, "seq_snapshots.bin missing/bad");
            if (sn && nsn >= 8 && memcmp(sn, "SEQS", 4) == 0) {
                u32 cnt = be32(sn + 4), i;
                const u32 rec = 24 + 32 * 0x28;
                CHECK(8 + cnt * rec == nsn, "seq_snapshots size");
                for (i = 0; i < cnt && 8 + (i + 1) * rec <= nsn; i++) {
                    const u8* r = sn + 8 + i * rec;
                    u32 song = be32(r + 16), base = be32(r + 20), fi, k;
                    u8* sd;
                    MusyxSong s;
                    if (song >= RUSH_NUM_SONGS) { CHECK(0, "seq snapshot song %u", song); continue; }
                    songs_seen |= 1 << song;
                    fi = RUSH_FILE_SONG_FIRST + song;
                    sd = malloc(size[fi] + 16);
                    rush_lz_decompress(rom + off[fi], off[fi + 1] - off[fi], sd, size[fi] + 16);
                    if (musyx_song_open(&s, sd, size[fi]) != 0) { CHECK(0, "seq song open"); free(sd); continue; }
                    for (k = 0; k < 32; k++) {
                        const u8* w = r + 24 + k * 0x28;
                        u32 f0 = be32(w), ptr = be32(w + 4), w7 = be32(w + 0x1C), po;
                        int t = (int)(w7 & 0xFF), m, e, ok = 0, nr, j;
                        s16 regs[64];
                        if (!ptr) continue;
                        nslot++;
                        po = ptr - base;
                        if (t >= 64 || !musyx_song_track_present(&s, t)) {
                            printf("  seq %.16s slot %u: track %d not present\n", (const char*)r, k, t);
                            continue;
                        }
                        if ((w7 >> 24) != musyx_song_track_channel(&s, t)) {
                            printf("  seq %.16s slot %u: channel %u != chanMap %u\n", (const char*)r, k,
                                   w7 >> 24, musyx_song_track_channel(&s, t));
                            continue;
                        }
                        m = musyx_song_track_events(&s, t, ev, 200000, NULL);
                        for (e = 0; e < m && e < 200000 && !ok; e++)
                            if (ev[e].next_off == po && ev[e].rtick == f0) {
                                int q;
                                ok = 1;
                                if (f0) nnz++;
                                /* every event before this one in its region was sized by the parser */
                                for (q = e; q >= 0 && ev[q].region == ev[e].region; q--) {
                                    u32 prev = q > 0 && ev[q - 1].region == ev[q].region ? ev[q - 1].rtick : 0;
                                    ntype[ev[q].type]++;
                                    nlong += ev[q].rtick - prev >= 0xFFFF; /* needed the 0xFFFF,0 escape */
                                }
                            }
                        nr = musyx_song_track_regions(&s, t, regs, 64);
                        for (j = 0; j < nr && j < 64 && !ok; j++)
                            if (po == musyx_song_region_offset(&s, (u32)regs[j]) + 12 && f0 == 0) ok = 1;
                        if (ok) nok++;
                        else printf("  seq %.16s slot %u: ptr off %#x tick %u not a C-parser cursor\n",
                                    (const char*)r, k, po, f0);
                    }
                    free(sd);
                }
            }
            CHECK(nslot >= 600 && nok == nslot, "sequencer slots: %d/%d match the C parser", nok, nslot);
            CHECK(nnz >= 100 && ntype[MUSYX_EV_NOTE] > 0 && ntype[MUSYX_EV_CC] > 0 && ntype[MUSYX_EV_PROGRAM] > 0,
                  /* nlong is 0 with the current dumps: the long-delta escape path is NOT
                   * covered by game state */
                  "sequencer coverage: %d nonzero ticks, note/cc/prog %d/%d/%d, long deltas %d", nnz,
                  ntype[0], ntype[1], ntype[2], nlong);
            printf("  rom: game sequencer state (RDRAM, song mask %#x): %d/%d track cursors land on C-parser event "
                   "boundaries with equal tick (%d nonzero; %d notes, %d cc, %d prog, %d long deltas before them)\n",
                   songs_seen, nok, nslot, nnz, ntype[0], ntype[1], ntype[2], nlong);
            free(sn);
        }
        CHECK(song_ok == RUSH_NUM_SONGS, "songs: %d/12 match", song_ok);
        printf("  rom: %d/12 songs parse with exact region termination; counts match the Python parser (regression lock only)\n", song_ok);
        free(counts); free(ev);
    }
    free(main_seg);
    free(rom);
}

int main(int argc, char** argv)
{
    const char* fx = argc > 1 ? argv[1] : "fixtures";
    const char* rom = argc > 2 ? argv[2] : "";
    s16* pcm;
    u32 n = 0;
    printf("gamecore/audio tests\n");
    test_lz(fx);
    test_sfx_chain(fx);
    pcm = decode_s260(fx, &n);
    test_emu_capture(fx, pcm, n);
    free(pcm);
    test_rom(fx, rom);
    printf("%s: %d checks passed, %d failed\n", g_fail ? "FAIL" : "PASS", g_pass, g_fail);
    return g_fail ? 1 : 0;
}

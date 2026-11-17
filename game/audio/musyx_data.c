/*
 * musyx_data — readers for the MusyX data files: sample directory, project,
 * macro pool and songs.
 *
 * Implements the parsers declared in musyx_data.h. musyx_sdir_parse reads the
 * 0x1C-byte big-endian sample directory entries up to the 0xFFFF terminator;
 * musyx_proj_groups and musyx_proj_sfx read the project file's groups and SFX
 * tables; musyx_pool_macro and musyx_macro_start_sample find a sound macro and
 * the sample its start command names; musyx_song_open validates a song header
 * (track index at 0x18, region index, channel map, tempo table) and the
 * track/region functions walk a track's region segments and decode their
 * delta-time events (notes, controllers, programs), failing on any structural
 * overrun.
 *
 * Library: MusyX v1 data formats (no ROM function; host-side readers)
 * ROM: none (C helper)
 */
#include "musyx_data.h"

static u16 be16(const u8* p) { return (u16)((p[0] << 8) | p[1]); }
static u32 be32(const u8* p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }

int musyx_sdir_parse(const u8* d, u32 len, MusyxSampleInfo* out, int max)
{
    u32 o;
    int n = 0;
    for (o = 0; o + 2 <= len; o += MUSYX_SDIR_ENTRY_BYTES) {
        const u8* e = d + o;
        if (be16(e) == 0xFFFF) return n;
        if (o + MUSYX_SDIR_ENTRY_BYTES > len) return -1;
        if (n < max) {
            MusyxSampleInfo* s = &out[n];
            s->id = be16(e);
            s->offset = be32(e + 0x04);
            s->base_key = e[0x0C];
            s->rate = be16(e + 0x0E);
            s->format = e[0x10];
            s->num_samples = be32(e + 0x10) & 0xFFFFFFu;
            s->loop_start = be32(e + 0x14);
            s->loop_length = be32(e + 0x18);
        }
        n++;
    }
    return -1;
}

int musyx_song_open(MusyxSong* s, const u8* d, u32 len)
{
    u32 first;
    if (len < 0x18) return -1;
    s->data = d;
    s->len = len;
    s->track_index_off = be32(d + 0x00);
    s->region_index_off = be32(d + 0x04);
    s->chan_map_off = be32(d + 0x08);
    s->tempo_table_off = be32(d + 0x0C);
    s->tempo_raw = be32(d + 0x10);
    if (s->track_index_off != 0x18) return -2;
    if (s->track_index_off + 64 * 4 > len || s->chan_map_off + 64 > len) return -3;
    if (s->region_index_off + 4 > len) return -3;
    first = be32(d + s->region_index_off);
    if (first <= s->region_index_off || first > len) return -4;
    s->num_regions = (first - s->region_index_off) / 4;
    return 0;
}

u8 musyx_song_track_channel(const MusyxSong* s, int t)
{
    return s->data[s->chan_map_off + (u32)t];
}

int musyx_song_track_present(const MusyxSong* s, int t)
{
    return be32(s->data + s->track_index_off + 4u * (u32)t) != 0;
}

/* smallest region/chan-map/wheel boundary strictly after `o` */
static u32 next_boundary(const MusyxSong* s, u32 o, u32 pitch, u32 mod)
{
    u32 best = s->chan_map_off, r;
    for (r = 0; r < s->num_regions; r++) {
        u32 ro = be32(s->data + s->region_index_off + 4 * r);
        if (ro > o && ro < best) best = ro;
    }
    if (pitch > o && pitch < best) best = pitch;
    if (mod > o && mod < best) best = mod;
    return best;
}

static int read_delta(const MusyxSong* s, u32* o, u32 limit, u32* out)
{
    u32 total = 0;
    for (;;) {
        u16 v;
        if (*o + 2 > limit) return -1;
        v = be16(s->data + *o);
        *o += 2;
        if (v == 0xFFFF) {
            if (*o + 2 > limit || be16(s->data + *o) != 0) return -1;
            *o += 2;
            total += 0xFFFF;
            continue;
        }
        *out = total + v;
        return 0;
    }
}

static int region_events(const MusyxSong* s, u32 region, u32 base_tick,
                         MusyxSongEvent* out, int max, int n)
{
    const u8* d = s->data;
    u32 ro, pitch, mod, limit, o, tick, dt;
    if (region >= s->num_regions) return -10;
    ro = be32(d + s->region_index_off + 4 * region);
    if (ro + 12 > s->len || be32(d + ro) != 8) return -11;
    pitch = be32(d + ro + 4);
    mod = be32(d + ro + 8);
    limit = next_boundary(s, ro, pitch, mod);
    o = ro + 12;
    if (read_delta(s, &o, limit, &tick)) return -12;
    for (;;) {
        u8 b0, b1;
        MusyxSongEvent ev;
        if (o + 2 > limit) return -13;
        b0 = d[o];
        b1 = d[o + 1];
        if (b0 == 0xFF && b1 == 0xFF) {
            o += 2;
            /* structural check: terminator lands on the next block (4-aligned) */
            if (limit - o >= 4) return -14;
            return n;
        }
        ev.tick = base_tick + tick;
        ev.rtick = tick;
        ev.region = (s16)region;
        ev.length = 0;
        ev.b = 0;
        if ((b0 & 0x80) && (b1 & 0x80)) {
            ev.type = MUSYX_EV_CC; ev.a = b1 & 0x7F; ev.b = b0 & 0x7F; o += 2;
        } else if (b0 & 0x80) {
            ev.type = MUSYX_EV_PROGRAM; ev.a = b0 & 0x7F; o += 2;
        } else {
            if (o + 4 > limit) return -13;
            ev.type = MUSYX_EV_NOTE; ev.a = b0 & 0x7F; ev.b = b1 & 0x7F;
            ev.length = be16(d + o + 2); o += 4;
        }
        ev.next_off = o;
        if (n < max) out[n] = ev;
        n++;
        if (read_delta(s, &o, limit, &dt)) return -12;
        tick += dt;
    }
}

int musyx_song_track_events(const MusyxSong* s, int t, MusyxSongEvent* out, int max,
                            u32* end_tick)
{
    u32 o = be32(s->data + s->track_index_off + 4u * (u32)t);
    int n = 0;
    if (!o) return 0;
    for (;;) {
        u32 start;
        s16 rgn;
        if (o + 12 > s->len) return -20;
        start = be32(s->data + o);
        rgn = (s16)be16(s->data + o + 8);
        o += 12;
        if (rgn < 0) {
            if (end_tick) *end_tick = start;
            return n;
        }
        n = region_events(s, (u32)rgn, start, out, max, n);
        if (n < 0) return n;
    }
}

u32 musyx_song_region_offset(const MusyxSong* s, u32 r)
{
    if (r >= s->num_regions) return 0;
    return be32(s->data + s->region_index_off + 4 * r);
}

int musyx_song_track_regions(const MusyxSong* s, int t, s16* out, int max)
{
    u32 o = be32(s->data + s->track_index_off + 4u * (u32)t);
    int n = 0;
    if (!o) return 0;
    for (;;) {
        s16 rgn;
        if (o + 12 > s->len) return -20;
        rgn = (s16)be16(s->data + o + 8);
        o += 12;
        if (rgn < 0) return n;
        if (n < max) out[n] = rgn;
        n++;
    }
}

/* ---- proj / pool ------------------------------------------------------ */
int musyx_proj_groups(const u8* d, u32 len, MusyxGroup* out, int max)
{
    u32 o = 0;
    int n = 0;
    for (;;) {
        u32 length, k, noff;
        MusyxGroup g;
        if (o + 4 > len) return -1;
        length = be32(d + o);
        if (length == 0xFFFFFFFFu) return n;
        if (length < 0x20 || o + length > len) return -1;
        g.offset = o;
        g.length = length;
        g.id = be16(d + o + 4);
        g.type = be16(d + o + 6);
        if (g.type > 1) return -1;
        noff = g.type == MUSYX_GROUP_SONG ? 8 : 6;
        memset(g.off, 0, sizeof g.off);
        for (k = 0; k < noff; k++) {
            g.off[k] = o + 8 + be32(d + o + 8 + 4 * k);
            if (g.off[k] >= o + length) return -1;
        }
        if (n < max) out[n] = g;
        n++;
        o += length;
    }
}

int musyx_proj_sfx(const u8* d, u32 len, const MusyxGroup* g, MusyxSfx* out, int max)
{
    u32 st, cnt, k;
    if (g->type != MUSYX_GROUP_SFX) return 0;
    st = g->off[5];
    if (st + 4 > len) return -1;
    cnt = be16(d + st);
    if (st + 4 + 12 * cnt != g->offset + g->length) return -1;
    for (k = 0; k < cnt && (int)k < max; k++) {
        const u8* e = d + st + 4 + 12 * k;
        out[k].id = be16(e);
        out[k].object = be16(e + 2);
        out[k].priority = e[4];
        out[k].max_voices = e[5];
        out[k].velocity = e[6];
        out[k].pan = e[7];
        out[k].key = e[8];
        out[k].entry_offset = st + 4 + 12 * k;
    }
    return (int)cnt;
}

int musyx_pool_macro(const u8* d, u32 len, u16 id, const u8** cmds)
{
    u32 o, end;
    if (len < 16) return -1;
    o = be32(d);
    end = be32(d + 4);           /* tables follow the macros */
    if (end > len) return -1;
    while (o + 8 <= end) {
        u32 size = be32(d + o);
        if (size == 0xFFFFFFFFu || size < 8 || o + size > end) return -1;
        if (be16(d + o + 4) == id) {
            *cmds = d + o + 8;
            return (int)((size - 8) / 8);
        }
        o += size;
    }
    return -1;
}

int musyx_macro_start_sample(const u8* cmds, int ncmds)
{
    int i;
    for (i = 0; i < ncmds; i++) {
        u32 w0 = be32(cmds + 8 * i);
        if ((w0 & 0xFF) == 0x10) return (int)((w0 >> 8) & 0xFFFF);
    }
    return -1;
}

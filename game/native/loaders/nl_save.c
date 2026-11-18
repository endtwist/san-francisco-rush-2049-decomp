/*
 * nl_save.c -- Controller Pak save data: profile, ghost, block checksum (nl_save.h).
 *
 * The ghost frames are inflated with zlib's raw DEFLATE decoder (the game's own decoder is inflate_ram 0x8000697C,
 * a raw DEFLATE decoder as well); a build without zlib uses the game's decoder through the same interface.
 */
#include "nl_save.h"
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>

u32 nl_pak_block_checksum(const u8 *p, size_t n)
{
    u32 r = 0;
    for (; n; n--, p++) {
        u32 v = *p;
        switch (v & 7) {
        case 0: r = r - v; break;
        case 1: r = r | v; break;
        case 2: r = r & v; break;
        case 3: r = r ^ v; break;
        case 4: r = r * v; break;
        case 5: r = r / v; break;
        default: r = r + v; break;
        }
    }
    return r;
}

/* the blocks of the profile image, in order: offset and the record they hold */
#define OFF_MODE_RACE 0x48
#define OFF_MODE_BATTLE 0x5C
#define OFF_MODE_STUNT 0x6C
#define OFF_MODE_OTHER 0x80
#define OFF_TRACK 0x8C
#define OFF_STUNT 0x50C
#define OFF_BATTLE 0x60C
#define OFF_OTHER 0x66C
#define OFF_CIRCUIT 0x684
#define OFF_SESSION 0x6F4
#define OFF_CAR 0x740

int nl_profile_parse(NlProfile *p, const u8 *img, size_t n)
{
    if (n < NL_PROFILE_SIZE)
        return -1;
    nl_ProfHead_read(&p->head, img);
    nl_ProfMode20_read(&p->m_race, img + OFF_MODE_RACE);
    nl_ProfMode16_read(&p->m_battle, img + OFF_MODE_BATTLE);
    nl_ProfMode20_read(&p->m_stunt, img + OFF_MODE_STUNT);
    nl_ProfMode12_read(&p->m_other, img + OFF_MODE_OTHER);
    for (int i = 0; i < 12; i++) nl_ProfTrack_read(&p->track[i], img + OFF_TRACK + NL_PROFTRACK_SIZE * i);
    for (int i = 0; i < 4; i++) nl_ProfStunt_read(&p->stunt[i], img + OFF_STUNT + NL_PROFSTUNT_SIZE * i);
    for (int i = 0; i < 8; i++) nl_ProfBattle_read(&p->battle[i], img + OFF_BATTLE + NL_PROFBATTLE_SIZE * i);
    nl_ProfOther_read(&p->other, img + OFF_OTHER);
    for (int i = 0; i < 4; i++) nl_ProfCircuit_read(&p->circuit[i], img + OFF_CIRCUIT + NL_PROFCIRCUIT_SIZE * i);
    nl_ProfSession_read(&p->session, img + OFF_SESSION);
    for (int i = 0; i < 13; i++) nl_ProfCar_read(&p->car[i], img + OFF_CAR + NL_PROFCAR_SIZE * i);
    return 0;
}

size_t nl_profile_serialize(const NlProfile *p, u8 *out, size_t cap)
{
    if (cap < NL_PROFILE_SIZE)
        return 0;
    memset(out, 0, NL_PROFILE_SIZE);
    nl_ProfHead_write(&p->head, out);
    nl_ProfMode20_write(&p->m_race, out + OFF_MODE_RACE);
    nl_ProfMode16_write(&p->m_battle, out + OFF_MODE_BATTLE);
    nl_ProfMode20_write(&p->m_stunt, out + OFF_MODE_STUNT);
    nl_ProfMode12_write(&p->m_other, out + OFF_MODE_OTHER);
    for (int i = 0; i < 12; i++) nl_ProfTrack_write(&p->track[i], out + OFF_TRACK + NL_PROFTRACK_SIZE * i);
    for (int i = 0; i < 4; i++) nl_ProfStunt_write(&p->stunt[i], out + OFF_STUNT + NL_PROFSTUNT_SIZE * i);
    for (int i = 0; i < 8; i++) nl_ProfBattle_write(&p->battle[i], out + OFF_BATTLE + NL_PROFBATTLE_SIZE * i);
    nl_ProfOther_write(&p->other, out + OFF_OTHER);
    for (int i = 0; i < 4; i++) nl_ProfCircuit_write(&p->circuit[i], out + OFF_CIRCUIT + NL_PROFCIRCUIT_SIZE * i);
    nl_ProfSession_write(&p->session, out + OFF_SESSION);
    for (int i = 0; i < 13; i++) nl_ProfCar_write(&p->car[i], out + OFF_CAR + NL_PROFCAR_SIZE * i);
    return NL_PROFILE_SIZE;
}

static int blk_bad(const u8 *img, u32 blk, u32 len)
{
    return nl_pak_block_checksum(img + blk + 4, len) != nl_be32(img + blk);
}

int nl_profile_check(const NlProfile *p, int *version_ok, char *which, size_t nwhich)
{
    u8 img[NL_PROFILE_SIZE];
    int bad = 0;
    size_t w = 0;
#define NOTE(cond, ...)                                                                                          \
    do {                                                                                                       \
        if (cond) {                                                                                            \
            bad++;                                                                                             \
            if (which && w + 24 < nwhich) w += (size_t)snprintf(which + w, nwhich - w, __VA_ARGS__);           \
        }                                                                                                      \
    } while (0)
    nl_profile_serialize(p, img, sizeof img);
    if (which && nwhich) which[0] = 0;
    *version_ok = img[0x0C] == 0x10;
    NOTE(blk_bad(img, 0x00, 0x18), " head");                       /* version and name */
    NOTE(nl_pak_block_checksum(img + 0x20, 0x15) != nl_be32(img + 0x1C), " options");
    NOTE(nl_pak_block_checksum(img + 0x3C, 0xB) != nl_be32(img + 0x38), " controls");
    NOTE(blk_bad(img, OFF_MODE_RACE, 0x10), " mode-race");
    NOTE(blk_bad(img, OFF_MODE_BATTLE, 0xC), " mode-battle");
    NOTE(blk_bad(img, OFF_MODE_STUNT, 0x10), " mode-stunt");
    NOTE(blk_bad(img, OFF_MODE_OTHER, 8), " mode-other");
    static const struct { u32 off, stride, count; const char *name; } T[] = {
        { OFF_TRACK, 0x60, 6, "track" }, { OFF_STUNT, 0x40, 4, "stunt" }, { OFF_BATTLE, 0xC, 8, "battle" }, { OFF_OTHER, 0x18, 1, "other" },
        { OFF_CIRCUIT, 0x1C, 4, "circuit" }, { OFF_SESSION, 0x4C, 1, "session" }, { OFF_CAR, 0x10, 13, "car" },
    };
    for (size_t t = 0; t < sizeof T / sizeof T[0]; t++)
        for (u32 i = 0; i < T[t].count; i++)
            NOTE(blk_bad(img, T[t].off + i * T[t].stride, T[t].stride - 4), " %s[%u]", T[t].name, i);
#undef NOTE
    return bad;
}

int nl_ghost_load(NlGhost *g, const u8 *note, size_t n)
{
    z_stream z;
    size_t cap;
    int rc;
    memset(g, 0, sizeof *g);
    if (n < NL_GHOSTHDR_SIZE)
        return -1;
    nl_GhostHdr_read(&g->hdr, note);
    if (g->hdr.format != 0x11 || (u64)NL_GHOSTHDR_SIZE + g->hdr.csize > n)
        return -1;
    g->packed = (u8 *)malloc(g->hdr.csize ? g->hdr.csize : 1);
    memcpy(g->packed, note + NL_GHOSTHDR_SIZE, g->hdr.csize);
    cap = g->hdr.isize ? g->hdr.isize : (size_t)g->hdr.csize * 16 + 4096;
    g->frames = (u8 *)malloc(cap);
    memset(&z, 0, sizeof z);
    if (inflateInit2(&z, -15) != Z_OK)
        return -2;
    z.next_in = g->packed;
    z.avail_in = g->hdr.csize;
    z.next_out = g->frames;
    z.avail_out = (uInt)cap;
    rc = inflate(&z, Z_FINISH);
    g->nframes_bytes = z.total_out;
    inflateEnd(&z);
    if (rc != Z_STREAM_END)
        return -2;
    g->count = (u32)(g->nframes_bytes / 3);
    return 0;
}

void nl_ghost_free(NlGhost *g)
{
    free(g->packed);
    free(g->frames);
    memset(g, 0, sizeof *g);
}

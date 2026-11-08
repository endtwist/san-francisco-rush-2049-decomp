/* tools/audio/rec/voicesel.h — voice selection shared by mixval and hleref:
 * keep only voices whose codebook pointer (+0x40) is in $MIX_TBL (comma list)
 * and/or whose slot is in $MIX_VMASK; every other voice gets zero envelopes,
 * so neither renderer plays it. Header-only. */
#ifndef VOICESEL_H
#define VOICESEL_H
#include <stdint.h>
#include <stdlib.h>

typedef struct { uint32_t tbl[64]; int ntbl; uint32_t vmask; int active; } VoiceSel;

static void voicesel_init(VoiceSel* s)
{
    const char* t = getenv("MIX_TBL");
    const char* m = getenv("MIX_VMASK");
    s->ntbl = 0; s->vmask = 0xFFFFFFFFu; s->active = 0;
    while (t && *t && s->ntbl < 64) {
        char* e;
        uint32_t v = (uint32_t)strtoul(t, &e, 0);
        if (e == t) break;
        s->tbl[s->ntbl++] = v & 0x1FFFFFFFu;
        s->active = 1;
        t = *e == ',' ? e + 1 : e;
    }
    if (m) { s->vmask = (uint32_t)strtoul(m, 0, 0); s->active = 1; }
}

typedef uint8_t (*vs_get_fn)(void*, uint32_t);
typedef void (*vs_put_fn)(void*, uint32_t, uint8_t);

static void voicesel_apply(const VoiceSel* s, uint32_t sfd, vs_get_fn get, vs_put_fn put, void* c)
{
    if (!s->active) return;
    for (int v = 0; v < 32; v++) {
        uint32_t vp = sfd + 0x10 + (uint32_t)v * 0x50, tbl = 0, out = 0;
        for (int i = 0; i < 4; i++) tbl = tbl << 8 | get(c, vp + 0x40 + i);
        for (int i = 0; i < 4; i++) out = out << 8 | get(c, vp + 0x44 + i);
        int keep = (s->vmask >> v) & 1u;
        if (keep && s->ntbl) {
            keep = 0;
            for (int k = 0; k < s->ntbl; k++) if (s->tbl[k] == (tbl & 0x1FFFFFFFu)) keep = 1;
        }
        if (!keep) {
            /* silence it, but keep its sample data: the reference stops its voice
             * walk at a voice without data, so sizes must stay */
            for (int i = 0; i < 0x20; i++) put(c, vp + i, 0);            /* envelopes */
        }
        if (out) break;
    }
}
#endif

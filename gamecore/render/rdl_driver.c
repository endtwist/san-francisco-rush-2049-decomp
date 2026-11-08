/* gamecore/render/rdl_driver.c — object identity from the decompiled draw
 * drivers, and host view parameters for game-side culling (docs/065 phase 2).
 *
 * 1. Track scene object map. The track scene is drawn by 0x8009C8F0
 *    (track_geometry_process). Its decompiled front half (gamecore/track
 *    trk_node_lod_select, DLLOD-validated: 0 mismatches over 1,481 drawn
 *    nodes, docs/044) reads, per scene node, the model record
 *      [TRK_MODEL_TABS + (id>>10)*8] + (id & 0x3FF)*0x58
 *    and emits the level display list at record +0x20 + 16*level. So the
 *    driver knows, for every stream it can call, which record and level it
 *    is. rdl_driver_track_objmap() walks exactly that data (same constants,
 *    from gamecore/track/track_render.h) and returns stream -> (record, level).
 *    No RDRAM pattern scan is involved. The record name at +0x00 is the OBJS
 *    object name (docs/050).
 *    When the DL-emission tail of 0x8009C8F0 is decompiled, it should call
 *    the renderer with (stream, record, level) at emission time instead; the
 *    map format stays the same (RdlObjMapEntry).
 *
 * 2. Host view (widescreen). See rdl.h RdlHostView.
 *
 * Nothing here is ROM-derived data: addresses are the game's own globals
 * (shared with gamecore/track), contents are read from the RDRAM image.
 */
#include "rdl.h"
#include "../track/track_render.h"

#include <string.h>

static uint32_t rd32(const uint8_t *r, uint32_t size, uint32_t a)
{
    a &= 0x00FFFFFFu;
    if (a + 4 > size) return 0;
    return ((uint32_t)r[a] << 24) | ((uint32_t)r[a + 1] << 16) | ((uint32_t)r[a + 2] << 8) | r[a + 3];
}
static uint16_t rd16(const uint8_t *r, uint32_t size, uint32_t a)
{
    a &= 0x00FFFFFFu;
    if (a + 2 > size) return 0;
    return (uint16_t)((r[a] << 8) | r[a + 1]);
}

uint32_t rdl_driver_track_objmap(const uint8_t *r, uint32_t size, RdlObjMapEntry *out, uint32_t cap)
{
    uint32_t n = 0;
    /* live nodes end at the first all-zero record (gamecore/track test_render
     * node_count; the ROM walks parent/child links from the scene roots) */
    for (uint32_t i = 0; i < 2048; i++) {
        uint32_t node = TRK_NODES + i * TRK_NODE_STRIDE;
        int zero = 1;
        for (uint32_t k = 0; k < TRK_NODE_STRIDE; k += 4) if (rd32(r, size, node + k)) { zero = 0; break; }
        if (zero) break;
        uint16_t id = rd16(r, size, node + 0x14);
        uint32_t tab = rd32(r, size, TRK_MODEL_TABS + (uint32_t)(id >> 10) * 8);
        if ((tab >> 24) != 0x80) continue;
        uint32_t model = tab + (uint32_t)(id & 0x3FF) * 0x58;
        int16_t nl = (int16_t)rd16(r, size, model + 0x16);
        if (nl <= 0 || nl > 8) continue;
        for (int16_t lv = 0; lv < nl; lv++) {
            uint32_t dl = rd32(r, size, model + 0x20 + 16u * (uint32_t)lv);
            if ((dl >> 24) != 0x80) continue;
            int dup = 0;
            for (uint32_t k = 0; k < n; k++) if (out[k].stream == dl) { dup = 1; break; }
            if (dup) continue;
            if (n >= cap) return n;
            out[n].stream = dl;
            out[n].record = model;
            out[n].lod = lv;
            out[n].source = RDL_OBJSRC_DRIVER;
            n++;
        }
    }
    return n;
}

/* ---- emission-time identity --------------------------------------------- */

uint32_t rdl_emit_objmap(const uint8_t *r, uint32_t size, const uint8_t *dl, uint32_t dl_bytes,
                         RdlObjMapEntry *out, uint32_t cap, uint32_t *ambiguous)
{
    /* level-stream inverse over every scene node's record, without the
     * first-record-wins dedup of rdl_driver_track_objmap (ambiguity check) */
    enum { INV_CAP = 16384 };
    static RdlObjMapEntry inv[INV_CAP];
    static uint8_t amb[INV_CAP];
    uint32_t ninv = 0, n = 0, namb = 0;
    for (uint32_t i = 0; i < 2048; i++) {
        uint32_t node = TRK_NODES + i * TRK_NODE_STRIDE;
        int zero = 1;
        for (uint32_t k = 0; k < TRK_NODE_STRIDE; k += 4) if (rd32(r, size, node + k)) { zero = 0; break; }
        if (zero) break;
        uint16_t id = rd16(r, size, node + 0x14);
        uint32_t tab = rd32(r, size, TRK_MODEL_TABS + (uint32_t)(id >> 10) * 8);
        if ((tab >> 24) != 0x80) continue;
        uint32_t model = tab + (uint32_t)(id & 0x3FF) * 0x58;
        int16_t nl = (int16_t)rd16(r, size, model + 0x16);
        if (nl <= 0 || nl > 8) continue;
        for (int16_t lv = 0; lv < nl; lv++) {
            uint32_t s = rd32(r, size, model + 0x20 + 16u * (uint32_t)lv);
            if ((s >> 24) != 0x80) continue;
            uint32_t k = 0;
            for (; k < ninv; k++) if (inv[k].stream == s) break;
            if (k < ninv) { if (inv[k].record != model) amb[k] = 1; continue; }
            if (ninv >= INV_CAP) continue;
            inv[ninv] = (RdlObjMapEntry){ s, model, lv, RDL_OBJSRC_EMIT };
            amb[ninv++] = 0;
        }
    }
    for (uint32_t a = 0; a + 8 <= dl_bytes; a += 8) {
        if (dl[a] != 0xDE) continue;                        /* G_DL */
        uint32_t s = ((uint32_t)dl[a + 4] << 24) | ((uint32_t)dl[a + 5] << 16) | ((uint32_t)dl[a + 6] << 8) | dl[a + 7];
        uint32_t k = 0;
        for (; k < ninv; k++) if (inv[k].stream == s) break;
        if (k == ninv) continue;                            /* texture program etc. */
        int dup = 0;
        for (uint32_t j = 0; j < n; j++) if (out[j].stream == s) { dup = 1; break; }
        if (dup) continue;
        if (amb[k]) namb++;
        if (n < cap) out[n++] = inv[k];
    }
    if (ambiguous) *ambiguous = namb;
    return n;
}

/* ---- host view ----------------------------------------------------------- */

static RdlHostView g_view = { 4.0f / 3.0f, 0 };

const RdlHostView *rdl_host_view(void) { return &g_view; }

void rdl_set_host_view(const RdlHostView *v)
{
    if (!v) { g_view.aspect = 4.0f / 3.0f; g_view.scenery_force_all = 0; return; }
    g_view = *v;
    if (!(g_view.aspect > 0.0f)) g_view.aspect = 4.0f / 3.0f;
}

float rdl_host_clip_x_scale(void)
{
    float k = g_view.aspect / (4.0f / 3.0f);
    return k > 1.0f ? k : 1.0f;
}

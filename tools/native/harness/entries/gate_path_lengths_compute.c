/*
 * gate_path_lengths_compute -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The entry the registry thunk was, rebuilt for the harness: the marshalling of the native parameters by hand.
 */
#include "../tools/native/harness/nat_thunk_b6.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"

#define ROUTE_PTS_MAX 32768     /* the source file's own */

typedef struct RoutePtW { s16 x, y, z; u8 speed; } RoutePtW;     /* the source file's own */

void gate_path_lengths_compute(const RoutePtW *pts);

static PPRet dc_thunk_gate_path_lengths_compute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 base = routes[0].points ? nat_map_n64(routes[0].points) : 0;
        RoutePtW *pts = (RoutePtW *)calloc(ROUTE_PTS_MAX, sizeof *pts);
        s32 i;

        for (i = 0; i < ROUTE_PTS_MAX; i++) {
            u32 a = base + 8u * (u32)i;

            if ((base & 3u) == 0) {
                u32 w0 = nt_word(a), w1 = nt_word(a + 4);

                pts[i].x = (s16)(w0 >> 16);
                pts[i].y = (s16)w0;
                pts[i].z = (s16)(w1 >> 16);
                pts[i].speed = (u8)(w1 >> 8);
            } else {
                pts[i].x = nt_get_s16(a);
                pts[i].y = nt_get_s16(a + 2);
                pts[i].z = nt_get_s16(a + 4);
                pts[i].speed = nt_get_u8(a + 6);
            }
        }
        gate_path_lengths_compute(pts);
        free(pts);
    }
    return r;
}
const PPPortInfo dc_info_gate_path_lengths_compute = { "gate_path_lengths_compute", 0x800B93A8u, "", 'v', 32, dc_thunk_gate_path_lengths_compute, 'g' };
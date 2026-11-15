/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CB748
 *   ROM addr : 0x800CB748   size: 600 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_score_insert/func_800CB748.c (byte-matched; lock src/blob/groups/frontier_score_insert/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CB748.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CB748(u32 entry, u32 payload);
static void pp_release_handle(u32 address);

/* func_800CB748 @ 0x800CB748: mechanically ported by port.py */
void pp_func_800CB748(u32 entry, u32 payload)
{
    {
        s32 i;
        u32 h;
        s32 j;
        s32 k;
        u32 row;
        if ((((s32)(pp_ld_s8(0x80156994u))) == 0))
            {
                (row = (u32)(pp_ld_u32(0x8012E6F8u)));
            }
        else
            {
                (row = (u32)((pp_ld_u32(0x8012E6F8u) + (u32)((((((((s32)(pp_ld_u8((entry + 7 /*Header88.mode*/)))) ? 6 : 0)) + ((s32)(pp_ld_s8((entry + 6 /*Header88.player*/)))))) * 3)) * 4u)));
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8(0x8013FECAu)))); (i++))
            {
                (h = (u32)(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))));
                if (((((h != ((u32)(0))) && (((s32)(pp_ld_s8((entry + 6 /*Header88.player*/)))) == ((s32)(pp_ld_s8((pp_ld_u32(h) + 6 /*Header88.player*/)))))) && (((s32)(pp_ld_u8((entry + 7 /*Header88.mode*/)))) == ((s32)(pp_ld_u8((pp_ld_u32(h) + 7 /*Header88.mode*/)))))) && (!((pp_ld_f32((entry + 56 /*Header88.score*/)) < pp_ld_f32((pp_ld_u32(h) + 56 /*Header88.score*/)))))))
                    {
                        break;
                    }
            }
        (i--);
        if ((i >= 0))
            {
                if ((pp_ld_u32((pp_ld_u32((row + (u32)(0) * 4u)) + 40 /*Record44.handle*/)) != ((u32)(0))))
                    {
                        pp_release_handle(((u32)(pp_ld_u32((pp_ld_u32((row + (u32)(0) * 4u)) + 40 /*Record44.handle*/)))));
                    }
                if ((i > 0))
                    {
                        pp_call_i(0x800A47C0u, "iii", "func_800A47C0", 3, pp_ai((u32)(((u32)(pp_ld_u32((row + (u32)(0) * 4u)))))), pp_ai((u32)(((u32)(pp_ld_u32((row + (u32)(1) * 4u)))))), pp_ai((u32)((((u32)(i)) * 44u))));
                    }
                pp_st_s8((pp_ld_u32((row + (u32)(i) * 4u)) + 8 /*Record44.player*/), pp_ld_s8((entry + 6 /*Header88.player*/)));
                pp_st_u8((pp_ld_u32((row + (u32)(i) * 4u)) + 9 /*Record44.mode*/), pp_ld_u8((entry + 7 /*Header88.mode*/)));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((pp_ld_u32((row + (u32)(i) * 4u)) + 10 /*Record44.name*/))))), pp_ai((u32)(((u32)((entry + 22 /*Header88.name*/))))), pp_ai((u32)(((u32)(13)))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)((pp_ld_u32((row + (u32)(i) * 4u)) + 24 /*Record44.ident*/))))), pp_ai((u32)(((u32)((entry + 40 /*Header88.ident*/))))), pp_ai((u32)(((u32)(8)))));
                pp_st_f32((pp_ld_u32((row + (u32)(i) * 4u)) + 32 /*Record44.score*/), pp_ld_f32((entry + 56 /*Header88.score*/)));
                pp_st_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/), ((u32)(pp_call_i(0x800974ECu, "ii", "audio_task_complete", 2, pp_ai((u32)(0)), pp_ai((u32)(((s32)((pp_ld_u32((entry + 60 /*Header88.bytes*/)) + 88u)))))))));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))))))), pp_ai((u32)(((u32)(entry)))), pp_ai((u32)(88u)));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai((u32)(((u32)(((u32)(((u32)(pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/)))))) + (u32)(88u) * 1u))))), pp_ai((u32)(((u32)(payload)))), pp_ai((u32)(pp_ld_u32((entry + 60 /*Header88.bytes*/)))));
                pp_st_u32((pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))) + 76 /*Header88.offset*/), ((u32)(0)));
                pp_st_u32((pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))) + 84 /*Header88.tail*/), ((u32)(0)));
                pp_st_u32((pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))) + 80 /*Header88.head*/), pp_ld_u32((pp_ld_u32(pp_ld_u32((pp_ld_u32((row + (u32)(i) * 4u)) + 40 /*Record44.handle*/))) + 84 /*Header88.tail*/)));
            }
    }
}

PPRet pp_thunk_func_800CB748(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CB748((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CB748 = { "func_800CB748", 0x800CB748u, "ii", 'v', 32, pp_thunk_func_800CB748, 'g' };

static /* release_handle @ 0x00000000: mechanically ported by port.py */
void pp_release_handle(u32 address)
{
    {
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
        pp_call_v(0x80095FD8u, "ii", "audio_reverb_update", 2, pp_ai((u32)(address)), pp_ai((u32)(0)));
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80152770u)))), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
    }
}

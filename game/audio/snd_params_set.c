/*
 * snd_params_set — posts sound command 4 (update parameters) for a handle.
 *
 * x, y, z and w are the new values of the node's four float parameters (+36,
 * +40, +44, +48). A value of -2.0 means "leave unchanged", and so does a value
 * equal to the current one. If at least one parameter really changes, a command
 * block with opcode 4 is allocated with the node at +20 and the four values at
 * +4..+16 (-2.0 for the unchanged ones), the node's pending-command count (+26)
 * is incremented, and the block is sent to the sound thread's queue 0x801427A8.
 * The callers take the command lock; a stale handle posts nothing.
 *
 * ROM: 0x80091CA4 (440 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static u32 pp_snd_handle_lookup(s32 h);
static u32 pp_snd_cmd_alloc(void);
void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w);

/* Maps a sound handle to its 68-byte node, or 0 if the handle is stale (ROM 0x80091BA8). */
static
u32 pp_snd_handle_lookup(s32 h)
{
    {
        if (h == -1)
            return 0;
        if (pp_ld_s32(LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u + 12 /*Entity.id*/) != h)
            return 0;
        return LD(snd_sources.table) + (u32)(h & LD(snd_handle.index_mask)) * 68u;
    }
}

/* Takes a free 24-byte command block from the pool, or 0 if none is free (ROM 0x80091B00). */
static
u32 pp_snd_cmd_alloc(void)
{
    {
        s32 i;
        for (i = 0; i < 128; i++)
            {
                if (pp_ld_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/) == 0)
                    {
                        pp_st_s8(0x80142DD8u + (u32)i * 24u + 3 /*Msg.used*/, 1);
                        ST(arr_80142DD8, i, id, -1);
                        return 0x80142DD8u + (u32)i * 24u;
                    }
            }
        return 0;
    }
}

void pp_snd_params_set(s32 h, f32 x, f32 y, f32 z, f32 w)
{
    {
        u32 m = 0;
        u32 e = pp_snd_handle_lookup(h);
        if (e != 0)
            {
                if ((x != -2.0f && x != LDR(heap_800992AC_5440, e, pos_x)) || (y != -2.0f && y != LDR(heap_800992AC_5440, e, pos_y)) || (z != -2.0f && z != LDR(heap_800992AC_5440, e, pos_z)) || (w != -2.0f && w != LDR(heap_800992AC_5440, e, pos_w)))
                    {
                        m = pp_snd_cmd_alloc();
                        pp_st_s8(m + 2 /*Msg.type*/, 4);
                        pp_st_u32(m + 20 /*Msg.ent*/, e);
                        STR(heap_800992AC_5440, e, msg_count, (u8)(LDR(heap_800992AC_5440, e, msg_count) + 1));
                        if (x != -2.0f && x != LDR(heap_800992AC_5440, e, pos_x))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 0 /*.x*/, x);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 0 /*.x*/, -2.0f);
                        if (y != -2.0f && y != LDR(heap_800992AC_5440, e, pos_y))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 4 /*.y*/, y);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 4 /*.y*/, -2.0f);
                        if (z != -2.0f && z != LDR(heap_800992AC_5440, e, pos_z))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 8 /*.z*/, z);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 8 /*.z*/, -2.0f);
                        if (w != -2.0f && w != LDR(heap_800992AC_5440, e, pos_w))
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 12 /*.w*/, w);
                        else
                            pp_st_f32(m + 4 /*Msg.payload*/ + 0 /*.value*/ + 12 /*.w*/, -2.0f);
                    }
            }
        if (m != 0)
            rom_osSendMesg(0x801427A8u, m, 0);
    }
}

PPRet pp_thunk_snd_params_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_params_set((s32)a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f);
    return r;
}
const PPPortInfo pp_info_snd_params_set = { "snd_params_set", 0x80091CA4u, "iffff", 'v', 32, pp_thunk_snd_params_set, 'g' };

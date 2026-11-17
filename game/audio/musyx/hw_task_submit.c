/*
 * hw_task_submit — MusyX hardware layer: sends the frame's commands to the
 * RSP.
 *
 * If `count` is not 0, fills in the audio OSTask at 0x800382F8 (type 2,
 * audio microcode boot, code and data sections and the command list of
 * `count` 2576-byte blocks), writes the commands back with
 * osWritebackDCache(), hands the task to the scheduler callback at
 * 0x80038000 and sets the task-pending flag 0x800382CD.
 *
 * ROM: 0x80011910 (208 bytes)
 */
#include "pp_rt.h"

void pp_hw_task_submit(u32 commands, u16 count);

void pp_hw_task_submit(u32 commands, u16 count)
{
    {
        if (count != 0)
            {
                pp_st_u32(0x800382F8u + 0 /*AudioTask.type*/, 2);
                pp_st_u32(0x800382F8u + 4 /*AudioTask.flags*/, 0);
                pp_st_u32(0x800382F8u + 8 /*AudioTask.boot*/, 0x80027DD0u);
                pp_st_u32(0x800382F8u + 12 /*AudioTask.boot_size*/, 0x80027EA0u - 0x80027DD0u);
                pp_st_u32(0x800382F8u + 16 /*AudioTask.code*/, 0x8002A050u);
                pp_st_u32(0x800382F8u + 20 /*AudioTask.code_size*/, 4096);
                pp_st_u32(0x800382F8u + 24 /*AudioTask.data*/, 0x8002E210u);
                pp_st_u32(0x800382F8u + 28 /*AudioTask.data_size*/, 2048);
                pp_st_u32(0x800382F8u + 48 /*AudioTask.commands*/, commands);
                pp_st_u32(0x800382F8u + 52 /*AudioTask.command_count*/, count);
                pp_call_v(0x80007CA0u, "ii", "osWritebackDCache", 2, pp_ai(commands), pp_ai((u32)(count * 2576)));
                pp_call_v(pp_ld_u32(0x80038000u), "i", "indirect", 1, pp_ai(0x800382F8u));
                pp_st_u8(0x800382CDu, 1);
            }
    }
}

PPRet pp_thunk_hw_task_submit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_task_submit(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_task_submit = { "hw_task_submit", 0x80011910u, "ii", 'v', 32, pp_thunk_hw_task_submit, 'g' };

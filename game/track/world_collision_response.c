/*
 * world_collision_response — closes the frame's display list and submits it to the RSP.
 *
 * Runs world_velocity_integrate(1), ends the display list (ui_dl_end) and
 * appends three commands to the list at 0x801497C8. It fills the 128-byte task
 * record at 0x80156BE0 (index from the byte 0x8015F72D) with the graphics
 * task: display list range from 0x8015B250 + 40128, ucode and data pointers,
 * stack, output buffer and yield buffer, the flags (0 or 2 depending on
 * 0x80114730), the reply queue 0x8002ECF8 and the next frame buffer. It then
 * stops and restarts the thread at 0x8002E998, increments 0x8002EB70, posts the
 * record to the queue at 0x8002E960 and saves the word at 0x8002E8E8 + 636 in
 * 0x8002EB98.
 *
 * ROM: 0x800EDACC (540 bytes)
 */
#include "pp_rt.h"

void pp_world_collision_response(void);

/* world_collision_response @ 0x800EDACC */
void pp_world_collision_response(void)
{
    {
        u32 record;
        u32 command;
        u32 display;
        pp_st_u32(0x80156BA8u, pp_ld_u32(0x801497C8u));
        pp_st_u32(0x80156BCCu, pp_ld_u32(0x80149438u));
        record = 0x80156BE0u + (u32)pp_ld_s8(0x8015F72Du) * 128u;
        pp_call_v(0x800ED804u, "i", "world_velocity_integrate", 1, pp_ai(1));
        display = pp_call_i(0x800A48C8u, "", "ui_dl_end", 0);
        command = ({ u32 _t1 = 0x801497C8u; u32 _o = pp_ld_u32(_t1); u32 _n = _o + 8; pp_st_u32(_t1, _n); _o; });
        pp_st_u32(command + 0 /*Gfx.words*/ + 4 /*.w1*/, display);
        pp_st_u32(command + 0 /*Gfx.words*/ + 0 /*.w0*/, 3724541952u);
        command = ({ u32 _t2 = 0x801497C8u; u32 _o = pp_ld_u32(_t2); u32 _n = _o + 8; pp_st_u32(_t2, _n); _o; });
        pp_st_u32(command + 0 /*Gfx.words*/ + 4 /*.w1*/, 0);
        pp_st_u32(command + 0 /*Gfx.words*/ + 0 /*.w0*/, 3909091328u);
        command = ({ u32 _t3 = 0x801497C8u; u32 _o = pp_ld_u32(_t3); u32 _n = _o + 8; pp_st_u32(_t3, _n); _o; });
        pp_st_u32(command + 0 /*Gfx.words*/ + 4 /*.w1*/, 0);
        pp_st_u32(command + 0 /*Gfx.words*/ + 0 /*.w0*/, 3741319168u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 48 /*Task.data_ptr*/, pp_ld_u32(0x8015B250u) + 40128 * 1u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 52 /*Task.data_size*/, (u32)((s32)(pp_ld_u32(0x801497C8u) - (pp_ld_u32(0x8015B250u) + 40128 * 1u)) / 8) * 8u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 0 /*Task.type*/, 1);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 8 /*Task.ucode_boot*/, 0x80027DD0u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 12 /*Task.ucode_boot_size*/, (s32)(0x80027EA0u - 0x80027DD0u) / 1);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 28 /*Task.ucode_data_size*/, 2048);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 32 /*Task.dram_stack*/, 0x8007BA50u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 36 /*Task.dram_stack_size*/, 1024);
        if (pp_ld_u32(0x80114730u) == 0)
            pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 4 /*Task.flags*/, 0);
        else
            pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 4 /*Task.flags*/, 2);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 24 /*Task.ucode_data*/, 0x8002DDF0u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 16 /*Task.ucode*/, 0x80028CC0u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 40 /*Task.output_buff*/, 0x8007CA50u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 44 /*Task.output_buff_size*/, 0x80084A50u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 56 /*Task.yield_data_ptr*/, 0x8007BE50u);
        pp_st_u32(record + 16 /*TaskRecord128.list*/ + 0 /*OSTask.t*/ + 60 /*Task.yield_data_size*/, 3072);
        pp_st_u32(record + 0 /*TaskRecord128.next*/, 0);
        pp_st_u32(record + 8 /*TaskRecord128.flags*/, 99);
        pp_st_u32(record + 80 /*TaskRecord128.msgq*/, 0x8002ECF8u);
        pp_st_u32(record + 84 /*TaskRecord128.message*/, record + 92 /*TaskRecord128.event*/);
        pp_st_u32(record + 12 /*TaskRecord128.framebuffer*/, pp_ld_u32(record + 124 /*TaskRecord128.next_framebuffer*/));
        pp_call_v(0x8000BD90u, "i", "osStopThread", 1, pp_ai(0x8002E998u));
        pp_st_s16(0x8002EB70u, (s16)(pp_ld_s16(0x8002EB70u) + 1));
        pp_call_v(0x80007080u, "i", "osStartThread", 1, pp_ai(0x8002E998u));
        (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x8002E960u), pp_ai(record), pp_ai(1));
        pp_st_u32(0x8002EB98u, pp_ld_u32(0x8002E8E8u + 636 * 1u));
    }
}

PPRet pp_thunk_world_collision_response(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_world_collision_response();
    return r;
}
const PPPortInfo pp_info_world_collision_response = { "world_collision_response", 0x800EDACCu, "", 'v', 32, pp_thunk_world_collision_response, 'g' };

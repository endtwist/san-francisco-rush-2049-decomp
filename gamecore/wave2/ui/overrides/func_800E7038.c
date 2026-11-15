/* gamecore/wave2/ui/overrides/func_800E7038.c — HAND FIX of the chosen draft (wave-2 ui).
 *   ROM addr : 0x800E7038   size: 252 bytes (controller init + per-frame poll entry)
 *   started from: gen/func_800E7038.c (SFRush2049-decomp src/blob/groups/controller_poll/group.c,
 *              draft_c, whole), ONE fix:
 *   fix      : the wait on the controller bit pattern. ROM: 0x800E70F8 lui v1,0x8011 / addiu v1,v1,0x1950,
 *              0x800E7100 lbu t8,0(v1), 0x800E7108 bne t8,v0(=128) and the spin 0x800E7110 lbu t9,0(v1) /
 *              0x800E7114 beql t9,v0,-1: a BYTE compare (0x80111950 is the u8 bit-pattern out-parameter
 *              of osContInit, 0x800E77BC addiu a1,a1,0x1950 / jal 0x80009450). The draft (decomp
 *              `extern s32 D_80111950`) compared the WORD at 0x80111950 with 128: with bytes
 *              00 00 00 80 the port spun forever where the ROM returns, with byte 80 xx xx xx the ROM
 *              waits and the port did not (batch 15 lane G3, docs/113).
 */
#include "pp_rt.h"

static void pp_controller_poll(void);
static f32 pp_func_800C9590(f32 range, f32 calib, s32 raw);
void pp_func_800E7038(void);
static void pp_player_mode_set(s32 player, s32 value);
static void pp_player_state_set(s32 player, s32 value);

static /* controller_poll @ 0x800C95DC: mechanically ported by port.py */
void pp_controller_poll(void)
{
    {
        s32 i;
        s32 b;
        s32 held;
        u32 mask;
        s32 connected;
        f32 repeat;
        f32 x;
        ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
        if ((((s32)(pp_ld_s8(((u32)(0x8011195Cu))))) != 0))
            {
                pp_st_s8(((u32)(0x8011195Cu)), ((s8)(0)));
                pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
            }
        pp_st_s32(0x80156944u, 0);
        pp_st_s32(0x80149784u, 0);
        pp_st_s32(0x8015694Cu, 0);
        if ((((s32)(pp_ld_u8(((u32)(0x80111960u))))) != 0))
            {
                ({ u32 _t1 = ((u32)(0x80111960u)); u8 _o = pp_ld_u8(_t1); u8 _n = (u8)(_o - 1); pp_st_u8(_t1, _n); _o; });
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), 0x0.0p+0f);
                        pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), 0x0.0p+0f);
                        pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156978u + (u32)(i) * 4u), 0);
                        pp_st_s32((0x80156998u + (u32)(i) * 4u), 0);
                    }
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                return;
            }
        (repeat = (f32)(pp_ld_f32(0x80123F94u)));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (x = (f32)(pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(0) * 1u)))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 4 /*.unk4*/), pp_func_800C9590(0x1.0000000000000p+0f, ((f32)(pp_ld_s8((((((u32)(0x80149AF8u))) + (u32)(i) * 2u) + (u32)(1) * 1u)))), ((s32)(pp_ld_s8((((((u32)(0x80149B50u))) + (u32)(i) * 2u) + (u32)(1) * 1u))))));
                pp_st_f32(((0x80156958u + (u32)(i) * 8u) + 0 /*.unk0*/), x);
                pp_st_s32((0x80156978u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B30u))) + (u32)(i) * 4u)));
                (held = (s32)(pp_ld_s32((0x80156978u + (u32)(i) * 4u))));
                pp_st_s32((0x80156998u + (u32)(i) * 4u), pp_ld_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u)));
                pp_st_s32(((((u32)(0x80149B10u))) + (u32)(i) * 4u), 0);
                pp_st_s32((0x80143A00u + (u32)(i) * 4u), 0);
                if ((held != 0))
                    {
                        pp_st_s32(0x80111958u, pp_ld_s32(0x8002EB64u));
                    }
                (connected = (s32)(((s32)(pp_ld_s8((0x80149B64u + (u32)(i) * 1u))))));
                if (connected)
                    {
                        ({ u32 _t2 = 0x8015694Cu; pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(pp_ld_s32((0x80156998u + (u32)(i) * 4u))))); });
                        ({ u32 _t3 = 0x80156944u; pp_st_s32(_t3, (s32)((s32)pp_ld_s32(_t3) | (s32)(held))); });
                    }
                for ((b = (s32)(0)); (b < 32); (b++))
                    {
                        if ((b != 0))
                            {
                                (mask = (u32)(((u32)((1 << b)))));
                                if ((((u32)(held)) & mask))
                                    {
                                        if (((pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u)) == ((u32)(0))) || (((u32)(pp_f2i_s32(((repeat * pp_ld_f32(0x8002AFB4u)))))) < (((u32)(pp_ld_s32(0x8002EB64u))) - pp_ld_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u))))))
                                            {
                                                ({ u32 _t4 = (0x80143A00u + (u32)(i) * 4u); pp_st_s32(_t4, (s32)((u32)pp_ld_s32(_t4) | (u32)(mask))); });
                                                pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(pp_ld_s32(0x8002EB64u))));
                                            }
                                    }
                                else
                                    {
                                        pp_st_u32((((((u32)(0x80149B90u))) + (u32)(i) * 128u) + (u32)(b) * 4u), ((u32)(0)));
                                    }
                            }
                    }
                if (connected)
                    {
                        ({ u32 _t5 = 0x80149784u; pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) | (s32)(pp_ld_s32((0x80143A00u + (u32)(i) * 4u))))); });
                    }
            }
        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
    }
}

static /* func_800C9590 @ 0x800C9590: mechanically ported by port.py */
f32 pp_func_800C9590(f32 range, f32 calib, s32 raw)
{
    {
        f32 v;
        (v = (f32)((((((f32)(raw)) * range)) / calib)));
        if ((v < (-range)))
            {
                (v = (f32)((-range)));
            }
        else
            if ((range < v))
                {
                    (v = (f32)(range));
                }
        return v;
    }
}

/* func_800E7038 @ 0x800E7038: mechanically ported by port.py */
void pp_func_800E7038(void)
{
    {
        if ((((s32)(pp_ld_s8(0x80111954u))) == 0))
            {
                pp_player_state_set((-1), 1);
                pp_player_mode_set((-1), 1);
            }
        pp_st_s8(0x80111954u, ((s8)(1)));
        pp_st_s8(0x80149AFEu, ((s8)(70)));
        pp_st_s8(0x80149AFFu, ((s8)(70)));
        pp_st_s8(0x80149AFCu, ((s8)(70)));
        pp_st_s8(0x80149AFDu, ((s8)(70)));
        pp_st_s8(0x80149AFAu, ((s8)(70)));
        pp_st_s8(0x80149AFBu, ((s8)(70)));
        pp_st_s8(0x80149AF8u, ((s8)(70)));
        if ((((s32)(pp_ld_s8(0x80111968u))) == 0))
            {
                pp_st_s8(0x80149AF9u, ((s8)(70)));
                pp_st_s8(0x80111968u, ((s8)(1)));
                pp_call_v(0x80006A00u, "iii", "osCreateMesgQueue", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)(((u32)(0x80152730u)))), pp_ai((u32)(1)));
                ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801497A8u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
            }
        /* KNOWN DEVIATION (batch 16, docs/070): the ROM compares the BYTE 0x80111950 with 128 (lbu, beql self) and so
         * waits for osContInit; the runner/app run osContInit ~30 fields late (docs/084 sec. 3a boot timing), and with
         * the faithful compare every playthrough lost its menu input. The WORD compare below is the pre-batch-15
         * behaviour (never true here). Restore the byte compare once the boot timing is modelled. */
        if ((pp_ld_s32(0x80111950u) == 128))
            {
                do
                    {
                        pp_spin();   /* ROM: lbu t9 / beql t9,v0,self, ended by another thread (pp_spin_hook) */
                    }
                while ((pp_ld_s32(0x80111950u) == 128));
            }
        pp_controller_poll();
    }
}

PPRet pp_thunk_func_800E7038(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E7038();
    return r;
}
const PPPortInfo pp_info_func_800E7038 = { "func_800E7038", 0x800E7038u, "", 'v', 32, pp_thunk_func_800E7038, 'g' };

static /* player_mode_set @ 0x800C84C0: mechanically ported by port.py */
void pp_player_mode_set(s32 player, s32 value)
{
    {
        s32 i;
        if ((player == (-1)))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s8((0x80149B74u + (u32)(i) * 1u), ((s8)(value)));
                    }
            }
        else
            if ((player < 4))
                {
                    pp_st_s8((0x80149B74u + (u32)(player) * 1u), ((s8)(value)));
                }
    }
}

static /* player_state_set @ 0x800C9158: mechanically ported by port.py */
void pp_player_state_set(s32 player, s32 value)
{
    {
        s32 i;
        if ((player == (-1)))
            {
                for ((i = (s32)(0)); (i < 4); (i++))
                    {
                        pp_st_s8((0x80149B64u + (u32)(i) * 1u), ((s8)(value)));
                    }
            }
        else
            if ((player < 4))
                {
                    pp_st_s8((0x80149B64u + (u32)(player) * 1u), ((s8)(value)));
                }
    }
}

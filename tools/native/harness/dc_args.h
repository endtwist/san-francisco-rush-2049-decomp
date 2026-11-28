/*
 * dc_args.h -- arguments the original takes from its caller's frame instead of a register (dc-pre: dc_arg_caller_slot_s8((PPArg *)a, 0, ADDR);).
 *
 * fe_car_rows_setup (0x8039FF04) reads its player as the byte at sp + 0x53 of its 0x50-byte frame, the low byte of the word at the caller's sp,
 * without storing a0 there: fe_car_setup stores the player at 0(sp) before the jal (sw s4, 0(sp)) and a0 holds something else. The native function
 * takes the player as its parameter; the case's argument is that word of the caller's frame, as the original reads it.
 */
#ifndef DC_ARGS_H
#define DC_ARGS_H

u32 dc_case_addr(void);                      /* dc_main.c */
int dc_case_entry_word(u32 n64, u32 *val);   /* dc_main.c */

/* argument i of the function at rom (a dc-pre statement runs in every entry of its file): the sign-extended low byte of the word at the call's
 * entry sp, when the case holds that word */
static inline void dc_arg_caller_slot_s8(PPArg *a, unsigned i, u32 rom)
{
    u32 w;

    if (dc_case_addr() == rom && dc_case_entry_word(pp_sp_n64(), &w))
        a[i].v.i = (u32)(s32)(s8)(w & 0xFFu);
}
#endif

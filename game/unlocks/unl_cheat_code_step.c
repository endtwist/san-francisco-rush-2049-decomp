/*
 * unl_cheat_code_step -- advances the button-code matcher for the cheat code in play (cheat_seq).
 *
 * Step i of a code needs every hold button of the step held, every press button of the step newly pressed in the same frame and no other
 * button pressed or held. A wrong press resets to step 0, as does more than 1.0 s between steps. Returns 1 on the frame the last step
 * completes. A code record is its length in the top byte of the first word, then the hold masks of the steps (words 1 ..) and the press
 * masks (words 21 ..).
 *
 * ROM: 0x8038F648 (236 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

s32 unl_cheat_code_step(void);

s32 unl_cheat_code_step(void)
{
    const CheatCode *code = cheat_seq;
    u32 step;
    u32 press;
    u32 hold;
    u32 edge;
    u32 other;

    if (code == NULL)
        return 0;
    step = cheat_step;
    if (step != 0 && code_deadline <= timer_sec) {
        cheat_step = 0;
        step = 0;
    }
    press = code->words[21 + step];
    hold = code->words[1 + step];
    edge = any_edge;
    other = ~(press | hold);
    if (other & edge) {
        cheat_step = 0;
        return 0;
    }
    if ((any_cur & hold) != hold)
        return 0;
    if ((edge & press) != press)
        return 0;
    if (other & any_cur)
        return 0;
    code_deadline = timer_sec + 1.0f;
    step++;
    cheat_step = step;
    return step == (code->words[0] >> 24) ? 1 : 0;
}

PPRet pp_thunk_unl_cheat_code_step(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)unl_cheat_code_step();
    return r;
}
const PPPortInfo pp_info_unl_cheat_code_step = { "unl_cheat_code_step", 0x8038F648u, "", 'i', 32, pp_thunk_unl_cheat_code_step, 'g' };

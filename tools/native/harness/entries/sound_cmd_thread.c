/*
 * sound_cmd_thread -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The argument is the thread's unused start argument. The sound a command slot names (snd_cmd_pool[i].node) is a heap record the state import
 * does not make: each such pointer gets its SndNode object before the thread runs. The thread's scheduler client record is a static of its file:
 * the scheduler's client list exports as the record the recorded osScAddClient named (dc_sched_client.h).
 */
#include "../tools/native/harness/nat_ser.h"
#include "../tools/native/harness/nat_thunk.h"
#include "dc_sched_client.h"

void sound_cmd_thread(void *arg);

static PPRet dc_thunk_sound_cmd_thread(const PPArg *a)
{
    PPRet r;
    u32 i;

    memset(&r, 0, sizeof r);
    (void)a;
    dc_sched_client_install();
    for (i = 0; i < 128; i++) {
        SndCmdSlot *slot = &snd_cmd_pool[i];

        if (slot->node != NULL && nat_obj_n64(slot->node) == 0)
            slot->node = (SndNode *)nat_obj_at(NAT_SID_SndNode, nat_map_n64(slot->node));
    }
    sound_cmd_thread(NULL);
    return r;
}
const PPPortInfo dc_info_sound_cmd_thread = { "sound_cmd_thread", 0x800992ACu, "i", 'v', 32, dc_thunk_sound_cmd_thread, 'o' };

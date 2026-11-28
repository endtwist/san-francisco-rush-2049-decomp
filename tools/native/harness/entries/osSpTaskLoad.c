/*
 * osSpTaskLoad -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The original takes the task's OSTask (&sctask->list, 16 bytes into the scheduler's task record); the native function takes the OSScTask that holds
 * it, so the entry hands it the record 16 bytes below the argument. The RSP's copy of the task (nat_hw_rsp_task, the original's 0x80036790) is the
 * state module's (state_native.c dc_rsp_task_import / _export).
 */
#include "native/nat_hw.h"

#define OSSCTASK_LIST_OFFSET 16u        /* the OSTask inside an OSScTask (its task_type word) */

static PPRet dc_thunk_osSpTaskLoad(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    dc_begin();
    osSpTaskLoad((OSScTask *)dc_arg_struct(NAT_SID_OSScTask, a[0].v.i != 0 ? a[0].v.i - OSSCTASK_LIST_OFFSET : 0));
    dc_end();
    return r;
}
const PPPortInfo dc_info_osSpTaskLoad = { "osSpTaskLoad", 0x8000794Cu, "i", 'v', 32, dc_thunk_osSpTaskLoad, 'g' };

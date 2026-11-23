/*
 * pak_system_init — initialises the Controller Pak system.
 *
 * Stores `mode` at 0x80144008 (the error callback the pak code calls).
 * Sets up the free list at 0x801460E0 and fills it with 64 note handles
 * (0x80144C60, 4 bytes each) pointing at the 76-byte records from
 * 0x80144DC0. For each of the four ports it initialises the note list
 * (pak_note_lists[port]), clears byte 5 of the port's record and calls
 * pak_state_reset. It then creates and starts the pak thread (thread 2,
 * entry rumble_thread_main, priority 6), sets the pak active flag and runs
 * pak_insert_poll once.
 *
 * ROM: 0x800A4508 (324 bytes)
 * Native: the note pool is pak_note_handles[64] / pak_notes[64] with typed list headers (heap_types.spec); the callees take N64 addresses (nat_map_n64); the thread is a platform handle started from its entry function (nat_queues.h); the error callback is a ROM code address (a callback id until the callee is converted).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"
#include "native/nat_queues.h"
#include "rom_calls.h"
#undef osCreateThread   /* rom_calls.h names the thread calls as registry macros; this file calls the platform's */
#undef osStartThread
void pp_pak_state_reset(u8 port);
void rumble_thread_main(void *arg);   /* save/rumble_thread_main.c */

void pp_pak_system_init(s32 mode);

NAT_LIST_CHECK(pak_801460E0_t, head, tail);

/* The pak system: the error callback (a ROM code address, a callback id until the callee is converted), the free list of 64 note handles
 * (pak_note_handles bound to pak_notes, heap_types.spec) built with pp_list_insert_before, the four port lists, the port records, the
 * pak thread and the first insertion poll. */
void pp_pak_system_init(s32 mode)
{
    s32 i;
    s32 port;

    pak_80144008.error_callback = (u32)mode;
    pak_801460E0.indirect = 1;
    pak_801460E0.doubly = 1;
    pak_801460E0.count = 0;
    pak_801460E0.tail = NULL;
    pak_801460E0.head = NULL;
    for (i = 0; i < 64; i++) {
        pak_note_handles[i].note = &pak_notes[i];
        pp_list_insert_before((NatList *)&pak_801460E0, &pak_note_handles[i], pak_801460E0.head);
    }
    for (port = 0; port < 4; port++) {
        pak_note_lists[port].indirect = 1;
        pak_note_lists[port].doubly_linked = 1;
        pak_note_lists[port].head = NULL;
        pak_note_lists[port].tail = NULL;
        pak_note_lists[port].count = 0;
        paks[port].retained_5 = 0;
        pp_pak_state_reset((u8)port);
    }
    osCreateThread(nat_thread(NAT_T_PAK), 2, rumble_thread_main, NULL, NULL, 6);
    osStartThread(nat_thread(NAT_T_PAK));
    pak.active = 1;
    pak_insert_poll();
}

PPRet pp_thunk_pak_system_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_system_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_pak_system_init = { "pak_system_init", 0x800A4508u, "i", 'v', 32, pp_thunk_pak_system_init, 'g' };

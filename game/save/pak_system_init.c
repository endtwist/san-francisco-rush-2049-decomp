/*
 * pak_system_init — initialises the Controller Pak system.
 *
 * Stores `error_callback` as the error callback the pak code calls (pak_error_box_show). Sets up the free list and
 * fills it with the 64 note handles of pak_note_handles, each bound to its record of pak_notes. For each of the four ports it
 * initialises the note list, clears the faulted flag and calls pak_state_reset. It then creates and starts the pak thread (entry
 * rumble_thread_main, priority 6), sets pak.active and runs pak_insert_poll once.
 *
 * ROM: 0x800A4508 (324 bytes)
 */
#include "native/list.h"
#include "native/service_queues.h"
void pp_pak_state_reset(u8 port);
void rumble_thread_main(void *arg);   /* save/rumble_thread_main.c */
void pp_pak_insert_poll(void);        /* save/pak_insert_poll.c */

void pp_pak_system_init(PakErrorFn error_callback);

HOST_LIST_CHECK(pak_note_free_list_t, head, tail);

void pp_pak_system_init(PakErrorFn error_callback)
{
    s32 i;
    s32 port;

    pak_error_hook.error_callback = error_callback;
    pak_note_free_list.indirect = 1;
    pak_note_free_list.doubly = 1;
    pak_note_free_list.count = 0;
    pak_note_free_list.tail = NULL;
    pak_note_free_list.head = NULL;
    for (i = 0; i < 64; i++) {
        pak_note_handles[i].note = &pak_notes[i];
        pp_list_insert_before((HostList *)&pak_note_free_list, &pak_note_handles[i], pak_note_free_list.head);
    }
    for (port = 0; port < 4; port++) {
        pak_note_lists[port].indirect = 1;
        pak_note_lists[port].doubly_linked = 1;
        pak_note_lists[port].head = NULL;
        pak_note_lists[port].tail = NULL;
        pak_note_lists[port].count = 0;
        paks[port].faulted = 0;
        pp_pak_state_reset((u8)port);
    }
    osCreateThread(service_thread(SERVICE_THREAD_PAK), 2, rumble_thread_main, NULL, NULL, 6);
    osStartThread(service_thread(SERVICE_THREAD_PAK));
    pak.active = 1;
    pp_pak_insert_poll();
}

/* game/boot/test/oracle_spine.c — boot_spine.c compiled into the oracle with its static entry points reachable.
 *
 * The decompressor lock and the thread bodies of the spine are static in boot_spine.c (the registry never calls them). The oracle's targets
 * lock_*, th_* run them through orc_spine; this unit is boot_spine.c itself (included, not copied), so the code under test is the game's. */
/* the FCSR write of the thread bodies: the oracle process keeps the host FPU mode (the ROM side runs its ctc1 in mipsi); the RDRAM compare does not see it */
#define nat_fpu_set_fcsr orc_fpu_set_fcsr
#include "../boot_spine.c"
void orc_fpu_set_fcsr(uint32_t fcsr) { (void)fcsr; }

enum { ORC_LOCK_TAKE, ORC_LOCK_GIVE, ORC_LOCK_INIT, ORC_BOOT_MAIN, ORC_IDLE, ORC_MAIN, ORC_GAME, ORC_LOADER, ORC_SIM };

u32 orc_spine(int which, u32 arg)
{
    switch (which) {
    case ORC_LOCK_TAKE: return (u32)bsp_lock_take((s32)arg);
    case ORC_LOCK_GIVE: bsp_lock_give(); return 0;
    case ORC_LOCK_INIT: bsp_lock_init(); return 0;
    case ORC_BOOT_MAIN: boot_main((void *)(uintptr_t)arg); return 0;
    case ORC_IDLE: idle_thread_entry((void *)(uintptr_t)arg); return 0;
    case ORC_MAIN: main_thread_entry((void *)(uintptr_t)arg); return 0;
    case ORC_GAME: game_thread_entry(NULL); return 0;
    case ORC_LOADER: loader_thread_entry(NULL); return 0;
    case ORC_SIM: sim_thread_entry(NULL); return 0;
    }
    return 0;
}

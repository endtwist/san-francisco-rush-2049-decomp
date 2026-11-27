/* game/boot/test/oracle_stubs.c — the host side of the boot layer is not
 * under test in the oracle: these entry points fault if a case reaches them
 * (a case must not: the functions under test only reach them through the
 * blocking spin of game_loop or the resource endpoints, not tested here). */
#include "boot.h"
BootStats boot_stats;
int boot_res_overlay = 1;
u32 boot_res_overlay_rom;
void boot_os_spin(void) { pp_fault("oracle: game_loop busy-wait reached (case needs 0x8002EB70 == 0)", 0); }
void boot_os_idle(void) { pp_fault("oracle: idle loop reached", 0); for (;;) { } }
const GcResEntry *boot_res_code_image(u32 rom) { (void)rom; pp_fault("oracle: resource endpoint", 0); return NULL; }
long boot_res_load_code(const GcResEntry *image) { (void)image; pp_fault("oracle: resource endpoint", 0); return -1; }
long boot_res_load_by_rom_n64(u32 rom, void *dst, u32 maxlen) { (void)rom; (void)dst; (void)maxlen; pp_fault("oracle: resource endpoint", 0); return -1; }
int boot_res_pi_read_n64(u32 rom, void *dst, u32 len) { (void)rom; (void)dst; (void)len; pp_fault("oracle: resource endpoint", 0); return -1; }
long boot_res_consumed(u32 rom) { (void)rom; pp_fault("oracle: resource endpoint", 0); return -1; }

/* game/boot/test/host_stubs.c — the host side of the boot layer that the oracle programs do not exercise: the entry lists are empty and a case that
 * reaches the others faults (shared by oracle_boot, lzss_check and inflate_check) */
#include "boot.h"
void boot_overlay_add(const PPPortInfo *p, int image) { (void)p; (void)image; }
void boot_overlay_add_from(const PPPortInfo *p, int image, const char *src) { (void)p; (void)image; (void)src; }   /*  */
const PPPortInfo *const boot_os_entries[] = { NULL };
void boot_overlay_install(void) { }
void boot_online_install(void) { }
u32 boot_os_field(void) { pp_fault("oracle: field counter", 0); return 0; }
u8 boot_pak_crc(const u8 *data32) { (void)data32; pp_fault("oracle: pak crc", 0); return 0; }
s32 __osSiRawStartDma(s32 direction, void *buffer) { (void)direction; (void)buffer; pp_fault("oracle: SI DMA", 0); return -1; }

/*
 * pad_host.h -- the host controllers as the game's controller records see them.
 *
 * The N64 controller thread reads the four controllers through the serial interface and fills the game's pad records (pad_read,
 * boot_spine.c); a host program that supplies the pads itself (the Mac bridge when no controller thread runs) hands them to
 * pad_host_poll, which fills the same records.
 */
#ifndef PAD_HOST_H
#define PAD_HOST_H
#include <stdint.h>

typedef struct HostPad {
    uint16_t buttons;   /* the controller word of the pad (OSContPad button) */
    int8_t stick_x;
    int8_t stick_y;
    uint8_t present;    /* a controller is plugged in and answered without an error */
} HostPad;

/* the four host pads into the game's records, as the controller thread's pad_read makes them */
void pad_host_poll(const HostPad host[4]);

#endif

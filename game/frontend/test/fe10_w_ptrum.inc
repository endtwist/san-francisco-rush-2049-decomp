/* fe10_ptrum.c: wrappers — batch 14 post-race ports, references/front-end-screens.md */
s32 pp_pause_rumble_draw(void *blit);   /* a Blit */
R(rum_draw, return (u32)pp_pause_rumble_draw(a[0] ? nat_ptr(a[0]) : NULL))

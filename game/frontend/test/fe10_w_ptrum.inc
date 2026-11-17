/* fe10_ptrum.c: wrappers — batch 14 post-race ports, references/front-end-screens.md */
s32 pause_rumble_draw(u32 blit);
R(rum_draw, return (u32)pause_rumble_draw(a[0]))

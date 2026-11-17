/* fe10_ptcird.c: wrappers — batch 14 post-race ports, references/front-end-screens.md */
s32 fe_cir_draw(u32 a0);
R(cird_draw, return (u32)fe_cir_draw(a[0]))
void fe_cir_standings(void);
R(cird_stand, fe_cir_standings(); return 0)

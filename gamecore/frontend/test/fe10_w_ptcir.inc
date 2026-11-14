/* fe10_ptcir.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095; batch 14 (docs/104) */
u32 fe_cir_row_ok(s32 a0); void fe_cir_models(void); void fe_cir_leave(void); void fe_cir_build(void);
void fe_cir_layout(void); void fe_cir_setup(void); void fe_cir_screen(void);
R(cir_row, return fe_cir_row_ok((s32)a[0]))
R(cir_models, fe_cir_models(); return 0)
R(cir_leave, fe_cir_leave(); return 0)
R(cir_build, fe_cir_build(); return 0)
R(cir_layout, fe_cir_layout(); return 0)
R(cir_setup, fe_cir_setup(); return 0)
R(cir_screen, fe_cir_screen(); return 0)

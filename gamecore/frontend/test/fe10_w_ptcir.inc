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
void unl_circuit_progress(void); void fe_cir_str_908(u32 buf, u32 p); void fe_cir_str_988(u32 buf, u32 p);
void fe_cir_str_a28(u32 buf); void fe_cir_str_ae0(u32 buf);
R(cir_unl, unl_circuit_progress(); return 0)
R(cir_s908, fe_cir_str_908(a[0], a[1]); return 0)
R(cir_s988, fe_cir_str_988(a[0], a[1]); return 0)
R(cir_sa28, fe_cir_str_a28(a[0]); return 0)
R(cir_sae0, fe_cir_str_ae0(a[0]); return 0)

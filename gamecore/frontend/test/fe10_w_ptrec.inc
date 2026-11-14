/* fe10_ptrec.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095; batch 14 (docs/104) */
void fe_rec_screen(void); void fe_rec_setup(void); void fe_rec_records_input(void); void fe_rec_leave(void);
void fe_rec_page(s32 a0); void fe_rec_pak_counts(void); void fe_rec_rows(void); void fe_rec_page_kind(void);
void fe_rec_draw(void); void fe_rec_records_draw(void);
R(rec_screen, fe_rec_screen(); return 0)
R(rec_setup, fe_rec_setup(); return 0)
R(rec_input, fe_rec_records_input(); return 0)
R(rec_leave, fe_rec_leave(); return 0)
R(rec_page, fe_rec_page((s32)a[0]); return 0)
R(rec_counts, fe_rec_pak_counts(); return 0)
R(rec_rows, fe_rec_rows(); return 0)
R(rec_kind, fe_rec_page_kind(); return 0)
R(rec_draw, fe_rec_draw(); return 0)
R(rec_rdraw, fe_rec_records_draw(); return 0)

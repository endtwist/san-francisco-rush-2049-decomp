/* fe10_ptpak.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095; batch 14 (docs/104) */
void ghost_race_setup_port(void);
R(pak_ghost, ghost_race_setup_port(); return 0)
void fe_pak_screen(void); void fe_pak_set_page(u32 s0); u32 fe_pak_note_find(u32 a0); void fe_pak_list_input(void);
void fe_pak_ctrl_input(void); s32 fe_pak_draw(u32 a0); void fe_pak_draw_notes(void); void fe_pak_draw_ctrls(void);
s32 maxpath_zero_controls(u32 a0, u32 a1); void mines_object_hit(u32 a0); void apply_display_mode_port(void);
R(pak_screen, fe_pak_screen(); return 0)
R(pak_page, fe_pak_set_page(a[0]); return 0)
R(pak_find, return fe_pak_note_find(a[0]))
R(pak_list, fe_pak_list_input(); return 0)
R(pak_ctrl, fe_pak_ctrl_input(); return 0)
R(pak_draw, return (u32)fe_pak_draw(a[0]))
R(pak_notes, fe_pak_draw_notes(); return 0)
R(pak_ctrls, fe_pak_draw_ctrls(); return 0)
R(pak_maxp, return (u32)maxpath_zero_controls(a[0], a[1]))
R(pak_mines, mines_object_hit(a[0]); return 0)
R(pak_disp, apply_display_mode_port(); return 0)

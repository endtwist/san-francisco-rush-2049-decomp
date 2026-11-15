/* fe10_menudraw.c: wrappers (prototype + R(name, call)) */
s32 fe_md_cheats_draw(u32 a0);
s32 fe_md_mode_draw(u32 a0);
s32 fe_md_players_draw(u32 a0);
void fe_md_panel(s32 p);
void fe_md_wait(s32 p);
void fe_md_name(void);
void fe_md_9088(s32 p);
R(md_cheats,  return (u32)fe_md_cheats_draw(a[0]))
R(md_mode,    return (u32)fe_md_mode_draw(a[0]))
R(md_players, return (u32)fe_md_players_draw(a[0]))
R(md_panel,   fe_md_panel((s32)a[0]); return 0)
R(md_wait,    fe_md_wait((s32)a[0]); return 0)
R(md_name,    pp_st_u32(pp_sp, a[0]); fe_md_name(); return 0)
R(md_9088,    fe_md_9088((s32)a[0]); return 0)

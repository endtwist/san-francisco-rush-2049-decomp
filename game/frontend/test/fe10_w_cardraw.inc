/* fe10_cardraw.c: wrappers (prototype + R(name, call)) */
u32 fe_cd_colour(u32 e);
u32 fe_cd_bars(u32 e);
u32 fe_cd_cells(u32 e);
u32 fe_cd_labels(u32 e);
u32 fe_cd_names(u32 e);
R(cd3a6c, return fe_cd_colour(a[0]))
R(cd3da4, return fe_cd_bars(a[0]))
R(cd4134, return fe_cd_cells(a[0]))
R(cd4340, return fe_cd_labels(a[0]))
R(cd44fc, return fe_cd_names(a[0]))

/* fe10_trackdraw.c: wrappers (prototype + R(name, call)) */
u32 fe_td_venue_box(u32 e);
u32 fe_td_arrow(u32 e);
u32 fe_td_text(u32 e);
R(tdbox,   return fe_td_venue_box(a[0]))
R(tdarrow, return fe_td_arrow(a[0]))
R(tdtext,  return fe_td_text(a[0]))

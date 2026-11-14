/* fe10_ptpg.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095; batch 14 (docs/104).
 * pg_time: args = (f:seconds, buffer): the oracle puts the first float argument in f12 (argregs at,a0: the buffer
 * in a0, the float's bits in the scratch register at). */
s32 fe_records_page(u32 a0); void fe_records_list(void); void fe_records_time(u32 buf, f32 f);
void fe_records_laps(u32 s4); void fe_records_counts(void); void fe_records_stats(void); void fe_records_totals(void);
static f32 pg_f(u32 w) { f32 f; memcpy(&f, &w, 4); return f; }
R(pg_page, return (u32)fe_records_page(a[0]))
R(pg_list, fe_records_list(); return 0)
R(pg_time, fe_records_time(a[1], pg_f(a[0])); return 0)
R(pg_laps, fe_records_laps(a[0]); return 0)
R(pg_counts, fe_records_counts(); return 0)
R(pg_stats, fe_records_stats(); return 0)
R(pg_totals, fe_records_totals(); return 0)

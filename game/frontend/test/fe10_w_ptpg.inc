/* fe10_ptpg.c: wrappers — lane b13a, docs/095 */
/* batch 15 (docs/106 sec. 5): the draft entries, run through run_entry (fe10_w_ptrec.inc) */
R(pgpage, return run_entry(fe10_ptpg_entries, 0x803AD57Cu, a))
R(pglist, return run_entry(fe10_ptpg_entries, 0x803AA3D8u, a))
R(pgtime, return run_entry(fe10_ptpg_entries, 0x803AC330u, a))
R(pglaps, return run_entry(fe10_ptpg_entries, 0x803ACF5Cu, a))
R(pgcounts, return run_entry(fe10_ptpg_entries, 0x803ACD5Cu, a))
R(pgstats, return run_entry(fe10_ptpg_entries, 0x803ACA94u, a))
R(pgtotals, return run_entry(fe10_ptpg_entries, 0x803AD0D4u, a))
/* batch 15 final lane F (docs/116) */
R(pgp7, return run_entry(fe10_ptpg_entries, 0x803AC7F4u, a))
R(pgp8, return run_entry(fe10_ptpg_entries, 0x803AC54Cu, a))
R(pgp11, return run_entry(fe10_ptpg_entries, 0x803AB5FCu, a))
R(pgp9, return run_entry(fe10_ptpg_entries, 0x803ABEC8u, a))
R(pgp10, return run_entry(fe10_ptpg_entries, 0x803AB848u, a))
R(pgp12, return run_entry(fe10_ptpg_entries, 0x803AAF0Cu, a))

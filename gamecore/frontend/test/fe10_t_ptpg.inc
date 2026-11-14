    /* fe10_ptpg.c targets — lane b13a, docs/095; validated in batch 14 (docs/104). Implicit interfaces: 0x803AC330
     * takes (a0 = buffer, f12 = seconds), 0x803ACF5C takes s4 = the page (0..2); the IPA maps make the ports'
     * pp_calls of them place the arguments where the ROM copies read them. */
    { "pg_page",   0x803AD57Cu, 2092u, run_pg_page,   "803AC330=a0,f12;803ACF5C=s4", 1 },
    { "pg_list",   0x803AA3D8u, 2868u, run_pg_list,   "803AC330=a0,f12;803ACF5C=s4", 0 },
    { "pg_time",   0x803AC330u, 540u,  run_pg_time,   "803AC330=a0,f12;803ACF5C=s4", 0, "at,a0" },
    { "pg_laps",   0x803ACF5Cu, 376u,  run_pg_laps,   "803AC330=a0,f12;803ACF5C=s4", 0, "s4" },
    { "pg_counts", 0x803ACD5Cu, 512u,  run_pg_counts, "803AC330=a0,f12;803ACF5C=s4", 0 },
    { "pg_stats",  0x803ACA94u, 712u,  run_pg_stats,  "803AC330=a0,f12;803ACF5C=s4", 0 },
    { "pg_totals", 0x803AD0D4u, 1184u, run_pg_totals, "803AC330=a0,f12;803ACF5C=s4", 0 },

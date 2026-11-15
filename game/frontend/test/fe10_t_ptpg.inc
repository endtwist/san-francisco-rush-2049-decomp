    /* fe10_ptpg.c targets — lane b13a, docs/095 */
    /* batch 15 (docs/106 sec. 5): the draft entries, run through run_entry (fe10_w_ptrec.inc) */
    { "pgpage", 0x803AD57Cu, 0x82Cu, run_pgpage, "", 1 },
    { "pglist", 0x803AA3D8u, 0xB34u, run_pglist, "", 0 },
    { "pgtime", 0x803AC330u, 0x21Cu, run_pgtime, "803AC330=a0,f12", 0, "a0,f12" },  /* idem */
    { "pglaps", 0x803ACF5Cu, 0x178u, run_pglaps, "", 0, "s4" },  /* implicit s4 = the page (0..2) */
    { "pgcounts", 0x803ACD5Cu, 0x200u, run_pgcounts, "", 0 },
    { "pgstats", 0x803ACA94u, 0x2C8u, run_pgstats, "", 0 },
    { "pgtotals", 0x803AD0D4u, 0x4A0u, run_pgtotals, "", 0 },
    /* batch 15 final lane F (docs/116) */
    { "pgp7", 0x803AC7F4u, 0x298u, run_pgp7, "", 0 },
    { "pgp8", 0x803AC54Cu, 0x2A8u, run_pgp8, "", 0 },
    { "pgp11", 0x803AB5FCu, 0x24Cu, run_pgp11, "", 0 },
    { "pgp9", 0x803ABEC8u, 0x468u, run_pgp9, "", 0 },
    { "pgp10", 0x803AB848u, 0x680u, run_pgp10, "", 0 },
    { "pgp12", 0x803AAF0Cu, 0x6F0u, run_pgp12, "", 0 },

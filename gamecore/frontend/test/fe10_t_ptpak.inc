    /* fe10_ptpak.c targets — lane b13a, docs/095 */
    { "pak_ghost", 0x800D510Cu, 0x1B8u, run_pak_ghost, "", 0 },
    /* batch 15 (docs/106 sec. 5): the draft entries, run through run_entry (fe10_w_ptrec.inc) */
    { "pak", 0x803990D0u, 0x2B4u, run_pak, "", 0 },
    { "pakpage", 0x80398B40u, 0xA0u, run_pakpage, "80398B40=s0", 0, "s0" },  /* the map applies to every target: C callers of 0x80398B40 */
    { "pakfind", 0x80398BF0u, 0x44u, run_pakfind, "", 1 },
    { "paklist", 0x80398C3Cu, 0x234u, run_paklist, "", 0 },
    { "pakctrl", 0x80398E70u, 0x260u, run_pakctrl, "", 0 },
    { "pakdraw", 0x803A7918u, 0x240u, run_pakdraw, "", 1 },
    { "paknotes", 0x803A7180u, 0x4A0u, run_paknotes, "", 0 },
    { "pakctrls", 0x803A7620u, 0x2F8u, run_pakctrls, "", 0 },
    { "maxpath", 0x800A2378u, 0x18Cu, run_maxpath, "", 1 },
    { "mines", 0x8010DCFCu, 0x294u, run_mines, "", 0 },
    { "dispmode", 0x80001E58u, 0x2Cu, run_dispmode, "", 0 },
    /* final pass lane H (docs/117): the pak dirty-bitmap leaves, implicit register interfaces */
    { "pakdnext", 0x800A1C6Cu, 0x168u, run_pakdnext, "", 1, "a0,a1,t1,t2" },
    { "pakdmark", 0x800A1DD4u, 0xC0u, run_pakdmark, "", 0, "a0,a1,a2,t3" },
    { "paktdd", 0x800A1F18u, 0x28Cu, run_paktdd, "", 1, "a2,sp+4" },
    { "saveset", 0x800DE20Cu, 0x248u, run_saveset, "", 0 },
    { "ghostnew", 0x800CD104u, 0x440u, run_ghostnew, "", 1 },
    { "ghostsave", 0x800CC040u, 0x380u, run_ghostsave, "", 1 },
    /* batch 15 final lane F (docs/116) */
    { "pakboxcb", 0x8039A24Cu, 0x54u, run_pakboxcb, "", 1 },
    { "pakdel", 0x803A6F2Cu, 0x254u, run_pakdel, "", 0 },
    /* cleanup lane C4 (docs/125) */
    { "tpm", 0x800A2D4Cu, 0x6D8u, run_tpm, "", 1 },
    { "dsp", 0x800C7818u, 0x6A8u, run_dsp, "", 1, "fp,sp+4" },

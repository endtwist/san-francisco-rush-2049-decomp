/* fe10_ptpak.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095 */
void ghost_race_setup_port(void);
R(pak_ghost, ghost_race_setup_port(); return 0)
/* batch 15 (docs/106 sec. 5): the draft entries, run through run_entry (fe10_w_ptrec.inc) */
R(pak, return run_entry(fe10_ptpak_entries, 0x803990D0u, a))
R(pakpage, return run_entry(fe10_ptpak_entries, 0x80398B40u, a))
R(pakfind, return run_entry(fe10_ptpak_entries, 0x80398BF0u, a))
R(paklist, return run_entry(fe10_ptpak_entries, 0x80398C3Cu, a))
R(pakctrl, return run_entry(fe10_ptpak_entries, 0x80398E70u, a))
R(pakdraw, return run_entry(fe10_ptpak_entries, 0x803A7918u, a))
R(paknotes, return run_entry(fe10_ptpak_entries, 0x803A7180u, a))
R(pakctrls, return run_entry(fe10_ptpak_entries, 0x803A7620u, a))
R(maxpath, return run_entry(fe10_ptpak_entries, 0x800A2378u, a))
R(mines, return run_entry(fe10_ptpak_entries, 0x8010DCFCu, a))
R(dispmode, return run_entry(fe10_ptpak_entries, 0x80001E58u, a))
/* final pass lane H (docs/117) */
R(pakdnext, return run_entry(fe10_ptpak_entries, 0x800A1C6Cu, a))
R(pakdmark, return run_entry(fe10_ptpak_entries, 0x800A1DD4u, a))
R(paktdd, return run_entry(fe10_ptpak_entries, 0x800A1F18u, a))
R(saveset, return run_entry(fe10_ptpak_entries, 0x800DE20Cu, a))
R(ghostnew, return run_entry(fe10_ptpak_entries, 0x800CD104u, a))
R(ghostsave, return run_entry(fe10_ptpak_entries, 0x800CC040u, a))
/* batch 15 final lane F (docs/116) */
R(pakboxcb, return run_entry(fe10_ptpak_entries, 0x8039A24Cu, a))
R(pakdel, return run_entry(fe10_ptpak_entries, 0x803A6F2Cu, a))
/* cleanup lane C4 (docs/125) */
R(tpm, return run_entry(fe10_ptpak_entries, 0x800A2D4Cu, a))
R(dsp, return run_entry(fe10_ptpak_entries, 0x800C7818u, a))

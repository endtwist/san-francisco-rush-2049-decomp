/* fe10_ptrec.c: wrappers (prototype + R(name, call)) — lane b13a, docs/095.
 * Batch 15 (docs/106 sec. 5): the draft ports of fe10_ptrec / ptpg / ptcir / ptpak are run through their own
 * PPPortInfo entry (the thunk production would install), found by address in the file's entries list; the
 * case's args go in as the entry's signature says ('i' word, 'f' float bits). */
extern const PPPortInfo *const fe10_ptrec_entries[], *const fe10_ptpg_entries[], *const fe10_ptcir_entries[],
    *const fe10_ptpak_entries[];
static u32 run_entry(const PPPortInfo *const *list, u32 addr, const u32 *a)
{
    for (int i = 0; list[i]; i++) {
        if (list[i]->addr != addr) continue;
        PPArg v[PP_MAXARGS];
        memset(v, 0, sizeof v);
        for (int k = 0; k < PP_MAXARGS; k++) v[k].k = 'i';
        const char *s = list[i]->sig;
        for (int k = 0; s[k] && k < 12; k++) {
            if (s[k] == 'f') { v[k].k = 'f'; memcpy(&v[k].v.f, &a[k], 4); }
            else v[k].v.i = a[k];
        }
        PPRet r = list[i]->fn(v);
        return list[i]->ret == 'f' ? (memcpy(&r.i, &r.f, 4), r.i) : r.i;
    }
    fprintf(stderr, "oracle_fe10: no entry for 0x%08X\n", addr);
    abort();
}
R(rec_screen, return run_entry(fe10_ptrec_entries, 0x80394058u, a))
R(rec_setup, return run_entry(fe10_ptrec_entries, 0x80393B3Cu, a))
R(rec_input, return run_entry(fe10_ptrec_entries, 0x8039338Cu, a))
R(rec_leave, return run_entry(fe10_ptrec_entries, 0x803932E4u, a))
R(rec_page, return run_entry(fe10_ptrec_entries, 0x803931C0u, a))
R(rec_counts, return run_entry(fe10_ptrec_entries, 0x803930B8u, a))
R(rec_rows, return run_entry(fe10_ptrec_entries, 0x80393004u, a))
R(rec_kind, return run_entry(fe10_ptrec_entries, 0x80392F28u, a))
R(rec_draw, return run_entry(fe10_ptrec_entries, 0x803923B0u, a))
R(rec_rdraw, return run_entry(fe10_ptrec_entries, 0x803915E8u, a))

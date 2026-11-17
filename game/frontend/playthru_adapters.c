/*
 * playthru_adapters — dispatch entries for the post-race, records, pause and Controller Pak ports.
 *
 * hand_playthru_register builds the table of the ports a player reaches after a race starts: results, high-score entry and GAME OVER, RECORDS and TOTALS pages, pause sub-screens, the Controller Pak manager, circuit select and
 * the battle and stunt ends. Main-image ports carry origin 'h'; front-end overlay ports origin 'A', which the overlay installer installs for the front-end image only, because the battle HUD image shares the address range. Only
 * the validated groups are listed (fe10_ptres, fe10_ptpak, fe10_ptrec, fe10_ptpg, fe10_ptcir, fe10_ptend, fe10_ptrum, fe10_ptcird, fe10_ptu); the remaining draft ports of fe10_ptrec, fe10_ptpg, fe10_ptcir and fe10_ptpak
 * are compiled but not registered.
 *
 * ROM: none (C helper)
 */
#include "pp_rt.h"
extern const PPPortInfo *const fe10_ptres_entries[], *const fe10_ptrec_entries[], *const fe10_ptpg_entries[],
    *const fe10_ptcir_entries[], *const fe10_ptpak_entries[],
    *const fe10_ptpak_validated[], *const fe10_ptrec_validated[], *const fe10_ptpg_validated[],
    *const fe10_ptcir_validated[],
    *const fe10_ptend_entries[], *const fe10_ptrum_entries[], *const fe10_ptcird_entries[],
    *const fe10_ptu_entries[];
const PPPortInfo *const *hand_playthru_register(void)
{
    static const PPPortInfo *tab[256];
    if (!tab[0]) {
        /* only the validated groups are registered: fe10_ptres, fe10_ptpak_validated, fe10_ptrec_validated, fe10_ptpg_validated, fe10_ptcir_validated, fe10_ptend, fe10_ptrum,
         * fe10_ptcird and fe10_ptu. The remaining draft ports in fe10_ptrec, fe10_ptpg, fe10_ptcir and fe10_ptpak compile but stay out of the dispatch table. */
        const PPPortInfo *const *lists[] = { fe10_ptres_entries, fe10_ptpak_validated, fe10_ptrec_validated,
                                             fe10_ptpg_validated, fe10_ptcir_validated,
                                             fe10_ptend_entries, fe10_ptrum_entries, fe10_ptcird_entries,
                                             fe10_ptu_entries };
        (void)fe10_ptrec_entries; (void)fe10_ptpg_entries; (void)fe10_ptcir_entries; (void)fe10_ptpak_entries;
        int n = 0;
        for (unsigned k = 0; k < sizeof lists / sizeof lists[0]; k++)
            for (int i = 0; lists[k][i] && n < 255; i++) tab[n++] = lists[k][i];
        tab[n] = NULL;
    }
    return tab;
}

/* gamecore/ported/hand/playthru_adapters.c — dispatch entries of lane b13a "playthrough" (docs/095): the
 * functions a real player reaches after the start of a race (results / high-score entry / GAME OVER,
 * RECORDS / TOTALS pages, pause sub-screens, Controller Pak manager, circuit select, battle / stunt ends).
 * Auto-discovered by gamecore/ported/Makefile (hand_playthru_register()). Main-image ports carry origin 'h';
 * front-end overlay (image A, ovl1) ports origin 'A' (boot_overlay_install() installs those for image A only,
 * the battle HUD image B shares the address range: docs/072 sec. 3). Sources: gamecore/frontend/fe10_pt*.c
 * (playthru_adapters.mk), oracle gamecore/frontend/test_fe10.sh. */
#include "pp_rt.h"
extern const PPPortInfo *const fe10_ptres_entries[], *const fe10_ptrec_entries[], *const fe10_ptpg_entries[],
    *const fe10_ptcir_entries[], *const fe10_ptpak_entries[],
    *const fe10_ptpg_validated[], *const fe10_ptcir_validated[], *const fe10_ptpak_validated[];
const PPPortInfo *const *hand_playthru_register(void)
{
    static const PPPortInfo *tab[256];
    if (!tab[0]) {
        /* only oracle-validated entries are registered (docs/095 sec. 3, docs/104): every case of the fe10 oracle
         * identical to the ROM. fe10_ptres (V3: 0x80100E58, 0x80102F30); fe10_ptrec (all 10, V3, docs/104);
         * the *_validated lists of fe10_ptpg / ptcir / ptpak (docs/104; ptpak includes 0x800D510C). */
        const PPPortInfo *const *lists[] = { fe10_ptres_entries, fe10_ptrec_entries, fe10_ptpg_validated,
                                             fe10_ptcir_validated, fe10_ptpak_validated };
        (void)fe10_ptpg_entries; (void)fe10_ptcir_entries; (void)fe10_ptpak_entries;
        int n = 0;
        for (unsigned k = 0; k < sizeof lists / sizeof lists[0]; k++)
            for (int i = 0; lists[k][i] && n < 255; i++) tab[n++] = lists[k][i];
        tab[n] = NULL;
    }
    return tab;
}

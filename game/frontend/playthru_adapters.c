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
    *const fe10_ptpak_validated[], *const fe10_ptrec_validated[], *const fe10_ptpg_validated[],
    *const fe10_ptcir_validated[],
    *const fe10_ptend_entries[], *const fe10_ptrum_entries[], *const fe10_ptcird_entries[],
    *const fe10_ptu_entries[];
const PPPortInfo *const *hand_playthru_register(void)
{
    static const PPPortInfo *tab[256];
    if (!tab[0]) {
        /* only oracle-validated groups are registered (docs/095 sec. 3): fe10_ptres (V3: 0x80100E58,
         * 0x80102F30) and fe10_ptpak_validated (V3: 0x800D510C; batch 15, docs/106 sec. 5: + 0x80398B40,
         * 0x80398BF0, 0x80001E58), fe10_ptrec_validated (batch 15: 0x80393B3C, 0x80393004). The remaining draft
         * ports in fe10_ptrec / ptpg / ptcir / ptpak compile (playthru_adapters.mk) but stay out of the dispatch
         * table until they reach V3.
         * Batch 14 (docs/105): fe10_ptend (V3: 0x800B438C message box, 0x80104704 high-score name entry,
         * 0x80102448 stunt results, 0x80101904 battle results), fe10_ptrum (V3: 0x8010BC84 pause RUMBLE PAK page),
         * fe10_ptcird (V3: 0x803A5948 circuit select draw callback, ovl1 'A').
         * Batch 15 lane U (docs/110): fe10_ptu (0x80102980 kills table, 0x80103D28 unlocks message, 0x80104B14 ghost
         * save screen, 0x800C7EC8 pak ghost entry add).
         * Batch 15 drafts (docs/104): every lane b13a draft at V3 — fe10_ptrec_validated (all 10 RECORDS-screen
         * functions), fe10_ptpg_validated (the 7 RECORDS / TOTALS page functions), fe10_ptcir_validated (the 7
         * circuit-select functions, unl_circuit_progress 0x8039B120 and its 4 text helpers), fe10_ptpak_validated
         * (+ the pak manager screen / input / draws, 0x800A2378, 0x8010DCFC). The *_entries lists are the
         * oracle's (test/fe10_w_ptrec.inc run_entry). */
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

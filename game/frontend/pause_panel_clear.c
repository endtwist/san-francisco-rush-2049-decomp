/*
 * pause_panel_clear — removes the pause panel's blits.
 *
 * Switches on the panel kind (0x801170FC). Kind 0 removes the panel blit (0x80117338) and runs profile_options_sync for each player with a profile; other kinds remove their blits (0x8011733C..0x80117348) and clear sounds
 * (ui_boxes_release_all).
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot (link +44: the loaded profile); a player without a
 * handle has none loaded. The blits are the Blit pointers of pause_panel; the panel kind is the global word
 * walk_disable (the model's name for 0x801170FC). profile_options_sync, RemoveBlit and ui_boxes_release_all are direct calls.
 *
 * ROM: 0x800B4E68 (328 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef RemoveBlit
#undef profile_options_sync
void RemoveBlit(Blit *blit);
void pp_profile_options_sync(ProfileRef *handle);
void pp_ui_boxes_release_all(s32 arg0);

void pp_pause_panel_clear(void);

void pp_pause_panel_clear(void)
{
    s32 i;

    switch ((u32)walk_disable) {
    case 0u:
        if (pause_panel.blit_kind_1 != NULL) {
            RemoveBlit(pause_panel.blit_kind_1);
            pause_panel.blit_kind_1 = NULL;
        }
        for (i = 0; i < num_humans; i++) {
            default_car_t *handle = NAT_AT(players, i).handle_48;

            if (handle != NULL && handle->object->next != NULL) {
                pp_profile_options_sync((ProfileRef *)handle);
            }
        }
        /* fall through */
    case 1u:
    case 2u:
    case 3u:
    case 4u:
    case 5u:
    case 6u:
    case 7u:
    case 8u:
        if (pause_panel.blit_shared != NULL) {
            RemoveBlit(pause_panel.blit_shared);
            pause_panel.blit_shared = NULL;
        }
        if (pause_panel.blit_kind_6 != NULL) {
            RemoveBlit(pause_panel.blit_kind_6);
            pause_panel.blit_kind_6 = NULL;
        }
        if (pause_panel.blit_kind_8 != NULL) {
            RemoveBlit(pause_panel.blit_kind_8);
            pause_panel.blit_kind_8 = NULL;
        }
        if (pause_panel.blit_kind_7 != NULL) {
            RemoveBlit(pause_panel.blit_kind_7);
            pause_panel.blit_kind_7 = NULL;
        }
        break;
    }
    pp_ui_boxes_release_all(0);
    pause_panel.box = NULL;
}

PPRet pp_thunk_pause_panel_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pause_panel_clear();
    return r;
}
const PPPortInfo pp_info_pause_panel_clear = { "pause_panel_clear", 0x800B4E68u, "", 'v', 32, pp_thunk_pause_panel_clear, 'g' };

/*
 * name_entry_init — prepares the high-score name entry.
 *
 * For each human player (num_humans) clears the entry buffers (name_entry_source, entry_names, name_entry, places), copies the player's saved name (strcpy) into the entry and sets the entry flag array new_aux; also sets port_name_index.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot (note handle +8, name +20); entry slot name_entry_source[i] holds the
 * N64 address of that profile handle (a name-source word, read by the name entry screen) or the name-table index of the player's port
 * (port_name_index[port]); the entered names are entry_names[i] (13 bytes) and the table of preset names name_table[]. strcpy, memset and
 * strlen are hosted routines: registry calls with the N64 addresses of the typed buffers. A preset index outside the 20 names is a fault.
 *
 * ROM: 0x800F2888 (416 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_lib.h"
#include "native/rank_id.h"

void pp_name_entry_init(void);
u8 *pp_strcpy(u8 *dest, const u8 *src);

void pp_name_entry_init(void)
{
    s32 i;
    s32 j;
    s32 k;
    default_car_t *profile;
    u8 *entry;

    for (i = 0; i < num_humans; i++) {
        PlayerRec *player = &NAT_AT(players, i);

        profile = player->handle_48;
        if (profile == NULL) {
            pp_fault("name_entry_init: player has no profile handle", (u32)i);
        }
        if (profile->object->note == NULL) {
            NAT_AT(name_entry_source, i).owner = rank_id_name_row(NAT_AT(port_name_index, player->port));
        } else {
            NAT_AT(name_entry_source, i).owner = profile;
        }
        for (j = 0; j < 3; j++) {
            for (k = 0; k < 5; k++) {
                if (places[j].slot[k] == i) {
                    NAT_AT(new_aux, i).flag = 1;
                }
            }
        }
        if (NAT_AT(new_aux, i).flag == 0) {
            continue;
        }
        entry = NAT_AT(entry_names, i).chars;
        if (profile->object->note == NULL) {
            NAT_AT(new_aux, i).flag = 1;
            NAT_AT(name_entry, i).cell = -1;
            if (rank_id_is_none(NAT_AT(name_entry_source, i).owner)) {
                memset(entry, 0, 13);
            } else {
                pp_strcpy(entry, NAT_AT(name_table, rank_id_name_row_below(NAT_AT(name_entry_source, i).owner, 0xFFFFFFFFu)).chars);
            }
            NAT_AT(name_cursor, i) = (s16)nat_strlen((const char *)entry);
        } else {
            NAT_AT(new_aux, i).flag = 0;
            pp_strcpy(entry, profile->object->name);
        }
    }
}

PPRet pp_thunk_name_entry_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_name_entry_init();
    return r;
}
const PPPortInfo pp_info_name_entry_init = { "name_entry_init", 0x800F2888u, "", 'v', 32, pp_thunk_name_entry_init, 'g' };

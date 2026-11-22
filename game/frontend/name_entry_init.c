/*
 * name_entry_init — prepares the high-score name entry.
 *
 * For each human player (0x8014A108) clears the entry buffers (0x801424F0, 0x80143A50, 0x80144010, 0x80151AC0), copies the player's saved name (strcpy) into the entry and sets the entry flag array 0x80143F18; also sets 0x801148D4.
 *
 * Native: the player's profile is players[i].handle_48 -> default_car entry -> ProfileSlot (note handle +8, name +20); entry slot 0x801424F0[i] holds the
 * N64 address of that profile handle (a name-source word, read by the name entry screen) or the name-table index of the player's port
 * (arr_801148D4[port]); the entered names are entry_names[i] (13 bytes) and the table of preset names name_table[]. strcpy, memset and
 * strlen are hosted routines: registry calls with the N64 addresses of the typed buffers. A preset index outside the 20 names is a fault.
 *
 * ROM: 0x800F2888 (416 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"

void pp_name_entry_init(void);
u8 *pp_memset(u8 *dest, s32 c, u32 n);
u8 *pp_strcpy(u8 *dest, const u8 *src);
u32 pp_strlen(const u8 *str);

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
            NAT_AT(arr_801424F0, i) = NAT_AT(arr_801148D4, player->port);
        } else {
            NAT_AT(arr_801424F0, i) = (s32)nat_map_n64(profile);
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
            if ((u32)NAT_AT(arr_801424F0, i) == 4294967295u) {
                pp_memset(entry, 0, 13);
            } else {
                pp_strcpy(entry, NAT_AT(name_table, NAT_AT(arr_801424F0, i)).chars);
            }
            NAT_AT(arr_80144C40, i) = (s16)pp_strlen(entry);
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

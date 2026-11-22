/*
 * video_options_names_layout — lays out the player-name box.
 *
 * Selects font 11 under the 0x801461D0 display lock, then for each of the four
 * slots with 0x8011AD40[i] == 1 counts the player and measures the widest name
 * and the widest label (a formatted string for slot 2). It stores into
 * 0x8011AD70: width (+4) = widest name + widest label + 10, height (+8) = line
 * height times the count, x (+0) = 160 - width / 2 and the label column x (+12)
 * = x + widest name + 5. Registers other than $a0 are clobbered, as in the ROM.
 *
 * ROM: 0x800B8650 (448 bytes)
 * Native: the 56-byte frame buffer is a local array (nat_frame_local); the names and the label strings are `const u8 *` of the language table (native/nat_str.h, passed on as addresses to the callees that
 * still take them); the slot flags are video_options_slot_active[], the layout is video_options.name_box_*. The fixed labels at 0x80122684 / 0x80122688 and the format at 0x8012267C are ROM strings
 * handed on as their addresses.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"
s16 pp_text_line_height(void);
s32 pp_text_font_set(s32 selection);

void pp_video_options_names_layout(void);

static u32 name_width(u32 addr) { return (u32)text_width(addr, (u32)-1); }

void pp_video_options_names_layout(void)
{
    u8 buf[0x38];
    u32 buf_addr;
    u32 n = 0, wname = 0, wlabel = 0;
    s32 i;

    memset(buf, 0, sizeof buf);
    buf_addr = nat_frame_local(buf, sizeof buf, 0x38, 0);
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    for (i = 0; i < 4; i++) {
        u32 v;
        u32 name;
        if (video_options_slot_active[i].active != 1)
            continue;
        n++;
        name = nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x52) * 4u + (u32)i * 4u));
        v = name_width(name);
        if (wname < v) {
            name = nat_map_n64(nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x52) * 4u + (u32)i * 4u));
            wname = name_width(name);
        }
        if (i == 2) {
            u32 e = (u32)nat_be16(lang_text.header, 0x54) * 4u;
            pp_call_v(0x800B4360u, "iiii", "text_sprintf", 4, pp_ai(buf_addr), pp_ai(0x8012267Cu),
                      pp_ai(nat_be32(lang_text.strings, e)), pp_ai(nat_be32(lang_text.strings, e + 4)));
            v = name_width(buf_addr);
            if (wlabel < v) wlabel = name_width(buf_addr);
        } else {
            v = name_width(0x80122684u);
            if (wlabel < v) wlabel = name_width(0x80122688u);
        }
    }
    video_options.name_box_width = wname + wlabel + 10;
    {
        u32 v = (u32)(s16)pp_text_line_height();
        s32 w, x;

        video_options.name_box_height = v * n;
        w = (s32)video_options.name_box_width;
        x = 160 - w / 2;
        video_options.name_box_x = x;
        video_options.name_box_label_x = (u32)x + wname + 5;
    }
    nat_local_release(buf);
}

PPRet pp_thunk_video_options_names_layout(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_names_layout();
    return r;
}
const PPPortInfo pp_info_video_options_names_layout = { "video_options_names_layout", 0x800B8650u, "", 'v', 32, pp_thunk_video_options_names_layout, 'o' };

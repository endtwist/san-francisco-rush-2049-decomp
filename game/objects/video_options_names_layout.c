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
 * Native: the 56-byte frame buffer is a local array; the names and the label strings are `const u8 *` of the language table (native/nat_str.h) handed to
 * pp_text_width and pp_text_sprintf (direct calls); the slot flags are video_options_slot_active[], the layout is video_options.name_box_*. The fixed labels
 * at 0x80122684 / 0x80122688 and the format at 0x8012267C are C string constants.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_str.h"
#include "render/rdl_text.h"
#include "frontend/text_native.h"
s16 pp_text_line_height(void);
s32 pp_text_font_set(s32 selection);
s32 pp_text_sprintf(u8 *dst, const u8 *fmt, const RdlArg *args);

void pp_video_options_names_layout(void);

/* ROM strings: the label format at 0x8012267C and the two label strings at 0x80122684 / 0x80122688 */
static const u8 label_format[] = "%s  %s";
static const u8 label_text_a[] = "000";
static const u8 label_text_b[] = "000";

static u32 name_width(const u8 *str) { return (u32)pp_text_width(str, -1); }

void pp_video_options_names_layout(void)
{
    u8 buf[0x38];
    u32 n = 0, wname = 0, wlabel = 0;
    s32 i;

    memset(buf, 0, sizeof buf);
    nat_text_lock_take();
    pp_text_font_set(11);
    nat_text_lock_give();
    for (i = 0; i < 4; i++) {
        u32 v;
        const u8 *name;
        if (video_options_slot_active[i].active != 1)
            continue;
        n++;
        name = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x52) * 4u + (u32)i * 4u);
        v = name_width(name);
        if (wname < v) {
            name = nat_str_entry(lang_text.strings, (u32)nat_be16(lang_text.header, 0x52) * 4u + (u32)i * 4u);
            wname = name_width(name);
        }
        if (i == 2) {
            u32 e = (u32)nat_be16(lang_text.header, 0x54) * 4u;
            RdlArg args[3];

            args[0].k = 'p'; args[0].v.p = nat_str_entry(lang_text.strings, e);
            args[1].k = 'p'; args[1].v.p = nat_str_entry(lang_text.strings, e + 4);
            args[2].k = 0;
            pp_text_sprintf(buf, label_format, args);
            v = name_width(buf);
            if (wlabel < v) wlabel = name_width(buf);
        } else {
            v = name_width(label_text_a);
            if (wlabel < v) wlabel = name_width(label_text_b);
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
}

PPRet pp_thunk_video_options_names_layout(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_names_layout();
    return r;
}
const PPPortInfo pp_info_video_options_names_layout = { "video_options_names_layout", 0x800B8650u, "", 'v', 32, pp_thunk_video_options_names_layout, 'o' };

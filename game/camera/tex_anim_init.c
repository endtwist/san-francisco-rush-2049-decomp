/*
 * tex_anim_init — prepares the track's texture animation tables.
 *
 * Skipped when HUD flag 8 of 0x801174B4 is set without 0x80156994. For the
 * scroll and palette rows of the current track (20-byte rows at
 * 0x8011A840[track]) it sets each timer to 1/30 and resolves the row's resource
 * (a texture for kinds 9 and up, otherwise a bank). For the flipbook sequences
 * (0x8011A31C[track], 20 bytes each) it resolves each item's texture, stores its
 * image or display list in the item's output, and resets the sequence timer
 * and frame counters.
 *
 * ROM: 0x800BDAA8 (744 bytes)
 *
 * Native: the table words are the addresses of the track data's TexAnimRow / TexSequence lists (the lists end at a row with no name / a sequence with
 * no frames; every element is made at its address with nat_obj_at), the items TexItem records. The resource lookups (pp_MBOX_FindTexture_Err, res_palette_find) are direct calls (the id goes to a local); the resource entries they return are
 * bank data outside the model, whose words (bank +20, data +24, flags +28) are read through nat_peek_u32. tex_dl_image_get is a direct call on the commands of the entry's display list.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/nat_stage.h"
#include "native/types.h"
#include "native/nat.h"
#include "render/thunk_words.h"

void pp_tex_anim_init(void);
void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
u32 tex_dl_image_get(const u8 *dl);     /* render/tex_dl_image_get.c */

#define ROW_SIZE 20u
#define SEQ_SIZE 20u
#define ITEM_SIZE 12u

static TexAnimRow *row_at(u32 first, s32 k)
{
    return (TexAnimRow *)nat_obj_at(NAT_SID_TexAnimRow, first + (u32)k * ROW_SIZE);
}

static TexSequence *seq_at(u32 first, s32 k)
{
    return (TexSequence *)nat_obj_at(NAT_SID_TexSequence, first + (u32)k * SEQ_SIZE);
}

static TexItem *item_at(const TexSequence *seq, s32 i)
{
    return (TexItem *)nat_obj_at(NAT_SID_TexItem, nat_map_n64(seq->items) + (u32)i * ITEM_SIZE);
}

/* the texture entry named by `name`, looked up in banks 0 .. lang - 1 (the id goes to the frame word the original named) */
static u32 find_texture(u32 name)
{
    s16 id;     /* the id the lookup stores; the original wrote it to its frame and never read it */

    return nat_map_n64(pp_MBOX_FindTexture_Err((const char *)nat_ptr(name), &id, 0, (s8)(lang.unk_0_0 - 1), 1));
}

/* tex_anim_init @ 0x800BDAA8 */
void pp_tex_anim_init(void)
{
    u32 first_row;
    u32 first_seq;
    u32 resource;
    s32 i, k;

    if ((gstate & 8) && !unk_80156994)
        return;
    first_row = tex_anim_table[nat_idx(track_index, 38)].row;
    if (first_row) {
        for (k = 0; row_at(first_row, k)->name; k++) {
            TexAnimRow *row = row_at(first_row, k);

            row->time = 0.0333333f;
            if (row->kind >= 9) {
                row->data = nat_peek_u32(find_texture(row->name) + 24);
            } else {
                u16 id;

                /* the palette entry is bank data outside the model: its address is what the lookup returns */
                resource = nat_map_n64(pp_res_palette_find((const char *)nat_ptr(row->name), &id, 0, (s8)(lang.unk_0_0 - 1)));
                if (resource)
                    row->data = nat_peek_u32(resource + 20);
            }
        }
    }
    if (no_hud)
        return;
    first_seq = tex_flipbook_table[nat_idx(track_index, 315)].sequence;
    if (!first_seq)
        return;
    for (k = 0; seq_at(first_seq, k)->count; k++) {
        TexSequence *seq = seq_at(first_seq, k);

        for (i = 0; i < seq->count; i++) {
            TexItem *item = item_at(seq, i);

            if (unk_80156994 || track_index >= 6) {
                item->resource = find_texture(item->name);
            } else if (!unk_80156994 && track_index >= 0 && track_index < 6 && nat_map_n64(seq->items) != 0x8011905Cu) {
                item->resource = find_texture(item->name);
            } else {
                continue;
            }
            resource = item->resource;
            if (nat_peek_u32(resource + 28) & 134217728)
                item->output = nat_peek_u32(resource + 24);
            else {
                ThunkBytes list;    /* the display list of the bank entry: the commands up to the first image command or the end */

                item->output = tex_dl_image_get(thunk_dl_load(&list, nat_peek_u32(resource + 24), 8192, 1, 0));
                thunk_bytes_store(&list);
            }
            seq->time = seq->default_time;
            seq->current = seq->maximum;
        }
    }
}

PPRet pp_thunk_tex_anim_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tex_anim_init();
    return r;
}
const PPPortInfo pp_info_tex_anim_init = { "tex_anim_init", 0x800BDAA8u, "", 'v', 32, pp_thunk_tex_anim_init, 'g' };

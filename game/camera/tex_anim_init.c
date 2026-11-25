/*
 * tex_anim_init — prepares the track's texture animation tables.
 *
 * Skipped when HUD flag 8 of gstate is set without expansion_pak. For the scroll and palette rows of the current track (tex_anim_table[track],
 * 20-byte rows) it sets each timer to 1/30 and resolves the row's resource (a texture for kinds 9 and up, otherwise a bank). For the flipbook
 * sequences (tex_flipbook_table[track]) it resolves each item's texture, stores its image or display list in the item's output, and resets the
 * sequence timer and frame counters.
 *
 * The tables are the typed records (TexAnimRow, TexSequence, TexItem). The resource lookups are direct calls; the entries
 * they return are the loaders' records (NlTexture, NlPalette): a row's data word and an item's output are the addresses of the entry's image
 * pointer and palette colours, as the original read them from the entry. tex_dl_image_get is a direct call on the commands of the entry's
 * display list.
 *
 * ROM: 0x800BDAA8 (744 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "render/thunk_words.h"
#include "native/loaders/nl_objs.h"

void *pp_res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
u32 tex_dl_image_get(const u8 *dl);     /* render/tex_dl_image_get.c */

/* the track's rows and sequences are records of the game's data, each the typed object at its address (the same object every time) */
#define TEX_ANIM_ROW_N64 20u
#define TEX_SEQUENCE_N64 20u
#define TEX_ITEM_N64 12u

/* row k of the list at `first` */
static inline TexAnimRow *tex_anim_row(u32 first, s32 k)
{
    return (TexAnimRow *)nat_obj_at(NAT_SID_TexAnimRow, first + (u32)k * TEX_ANIM_ROW_N64);
}

/* sequence k of the list at `first` */
static inline TexSequence *tex_sequence(u32 first, s32 k)
{
    return (TexSequence *)nat_obj_at(NAT_SID_TexSequence, first + (u32)k * TEX_SEQUENCE_N64);
}

/* item i of a sequence */
static inline TexItem *tex_sequence_item(const TexSequence *seq, s32 i)
{
    return (TexItem *)nat_obj_at(NAT_SID_TexItem, nat_map_n64(seq->items) + (u32)i * TEX_ITEM_N64);
}

/* the name of a row or an item: the string bytes of the track data its pointer names */
static const char *name_string(const u8 *name)
{
    return (const char *)name;
}

/* the texture entry named by `name`, looked up in banks 0 .. lang - 1 (the id goes to the frame word the original named); NULL when there is none */
static const NlTexture *find_texture(const char *name)
{
    s16 id;     /* the id the lookup stores; the original wrote it to its frame and never read it */

    return (const NlTexture *)pp_MBOX_FindTexture_Err(name, &id, 0, (s8)(lang.language - 1), 1);
}

/* the address word of a host pointer of a loader record (0 for NULL) */
static u32 address_of(const void *p)
{
    return p != NULL ? nat_map_n64(p) : 0u;
}

/* the image word of a texture entry (its texels, or the display list of a display-list texture) and its flags; an absent entry reads the words at
 * its offsets from the address 0 */
static u32 texture_image(const NlTexture *entry)
{
    return entry != NULL ? address_of(entry->image) : nat_peek_u32(24u);
}

static u32 texture_flags(const NlTexture *entry)
{
    return entry != NULL ? entry->flags : nat_peek_u32(28u);
}

void pp_tex_anim_init(void)
{
    u32 first_row;
    u32 first_seq;
    s32 i, k;

    if ((gstate & 8) && !expansion_pak)
        return;
    first_row = tex_anim_table[nat_idx(track_index, 38)].row;
    if (first_row) {
        for (k = 0; tex_anim_row(first_row, k)->name; k++) {
            TexAnimRow *row = tex_anim_row(first_row, k);

            row->time = 0.0333333f;
            if (row->kind >= 9) {
                row->data = texture_image(find_texture(name_string(row->name)));
            } else {
                u16 id;
                const NlPalette *palette = (const NlPalette *)pp_res_palette_find(name_string(row->name), &id, 0, (s8)(lang.language - 1));

                if (palette != NULL)
                    row->data = address_of(palette->colors);
            }
        }
    }
    if (no_hud)
        return;
    first_seq = tex_flipbook_table[nat_idx(track_index, 315)].sequence;
    if (!first_seq)
        return;
    for (k = 0; tex_sequence(first_seq, k)->count; k++) {
        TexSequence *seq = tex_sequence(first_seq, k);

        for (i = 0; i < seq->count; i++) {
            TexItem *item = tex_sequence_item(seq, i);
            const NlTexture *entry;

            if (expansion_pak || track_index >= 6) {
                entry = find_texture(name_string(item->name));
            } else if (!expansion_pak && track_index >= 0 && track_index < 6 && nat_map_n64(seq->items) != nat_map_n64(&static_flipbook_frames[0])) {
                entry = find_texture(name_string(item->name));
            } else {
                continue;
            }
            item->resource = entry != NULL ? nat_map_n64(entry) : 0u;
            if (texture_flags(entry) & 134217728)
                item->output = texture_image(entry);
            else {
                ThunkBytes list;    /* the display list of the bank entry: the commands up to the first image command or the end */

                item->output = tex_dl_image_get(thunk_dl_load(&list, texture_image(entry), 8192, 1, 0));
                thunk_bytes_store(&list);
            }
            seq->time = seq->default_time;
            seq->current = seq->maximum;
        }
    }
}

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
 * display list: an item's output (TexFrame, nat_tex_frame.h) is the image of a flipbook-image texture or the set-image word of the list.
 *
 * ROM: 0x800BDAA8 (744 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/loaders/nl_objs.h"
#include "native/nat_gbi.h"

void *res_palette_find(const char *name, u16 *out, s8 lo, s8 hi);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
u32 tex_dl_image_get(const u8 *dl);     /* render/tex_dl_image_get.c: the set-image word of a texture's display list */


/* item i of a sequence (the items are an array of the track's item tables, tex_flipbook_items_lo / _hi or static_flipbook_frames) */
static inline TexItem *tex_sequence_item(const TexSequence *seq, s32 i)
{
    return &seq->items[i];
}

/* the name of a row or an item: the string bytes of the track data its pointer names */
static const char *name_string(const u8 *name)
{
    return (const char *)name;
}

/* the texture entry named by `name`, looked up in banks 0 .. lang - 1 (the id goes to the frame word the original named); NULL when there is none */
static NlTexture *find_texture(const char *name)
{
    s16 id;     /* the id the lookup stores; the original wrote it to its frame and never read it */

    return (NlTexture *)pp_MBOX_FindTexture_Err(name, &id, 0, (s8)(lang.language - 1), 1);
}

/* An absent entry is read at its offsets from address 0 (the image word at +0x18, the flags at +0x1C): the console's first 16 bytes are the
 * exception vector (four instructions) and the words at 0x18 and 0x1C are 0 in every recorded session. */
#define ABSENT_ENTRY_IMAGE_WORD 0u
#define ABSENT_ENTRY_FLAGS 0u
/* The flags of an absent entry have no image bit, so the original reads its image word (0) as a display list: tex_dl_image_get walks the console's memory
 * from address 0 in 8-byte steps for a 0xFD (set image) or 0xDF (end) byte. Below 0x400 lie the exception vectors and the OS globals, none with such
 * a byte at a step; from 0x400 the boot segment's code (ROM 0x1000 on, which IPL3 copies there). The first hit is the 0xDF of the instruction
 * DFAE0000 (ld t6, 0(sp)) at 0x80009BD0, so the walk returns its "no image" value. Origin: the walk run over the ROM's
 * boot segment with the low 0x400 bytes of 211 recorded native images (every session, every frame: the same result). */
#define ABSENT_ENTRY_DL_IMAGE TEX_FRAME_NO_IMAGE

/* the image of a texture entry (its texels, or the display list of a display-list texture) and its flags */
static const u8 *texture_image(const NlTexture *entry)
{
    return entry != NULL ? entry->image : NULL;   /* an absent entry: the image word ABSENT_ENTRY_IMAGE_WORD, no image */
}

static u32 texture_flags(const NlTexture *entry)
{
    return entry != NULL ? entry->flags : ABSENT_ENTRY_FLAGS;
}

void pp_tex_anim_init(void)
{
    TexAnimRow *rows;
    TexSequence *sequences;
    s32 i, k;

    if ((gstate & 8) && !expansion_pak)
        return;
    rows = tex_anim_table[nat_idx(track_index, 19)].row;
    if (rows != NULL) {
        for (k = 0; rows[k].name; k++) {
            TexAnimRow *row = &rows[k];

            row->time = 0.0333333f;
            if (row->kind >= 9) {
                row->data = texture_image(find_texture(name_string(row->name)));
            } else {
                u16 id;
                const NlPalette *palette = (const NlPalette *)res_palette_find(name_string(row->name), &id, 0, (s8)(lang.language - 1));

                if (palette != NULL)
                    row->data = palette->colors;
            }
        }
    }
    if (no_hud)
        return;
    sequences = tex_flipbook_table[nat_idx(track_index, 19)].sequence;
    if (sequences == NULL)
        return;
    for (k = 0; sequences[k].count; k++) {
        TexSequence *seq = &sequences[k];

        for (i = 0; i < seq->count; i++) {
            TexItem *item = tex_sequence_item(seq, i);
            NlTexture *entry;

            if (expansion_pak || track_index >= 6) {
                entry = find_texture(name_string(item->name));
            } else if (!expansion_pak && track_index >= 0 && track_index < 6 && seq->items != &static_flipbook_frames[0]) {
                entry = find_texture(name_string(item->name));
            } else {
                continue;
            }
            item->resource = entry;
            if (texture_flags(entry) & TEX_FRAME_IMAGE_FLAG)
                item->output = (TexFrame){ 0, texture_image(entry) };
            else if (entry != NULL)
                item->output = (TexFrame){ tex_dl_image_get(entry->image), NULL };   /* the set-image word of the entry's display list */
            else
                item->output = (TexFrame){ ABSENT_ENTRY_DL_IMAGE, NULL };   /* an absent entry: what the original's walk of the console's memory from 0 finds */
            seq->time = seq->default_time;
            seq->current = seq->maximum;
        }
    }
}

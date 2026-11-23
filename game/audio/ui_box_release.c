/*
 * ui_box_release — releases the blits of one UI box record.
 *
 * Does nothing for a null pointer or when the record's active flag is zero. Otherwise removes the five blits of the box (RemoveBlit; handles
 * that are NULL are skipped, the others are cleared) and clears the active flag. The record is an entry of the table ui_boxes.
 *
 * ROM: 0x800DC720 (116 bytes)
 */
#include "native/types.h"
#include "hud/blit_native.h"

void pp_ui_box_release(UiBox *box);


void pp_ui_box_release(UiBox *box)
{
    s32 i;
    if (box != NULL && box->active != 0) {
        for (i = 0; i < 5; i++) {
            if (box->parts[i] != NULL) {
                RemoveBlit(box->parts[i]);
                box->parts[i] = NULL;
            }
        }
        box->active = 0;
    }
}

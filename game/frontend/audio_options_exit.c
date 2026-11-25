/*
 * audio_options_exit — tears down the race-setup page.
 *
 * Sends sound command 1 and, when the page is open, frees the scene node of each of its twelve records, clears the sound handles and, outside the front-end states, the
 * box; clears the open flag and removes the page's blit (RemoveBlit) and ambient sounds.
 *
 * Native: the command is a SndCmdSlot taken from the sound command pool; the page's records are audio_options_row_data[0..11]; the page's blit is the typed
 * pointer audio_options.blit. The command lock and the sound thread's queue are
 * platform calls.
 *
 * ROM: 0x800D6698 (296 bytes)
 *
 */
#include "native/nat_bounds.h"
#include "native/nat_locks.h"

SndCmdSlot *pp_snd_cmd_alloc(void);
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);
void pp_ui_boxes_release_all(s32 all);
void RemoveBlit(Blit *blit);
void pp_view_frame_quads_free(void);

#define PAGE_ROWS 12
#define HANDLE_NONE (-1)

/* the scene-node handle of row k of the page */
static s32 row_handle(s32 k)
{
    return NAT_AT(audio_options_row_data, k).handle;
}

static void row_handle_clear(s32 k)
{
    NAT_AT(audio_options_row_data, k).handle = HANDLE_NONE;
}

void pp_audio_options_exit(void)
{
    SndCmdSlot *cmd;
    s32 k;

    nat_snd_lock_take();
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 1;
    nat_snd_lock_release();
    nat_snd_cmd_send(cmd);
    if (audio_options.open != 0) {
        for (k = 0; k < PAGE_ROWS; k++) {
            s32 handle = row_handle(k);

            if (handle != HANDLE_NONE) {
                scene_node_free((s16)handle, 0, 0);
                row_handle_clear(k);
            }
        }
        audio_options.rows_built = 0;
        if (!(gstate & 0x7C03FFFEu)) {
            pp_ui_boxes_release_all(0);
            audio_options.title_box = 0;
        }
        if (audio_options.blit != NULL) {
            RemoveBlit(audio_options.blit);
            audio_options.blit = NULL;
        }
        pp_view_frame_quads_free();
        audio_options.boxes_created = 0;
        audio_options.open = 0;
    }
}

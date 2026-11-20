/*
 * audio_options_exit — tears down the race-setup page.
 *
 * Sends sound command 1 and, when the page is open (byte 0x8011062C), frees the scene node of each of its records (0x801102B4..0x801105B4, 64 bytes each), clears the sound handles and the box (0x80110648) outside the
 * front-end states, clears the open flag and removes the page's blit (RemoveBlit) and ambient sounds.
 *
 * Native: the command is a SndCmdSlot taken from the sound command pool; the page's twelve records are arr_801102B4[0..7] and, where the model keeps
 * audio_options and unk_801104B8, rows 8 to 11 (row_handle below); the page's blit is the typed pointer audio_options.blit. The queue operations
 * (the command lock 0x80142728 and the sound thread's queue 0x801427A8) are platform calls and keep their queue addresses; every other callee is
 * the native function, called directly; scene_node_free makes registry calls of its own (the node searches) and the page's blit is a record the harness holds as a token, so both are replayed under the harness too
 * (a callee called directly cannot make registry calls: its calls are not in the log of the caller) and is the direct call in the end state.
 *
 * ROM: 0x800D6698 (296 bytes)
 *
 * dc-direct: 0x80091B00=audio/snd_cmd_alloc.c, 0x800B45BC=audio/ui_boxes_release_all.c, 0x800B557C=audio/view_frame_quads_free.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef audio_options_exit        /* rom_calls.h: the registry call of this function */
#undef snd_cmd_alloc             /* the converted functions, called directly */
#undef ui_boxes_release_all
#undef view_frame_quads_free

SndCmdSlot *pp_snd_cmd_alloc(void);
void (scene_node_free)(s16 index, s32 free_children, s32 free_siblings);
void pp_ui_boxes_release_all(s32 all);
void (RemoveBlit)(Blit *blit);
void pp_view_frame_quads_free(void);
void pp_audio_options_exit(void);

#define PAGE_ROWS 12
#define HANDLE_NONE (-1)

/* The scene-node handle word of row k of the page (+4 of the row's 64 bytes). Rows 0 to 7 are arr_801102B4[k].handle. Rows 8 to 11 start where the
 * model's audio_options (0x801104BA) begins, so the model holds their word in two places: the high half in unk_801104B8 and the low half in
 * audio_options (row 10's whole word is unk_801104B8.unk_80). */
static s32 row_handle(s32 k)
{
    switch (k) {
    case 8:
        return (s32)(((u32)unk_801104B8.unk_0 << 16) | (u16)audio_options.rows_8_node);
    case 9:
        return (s32)(((u32)unk_801104B8.unk_40 << 16) | (u16)audio_options.rows_9_node);
    case 10:
        return unk_801104B8.unk_80;
    case 11:
        return (s32)(((u32)unk_801104B8.unk_C0 << 16) | (u16)audio_options.rows_11_node);
    default:
        return NAT_AT(arr_801102B4, k).handle;
    }
}

static void row_handle_clear(s32 k)
{
    switch (k) {
    case 8:
        unk_801104B8.unk_0 = 0xFFFF;
        audio_options.rows_8_node = -1;
        break;
    case 9:
        unk_801104B8.unk_40 = 0xFFFF;
        audio_options.rows_9_node = -1;
        break;
    case 10:
        unk_801104B8.unk_80 = HANDLE_NONE;
        break;
    case 11:
        unk_801104B8.unk_C0 = 0xFFFF;
        audio_options.rows_11_node = -1;
        break;
    default:
        NAT_AT(arr_801102B4, k).handle = HANDLE_NONE;
        break;
    }
}

/* audio_options_exit @ 0x800D6698 */
void pp_audio_options_exit(void)
{
    SndCmdSlot *cmd;
    s32 k;

    rom_osRecvMesg(0x80142728u, 0, 1);
    cmd = pp_snd_cmd_alloc();
    cmd->kind = 1;
    rom_osSendMesg(0x80142728u, 0, 0);
    rom_osSendMesg(0x801427A8u, nat_map_n64(cmd), 0);
    if (audio_options.open != 0) {
        for (k = 0; k < PAGE_ROWS; k++) {
            s32 handle = row_handle(k);

            if (handle != HANDLE_NONE) {
                NAT_CALL(scene_node_free((s16)handle, 0, 0),(scene_node_free)((s16)handle, 0, 0));
                row_handle_clear(k);
            }
        }
        audio_options.rows_built = 0;
        if (!(gstate & 0x7C03FFFEu)) {
            pp_ui_boxes_release_all(0);
            audio_options.title_box = 0;
        }
        if (audio_options.blit != NULL) {
            NAT_CALL(RemoveBlit(nat_map_n64(audio_options.blit)), (RemoveBlit)(audio_options.blit));
            audio_options.blit = NULL;
        }
        pp_view_frame_quads_free();
        audio_options.boxes_created = 0;
        audio_options.open = 0;
    }
}

PPRet pp_thunk_audio_options_exit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_exit();
    return r;
}
const PPPortInfo pp_info_audio_options_exit = { "audio_options_exit", 0x800D6698u, "", 'v', 32, pp_thunk_audio_options_exit, 'o' };

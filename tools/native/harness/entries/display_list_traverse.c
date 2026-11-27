/*
 * display_list_traverse -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The registry form passes the address word of the list (the original's a0); the native function walks a DlView, a window on the list's words in
 * the memory view (render/dl_view.h). The entry opens the window at that word (dl_view_open_n64: the bytes gfx_object_at names for it), runs the
 * walk and closes the window, as the native callers do (res_models_mirror_apply.c). The command handler: dl_tri_winding_flip for its code
 * address (the one handler a caller passes, res_models_mirror_apply; a parameter, not a state member, so the callback table does not list it),
 * else the native function the callback table lists for the word (dc_arg_fn); none for 0.
 */
typedef s32 (*DcDlCommandFn)(u8 *command);
void display_list_traverse(DlView *list, u32 match, u32 replace, s32 flags, DcDlCommandFn cb);
s32 dl_tri_winding_flip(u8 *command);       /* render/dl_tri_winding_flip.c (the dc-direct callee of display_list_traverse.c) */

#define DL_TRI_WINDING_FLIP_ROM 0x8008AD6Cu     /* ROM: dl_tri_winding_flip */

static DcDlCommandFn dc_dl_handler(u32 word)
{
    DcDlCommandFn f;

    if (word == 0)
        return NULL;
    if (word == DL_TRI_WINDING_FLIP_ROM)
        return dl_tri_winding_flip;
    f = (DcDlCommandFn)dc_arg_fn(word);
    if (f == NULL)
        pp_fault("display_list_traverse: a command handler outside the known set", word);
    return f;
}

static PPRet dc_thunk_display_list_traverse(const PPArg *a)
{
    PPRet r;
    DlView list;

    memset(&r, 0, sizeof r);
    dc_begin();
    dl_view_open_n64(&list, a[0].v.i);
    display_list_traverse(&list, a[1].v.i, a[2].v.i, (s32)a[3].v.i, dc_dl_handler(a[4].v.i));
    dl_view_close(&list);
    dc_end();
    return r;
}
const PPPortInfo dc_info_display_list_traverse = { "display_list_traverse", 0x800963E8u, "iiiii", 'v', 32, dc_thunk_display_list_traverse, 'g' };

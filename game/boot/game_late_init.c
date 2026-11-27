/*
 * game_late_init — late game initialisation, run by the main thread after the scheduler is up.
 *
 * Sets up the heaps (pp_heap_system_init(50, 10)), saves the options, waits for the boot info word osTvType and runs viewport_setup with the TV
 * type and the screen size. It allocates the three 140832-byte buffers (one from the bottom of the heap, two from the top) and aligns them to
 * 64 bytes, fills the two task records in taskrec (command lists, kind 2, the buffers) and the display-list pointers (gfx_frame, gfxp), resets the
 * scene, the HUD object pool and the particle velocities, starts the voice manager (the graphics start-up), frees two held blocks outside the
 * expansion-memory case (the sound pools' list words keep naming their records: snd_pools.h), spawns the effects, resets the player state, sets the option defaults, starts the VI tick and creates the font mutex
 * once (font_lock_made).
 *
 * Native: the buffers and display-list blocks are RSP / hardware addresses (the heap hands out N64 addresses, the task records carry them as
 * 32-bit words), so they stay u32 constants and values; the pointers of the model (gfx_frame.block, gfxp, snd_buffers) are set through the
 * address map. The wait for the boot info word reads it through a volatile access (another thread writes it).
 *
 * ROM: 0x800EEA7C (820 bytes)
 */
#include "native/nat_host.h"
#include "native/nat_bits.h"
#include "native/nat_gfx3d.h"
#include "native/nat_heap.h"
#include "audio/snd_pools.h"
void *pp_heap_alloc(Heap *heap, u32 size);
void *pp_heap_alloc_top(Heap *heap, u32 size);
void pp_scene_reset(void);
void pp_view_records_reset_all(void);
void pp_profile_slots_init(void);
void pp_options_defaults_init(void);
void pp_input_and_ctrl_configs_reset(void);
void heap_free(void *payload, s32 tag);
void heap_block_use_count_adjust(void *payload, s32 decrement);
void hud_obj_pool_init(void);
void pp_player_state_set(s32 player, s32 value);
void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);
void pp_heap_system_init(u16 count, u16 a);
u32 bsp_vi_mode_index(void);   /* boot_spine.c */
void bsp_vi_tick_start(void);  /* boot_spine.c */
void voice_manager_start(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7);   /* boot_gfx.c: the voice manager start-up */

#define HEAP_COUNT 50
#define HEAP_ALIGN 10
#define FRAME_BUFFER_BYTES 140832
/* The two frame blocks (nat_gfx3d.h: frame_dl, a fixed area of the boot segment's .bss each) are the command lists of the two frame tasks
 * (taskrec[i].commands); the matrix cursor starts in the matrix area of the first. */
#define FRAME_MTX_OFFSET 1728u
#define FRAME_DL_OFFSET 40128u     /* the frame's display list starts this far into the block */
_Static_assert(FRAME_DL_OFFSET == GFX3D_CMD_OFFSET && FRAME_MTX_OFFSET == GFX3D_MTX_OFFSET, "the frame block's command and matrix areas");
#define TASK_KIND_VIEW 2
#define DEFAULT_FOV 90.0f

void pp_game_late_init(void);

/* the boot info word is written by another thread: read it afresh every time */
static u32 boot_info_word(void)
{
    return *(volatile u32 *)&osTvType;
}

/* free a sound buffer block under the sound lock */
static void sound_buffer_release(void *block)
{
    nat_heap_lock_take();
    heap_free(block, 0);
    nat_heap_lock_give();
}

/* ROM: 0x800EEA7C game_late_init */
void pp_game_late_init(void)
{
    void *buffer_a;
    void *buffer_b;
    void *buffer_c;

    pp_heap_system_init(HEAP_COUNT, HEAP_ALIGN);
    pp_profile_slots_init();
    video_tex_filter = 0;
    video_rgb_dither = 0;
    video_dither_filter = 0;
    video_divot = 0;
    /* the split-screen field of view word (what the decompiler spelled game_car[6].nav_seg_len); the u32 member is the one the serializer writes */
    fov_and_search_clock.fov_bits = nat_f32_bits(DEFAULT_FOV);
    while (!boot_info_word())
        {
        }
    pp_viewport_setup(boot_info_word(), bsp_vi_mode_index(), video.width, video.height);
    buffer_a = pp_heap_alloc(NULL, FRAME_BUFFER_BYTES);
    heap_block_use_count_adjust(buffer_a, 0);
    buffer_b = pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    heap_block_use_count_adjust(buffer_b, 0);
    buffer_c = pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    heap_block_use_count_adjust(buffer_c, 0);
    /* each buffer starts at the 64-byte boundary the original's (block + 32) & ~63 gives (heap_payload_align: the block's place in the heap) */
    gfx.dl_buffer = heap_payload_align(buffer_a, 32, 63);
    scene_misc_state.frame_buffer_0 = heap_payload_align(buffer_b, 32, 63);
    frame_buffer_1 = heap_payload_align(buffer_c, 32, 63);
    taskrec[1].next_framebuffer = frame_buffer_1;
    taskrec[0].commands = &frame_dl[0];
    taskrec[1].commands = &frame_dl[1];
    taskrec[0].reply_kind = TASK_KIND_VIEW;                  /* the kind of the message a finished frame task posts */
    taskrec[1].reply_kind = TASK_KIND_VIEW;
    taskrec[0].next_framebuffer = scene_misc_state.frame_buffer_0;
    gfx_frame.block = frame_dl[0].head;                       /* the frame block of task 0 */
    gfx_frame.mtx_cursor = (GuMtx *)&frame_dl[0].head[FRAME_MTX_OFFSET];
    gfxp = frame_dl[0].cmds;                                  /* its display list, FRAME_DL_OFFSET into the block */
    frame_dl_start = gfxp;
    pp_scene_reset();
    hud_obj_pool_init();
    pp_view_records_reset_all();
    voice_manager_start(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
    if (!expansion_pak)
        {
            SndPoolWords pool_words;

            snd_pool_words_save(&pool_words);
            if (snd_buffers.listener != NULL)
                {
                    sound_buffer_release(snd_buffers.listener);
                    snd_buffers.listener = NULL;
                }
            if (snd_buffers.voice_manager != NULL)
                {
                    sound_buffer_release(snd_buffers.voice_manager);
                    snd_buffers.voice_manager = NULL;
                }
            snd_pool_words_restore(&pool_words);   /* the lists keep naming the freed records (snd_pools.h) */
        }
    pp_input_and_ctrl_configs_reset();
    pp_player_state_set(-1, 0);
    pp_options_defaults_init();
    bsp_vi_tick_start();
    if (!font_lock_made)
        {
            font_lock_made = 1;
            (void)nat_text_lock();      /* the font lock exists, its token in it */
        }
    text.font = -1;
}

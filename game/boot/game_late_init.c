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
#include "audio/snd_pools.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
u32 pp_heap_alloc_top(Heap *heap, u32 size);
void pp_scene_reset(void);
void pp_view_records_reset_all(void);
void pp_profile_slots_init(void);
void pp_options_defaults_init(void);
void pp_input_and_ctrl_configs_reset(void);
void heap_free(void *payload, s32 tag);
void pp_heap_block_use_count_adjust(void *payload, s32 decrement);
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
#define FRAME_LIST_A 0x800586D0u   /* origin: command list of task 0, also the frame block at start (a fixed area of the boot segment's .bss) */
#define FRAME_LIST_B 0x8006A090u   /* origin: command list of task 1 */

/* The two frame blocks and the two vertex buffers are native objects (nat_gfx3d.h: frame_dl, vtx_buffer). The words the RSP reads name them at
 * their places in the original memory map: a block at its task record's command list (taskrec[i].commands), a vertex buffer in the vertex area.
 * Placing them there makes every address word the frame writes (the task's data pointer, the matrix cursor, the G_VTX / G_MOVEMEM / G_MTX words
 * of the head and the vertices) one fixed address of the object, the one the renderer reads the frame at. */
static void frame_blocks_place(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        nat_foreign_remove(&frame_dl[i]);
        nat_foreign_add(taskrec[i].commands, (u32)sizeof frame_dl[i], &frame_dl[i], (u32)sizeof frame_dl[i], 0, 0, "frame block");
        nat_foreign_remove(vtx_buffer[i]);
        nat_foreign_add(GFX3D_VTX_BASE + GFX3D_VTX_BYTES * (u32)i, GFX3D_VTX_BYTES, vtx_buffer[i], (u32)sizeof vtx_buffer[i], 0, 0, "vertex buffer");
    }
}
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
    u32 buffer_a;
    u32 buffer_b;
    u32 buffer_c;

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
    buffer_a = (u32)pp_heap_alloc(NULL, FRAME_BUFFER_BYTES);
    gfx.dl_buffer = buffer_a;
    pp_heap_block_use_count_adjust(nat_map_host(buffer_a), 0);
    buffer_b = (u32)pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    scene_misc_state.frame_buffer_0 = buffer_b;
    pp_heap_block_use_count_adjust(nat_map_host(buffer_b), 0);
    buffer_c = (u32)pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    frame_buffer_1 = buffer_c;
    pp_heap_block_use_count_adjust(nat_map_host(buffer_c), 0);
    gfx.dl_buffer = (gfx.dl_buffer + 32) & ~63u;
    scene_misc_state.frame_buffer_0 = (scene_misc_state.frame_buffer_0 + 32) & ~63u;
    frame_buffer_1 = (frame_buffer_1 + 32) & ~63u;
    taskrec[1].next_framebuffer = frame_buffer_1;
    taskrec[0].commands = FRAME_LIST_A;
    taskrec[1].commands = FRAME_LIST_B;
    frame_blocks_place();
    taskrec[0].reply_kind = TASK_KIND_VIEW;                  /* the kind of the message a finished frame task posts */
    taskrec[1].reply_kind = TASK_KIND_VIEW;
    taskrec[0].next_framebuffer = scene_misc_state.frame_buffer_0;
    gfx_frame.block = frame_dl[0].head;                       /* the frame block at FRAME_LIST_A (frame_blocks_place) */
    gfx_frame.mtx_cursor = FRAME_LIST_A + FRAME_MTX_OFFSET;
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

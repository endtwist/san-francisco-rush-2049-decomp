/*
 * game_late_init — late game initialisation, run by the main thread after the scheduler is up.
 *
 * Sets up the heaps (pp_heap_system_init(50, 10)), saves the options, waits for the boot info word
 * at 0x80000300 and runs viewport_setup with the TV type and the screen size. It allocates the
 * three 140832-byte buffers (one from the bottom of the heap, two from the top) and aligns
 * them to 64 bytes, fills the two task views at 0x80156BE0 (command lists 0x800586D0 and
 * 0x8006A090, kind 2, the buffers) and the display-list pointers at 0x8015B250, 0x8015B260 and
 * 0x801497C8, resets the scene, the HUD object pool and the particle velocities, starts the voice
 * manager (the graphics start-up), frees two held blocks outside the 0x80156994 case, spawns
 * the effects, resets the player state, sets the option defaults, starts the VI tick and creates
 * the font mutex 0x801461D0 once (byte 0x801147C0).
 *
 * Native: the buffers and display-list blocks are RSP / hardware addresses (the heap hands out N64
 * addresses, the task records carry them as 32-bit words), so they stay u32 constants and values;
 * the pointers of the model (gfx_frame.block, gfxp, snd_buffers) are set through the address map.
 * The wait for the boot info word reads it through a volatile access (another thread writes it).
 *
 * ROM: 0x800EEA7C (820 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "native/nat_bits.h"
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
void bg_gfx_init(u32 a0, u32 a1, u32 a2, u32 a3, u32 s4, f32 f5, f32 f6, u32 s7);   /* boot_gfx.c: the graphics start-up (ROM voice_manager_start) */

#define HEAP_COUNT 50
#define HEAP_ALIGN 10
#define FRAME_BUFFER_BYTES 140832
#define FRAME_LIST_A 0x800586D0u   /* command list of task 0, also the frame block at start */
#define FRAME_LIST_B 0x8006A090u   /* command list of task 1 */
#define FRAME_MTX_OFFSET 1728u
#define FRAME_DL_OFFSET 40128u     /* the frame's display list starts this far into the block */
#define TASK_KIND_VIEW 2
#define DEFAULT_FOV 90.0f

void pp_game_late_init(void);

/* the boot info word is written by another thread: read it afresh every time */
static u32 boot_info_word(void)
{
    return *(volatile u32 *)&unk_80000300;
}

/* free a sound buffer block under the sound lock */
static void sound_buffer_release(u32 block)
{
    nat_heap_lock_take();
    heap_free(nat_map_host(block), 0);
    nat_heap_lock_give();
}

/* game_late_init @ 0x800EEA7C */
void pp_game_late_init(void)
{
    u32 buffer_a;
    u32 buffer_b;
    u32 buffer_c;

    pp_heap_system_init(HEAP_COUNT, HEAP_ALIGN);
    pp_profile_slots_init();
    unk_8015F738 = 0;
    unk_80161380 = 0;
    unk_80161398 = 0;
    unk_801613A4 = 0;
    /* the split-screen field of view word (what the decompiler spelled game_car[6].nav_seg_len); the u32 member is the one the serializer writes */
    unk_80154188.unk_0 = nat_f32_bits(DEFAULT_FOV);
    while (!boot_info_word())
        {
        }
    pp_viewport_setup(boot_info_word(), bsp_vi_mode_index(), video.width, video.height);
    buffer_a = (u32)pp_heap_alloc(NULL, FRAME_BUFFER_BYTES);
    gfx.dl_buffer = buffer_a;
    pp_heap_block_use_count_adjust(nat_map_host(buffer_a), 0);
    buffer_b = (u32)pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    unk_80156CE0.unk_C = buffer_b;                          /* unk_80156CE0.unk_C */
    pp_heap_block_use_count_adjust(nat_map_host(buffer_b), 0);
    buffer_c = (u32)pp_heap_alloc_top(NULL, FRAME_BUFFER_BYTES);
    unk_80157240 = buffer_c;
    pp_heap_block_use_count_adjust(nat_map_host(buffer_c), 0);
    gfx.dl_buffer = (gfx.dl_buffer + 32) & ~63u;
    unk_80156CE0.unk_C = (unk_80156CE0.unk_C + 32) & ~63u;
    unk_80157240 = (unk_80157240 + 32) & ~63u;
    taskrec[1].next_framebuffer = unk_80157240;
    taskrec[0].commands = FRAME_LIST_A;
    taskrec[1].commands = FRAME_LIST_B;
    taskrec[0].reply_kind = TASK_KIND_VIEW;                  /* the kind of the message a finished frame task posts */
    taskrec[1].reply_kind = TASK_KIND_VIEW;
    taskrec[0].next_framebuffer = unk_80156CE0.unk_C;
    gfx_frame.block = nat_map_host(FRAME_LIST_A);
    gfx_frame.mtx_cursor = FRAME_LIST_A + FRAME_MTX_OFFSET;
    gfxp = nat_map_host(FRAME_LIST_A + FRAME_DL_OFFSET);
    frame_dl_start = gfxp;
    pp_scene_reset();
    hud_obj_pool_init();
    pp_view_records_reset_all();
    bg_gfx_init(32, 16, 16, 5, 64, 1.0f, 2.0e2f, 0);
    if (!unk_80156994)
        {
            if (snd_buffers.listener != NULL)
                {
                    sound_buffer_release(nat_map_n64(snd_buffers.listener));
                    snd_buffers.listener = NULL;
                }
            if (snd_buffers.voice_manager != NULL)
                {
                    sound_buffer_release(nat_map_n64(snd_buffers.voice_manager));
                    snd_buffers.voice_manager = NULL;
                }
        }
    pp_input_and_ctrl_configs_reset();
    pp_player_state_set(-1, 0);
    pp_options_defaults_init();
    bsp_vi_tick_start();
    if (!unk_801147C0)
        {
            unk_801147C0 = 1;
            (void)nat_text_lock();      /* the font lock exists, its token in it */
        }
    text.font = -1;
}

PPRet pp_thunk_game_late_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_game_late_init();
    return r;
}
const PPPortInfo pp_info_game_late_init = { "game_late_init", 0x800EEA7Cu, "", 'v', 32, pp_thunk_game_late_init, 'g' };

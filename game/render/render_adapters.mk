# hand/render_adapters.mk: hand-port sources hand/render_adapters.c (renderer
# lane, references/display-lists-and-textures.md) needs: the track lane's scenery mask (0x8009EBC0).
HAND_SRCS += $(GC)/track/trk_scenery_cull.c $(GC)/track/track_render.c $(GC)/track/track_mem.c $(GC)/render/rdl_text_sprintf.c $(GC)/render/rdl_text_printf.c

# hand/render_adapters.mk: hand-port sources hand/render_adapters.c (renderer
# lane, docs/065 sec. 16) needs: the track lane's scenery mask (0x8009EBC0).
HAND_SRCS += $(GC)/track/track_render.c $(GC)/track/track_mem.c

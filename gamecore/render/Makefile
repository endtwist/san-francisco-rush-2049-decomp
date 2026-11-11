# gamecore/render/Makefile — renderer lane phase 1 (docs/065).
#   make        -> $(BUILD)/librender.a + $(BUILD)/rdl_dump (tools/render)
# BUILD defaults to $(GC_BUILD_DIR)/render (GC_BUILD_DIR default /tmp/render-build).
HERE  := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
ROOT  := $(abspath $(HERE)/../..)
GC_BUILD_DIR ?= /tmp/render-build
BUILD ?= $(GC_BUILD_DIR)/render
CC    ?= cc
CFLAGS ?= -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-parameter -ffp-contract=off
SRCS  := $(HERE)/rdl_interp.c $(HERE)/rdl_tmem.c $(HERE)/rdl_obj.c $(HERE)/rdl_util.c $(HERE)/rdl_driver.c $(HERE)/rdl_pack.c $(HERE)/rdl_hostcull.c $(HERE)/rdl_blend.c
# gamecore/track (read-only, another lane): the decompiled LOD select, linked
# into the CLI only for --driver-check
TRK   := $(ROOT)/gamecore/track/track_render.c $(ROOT)/gamecore/track/track_mem.c
OBJS  := $(patsubst $(HERE)/%.c,$(BUILD)/%.o,$(SRCS))
TOOLS := $(ROOT)/tools/render

all: $(BUILD)/librender.a $(BUILD)/rdl_dump

# rdl_replay (docs/065 sec. 15): emission-time identity from the decompiled
# scene draw driver. Links the PRODUCTION ported library (gamecore/ported,
# read-only, built into $(GC_BUILD_DIR)/ported) + func_8009F058 from
# gamecore/wave2/loop (read-only) + the track lane's scenery-mask hand port.
PORTED  := $(ROOT)/gamecore/ported
PBUILD  := $(GC_BUILD_DIR)/ported
PLIB    := $(PBUILD)/libgamecore_ported.a
PHOST   := $(addprefix $(PBUILD)/host/,core/core.o core/os_shim.o physics/helpers.o physics/pa_flag_reset.o physics/pa_input_smooth.o physics/pa_pre_sub.o physics/physics_host.o)
PP_CFLAGS := -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore
W2_F058 := $(ROOT)/gamecore/wave2/loop/gen/func_8009F058.c

replay: $(BUILD)/rdl_replay

# The production lib carries the render hand adapters (gamecore/ported/hand/
# render_adapters.c: 0x8009EBC0 track scenery mask, 0x8010761C race clock) and
# gamecore/track via HAND_SRCS, so rdl_live / rdl_frame_oracle do not link $(TRK).
# rdl_live (docs/065 sec. 16): the ROM's per-frame gfx-task build (frame begin
# 0x800EDDC0, draw 0x800A04C4, end 0x800EDACC) through the production dispatch,
# byte-compared with the ROM's DL / 2D list / pool / OSTask in a dump.
live: $(BUILD)/rdl_live
$(BUILD)/rdl_live.o: $(HERE)/rdl_live.c $(HERE)/rdl_live.h $(PORTED)/rt/pp_rt.h
	@mkdir -p $(BUILD)
	$(CC) -O2 -g -std=gnu11 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter -I$(HERE) -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore -c -o $@ $<
$(BUILD)/rdl_live: $(TOOLS)/rdl_live.c $(BUILD)/rdl_live.o $(BUILD)/librender.a $(HERE)/rdl.h $(PLIB) $(PHOST)
	$(CC) -O2 -g -std=gnu11 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter -I$(HERE) -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore \
	    -o $@ $(TOOLS)/rdl_live.c $(BUILD)/rdl_live.o $(BUILD)/librender.a $(PLIB) $(PHOST) -lz -lm
# ported/Makefile does not know render_adapters.c #includes rdl_hud.c: drop
# the stale adapter object so the lib picks the edit up
$(PLIB) $(PHOST): FORCE
	@if [ -f $(PBUILD)/obj/hand/render_adapters.o ] && [ $(HERE)/rdl_hud.c -nt $(PBUILD)/obj/hand/render_adapters.o ]; then rm -f $(PBUILD)/obj/hand/render_adapters.o; fi
	@$(MAKE) -s -C $(PORTED) GC_BUILD_DIR=$(GC_BUILD_DIR) lib $(PHOST) >/dev/null
$(BUILD)/w2_func_8009F058.o: $(W2_F058) $(PORTED)/rt/pp_rt.h
	@mkdir -p $(BUILD)
	$(CC) $(PP_CFLAGS) -c -o $@ $<
$(BUILD)/rdl_replay: $(TOOLS)/rdl_replay.c $(BUILD)/w2_func_8009F058.o $(BUILD)/librender.a $(HERE)/rdl.h $(TRK) $(PLIB) $(PHOST)
	$(CC) -O2 -g -std=gnu11 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter -I$(HERE) -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore \
	    -o $@ $(TOOLS)/rdl_replay.c $(BUILD)/w2_func_8009F058.o $(TRK) $(BUILD)/librender.a $(PLIB) $(PHOST) -lz -lm
# rdl_frame_oracle (docs/065 sec. 16): ROM (mipsi, validation only) vs the
# production C chain for the whole frame build. mipsi is a validation tool and
# never part of the app.
oracle: $(BUILD)/rdl_frame_oracle
$(BUILD)/rdl_frame_oracle: $(TOOLS)/rdl_frame_oracle.c $(BUILD)/rdl_live.o $(BUILD)/librender.a $(HERE)/rdl.h $(PLIB) $(PHOST) $(PORTED)/rt/mipsi.c
	$(CC) -O2 -g -std=gnu11 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter -I$(HERE) -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore \
	    -o $@ $(TOOLS)/rdl_frame_oracle.c $(BUILD)/rdl_live.o $(PORTED)/rt/mipsi.c $(BUILD)/librender.a $(PLIB) $(PHOST) -lz -lm
FORCE:

$(BUILD)/%.o: $(HERE)/%.c $(HERE)/rdl.h $(HERE)/rdl_internal.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/librender.a: $(OBJS)
	rm -f $@ && ar rcs $@ $^

$(BUILD)/rdl_dump: $(TOOLS)/rdl_dump.c $(BUILD)/librender.a $(HERE)/rdl.h $(TRK)
	$(CC) $(CFLAGS) -Wno-sign-compare -I$(HERE) -o $@ $(TOOLS)/rdl_dump.c $(TRK) $(BUILD)/librender.a -lz -lm

# test_tmem (docs/061 P5): LOADTILE destination wrap vs a direct model of the RDP write order
tmemtest: $(BUILD)/test_tmem
$(BUILD)/test_tmem: $(TOOLS)/test_tmem.c $(BUILD)/librender.a $(HERE)/rdl.h $(HERE)/rdl_internal.h
	$(CC) $(CFLAGS) -Wno-sign-compare -I$(HERE) -o $@ $(TOOLS)/test_tmem.c $(BUILD)/librender.a -lm

# test_blend (docs/065 sec. 17): draw-time interpolation on archived live frame pairs
blendtest: $(BUILD)/test_blend
$(BUILD)/test_blend: $(TOOLS)/test_blend.c $(BUILD)/librender.a $(HERE)/rdl.h $(TRK)
	$(CC) $(CFLAGS) -Wno-sign-compare -I$(HERE) -o $@ $(TOOLS)/test_blend.c $(TRK) $(BUILD)/librender.a -lz -lm

# docs/061 P7: mid-point blend vs an independent double-precision reference.
# BLEND_SRC (optional): a (mutated) rdl_blend.c linked ahead of librender.a.
blendmid: $(BUILD)/test_blend_mid
$(BUILD)/test_blend_mid: $(TOOLS)/test_blend_mid.c $(BUILD)/librender.a $(HERE)/rdl.h $(TRK) FORCE
	$(CC) $(CFLAGS) -Wno-sign-compare -I$(HERE) -o $@ $(TOOLS)/test_blend_mid.c $(BLEND_SRC) $(TRK) $(BUILD)/librender.a -lz -lm

clean:
	rm -rf $(BUILD)
.PHONY: all clean replay live oracle tmemtest blendtest blendmid FORCE

# gamecore/render/Makefile — renderer lane phase 1 (docs/065).
#   make        -> $(BUILD)/librender.a + $(BUILD)/rdl_dump (tools/render)
# BUILD defaults to $(GC_BUILD_DIR)/render (GC_BUILD_DIR default /tmp/render-build).
HERE  := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
ROOT  := $(abspath $(HERE)/../..)
GC_BUILD_DIR ?= /tmp/render-build
BUILD ?= $(GC_BUILD_DIR)/render
CC    ?= cc
CFLAGS ?= -std=c11 -O2 -g -Wall -Wextra -Werror -Wno-unused-parameter -ffp-contract=off
SRCS  := $(HERE)/rdl_interp.c $(HERE)/rdl_tmem.c $(HERE)/rdl_obj.c $(HERE)/rdl_util.c $(HERE)/rdl_driver.c $(HERE)/rdl_pack.c $(HERE)/rdl_hostcull.c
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
$(PLIB) $(PHOST): FORCE
	@$(MAKE) -s -C $(PORTED) GC_BUILD_DIR=$(GC_BUILD_DIR) lib $(PHOST) >/dev/null
$(BUILD)/w2_func_8009F058.o: $(W2_F058) $(PORTED)/rt/pp_rt.h
	@mkdir -p $(BUILD)
	$(CC) $(PP_CFLAGS) -c -o $@ $<
$(BUILD)/rdl_replay: $(TOOLS)/rdl_replay.c $(BUILD)/w2_func_8009F058.o $(BUILD)/librender.a $(HERE)/rdl.h $(TRK) $(PLIB) $(PHOST)
	$(CC) -O2 -g -std=gnu11 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter -I$(HERE) -I$(PORTED)/rt -I$(ROOT)/gamecore/core -I$(ROOT)/gamecore \
	    -o $@ $(TOOLS)/rdl_replay.c $(BUILD)/w2_func_8009F058.o $(TRK) $(BUILD)/librender.a $(PLIB) $(PHOST) -lz -lm
FORCE:

$(BUILD)/%.o: $(HERE)/%.c $(HERE)/rdl.h $(HERE)/rdl_internal.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/librender.a: $(OBJS)
	rm -f $@ && ar rcs $@ $^

$(BUILD)/rdl_dump: $(TOOLS)/rdl_dump.c $(BUILD)/librender.a $(HERE)/rdl.h $(TRK)
	$(CC) $(CFLAGS) -Wno-sign-compare -I$(HERE) -o $@ $(TOOLS)/rdl_dump.c $(TRK) $(BUILD)/librender.a -lz -lm

clean:
	rm -rf $(BUILD)
.PHONY: all clean replay FORCE

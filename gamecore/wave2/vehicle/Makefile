# gamecore/wave2/vehicle/Makefile — wave-2 vehicle ports (behavioural-identity
# ports of non-matched game functions; see README.md).
#
#   make            -> $(BUILD)/libgamecore_w2_vehicle.a   PRODUCTION objects:
#                      chosen generated candidates + overrides + registry
#                      (no runtime: links against gamecore/ported's runtime)
#   make oracle     -> $(BUILD)/oracle   VALIDATION: the same objects + the
#                      wave-1 runtime (gamecore/ported/rt, compiled read-only
#                      from there) + rt/w2_oracle.c (wave-1 oracle + OS-stub
#                      case modes) + ROM-in-mipsi fallback
#   make clean
# Outputs go to $GC_BUILD_DIR/wave2-vehicle/final (default $TMPDIR/gamecore-build/...).

ROOT    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
GC      := $(abspath $(ROOT)/../..)
PRT     := $(GC)/ported/rt
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
GCB     := $(if $(GC_BUILD_DIR),$(GC_BUILD_DIR),$(TMPBASE)/gamecore-build)
BUILD   ?= $(GCB)/wave2-vehicle/final
CC      ?= cc
AR      ?= ar
# same flags as gamecore/ported (generated code needs gnu11, wrapping ints, no FMA)
PP_CFLAGS ?= -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w
PP_CFLAGS += -I$(PRT) -I$(GC)/core -I$(GC)
COV_CFLAGS ?=

include $(ROOT)/gen/sources.mk

OBJS     := $(patsubst %.c,$(BUILD)/obj/%.o,$(W2_SRCS))
LIB      := $(BUILD)/libgamecore_w2_vehicle.a
RT_SRCS  := $(ROOT)/rt/w2_oracle.c $(PRT)/mipsi.c $(PRT)/pp_fallback_rom.c $(PRT)/pp_registry.c \
            $(GC)/core/core.c $(GC)/core/os_shim.c $(ROOT)/rt/w2_hand_none.c
RT_OBJS  := $(patsubst %.c,$(BUILD)/rt/%.o,$(notdir $(RT_SRCS)))
vpath %.c $(sort $(dir $(RT_SRCS)))

.PHONY: all lib oracle clean list
all lib: $(LIB)

$(LIB): $(OBJS)
	@rm -f $@
	@$(AR) rcs $@ $(OBJS)
	@echo "built $@ ($(words $(OBJS)) objects)"

$(BUILD)/obj/%.o: $(ROOT)/%.c $(PRT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) $(COV_CFLAGS) -c $< -o $@

$(RT_OBJS): $(BUILD)/rt/%.o: %.c $(PRT)/pp_rt.h $(PRT)/mipsi.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@

oracle: $(BUILD)/oracle
$(BUILD)/oracle: $(OBJS) $(RT_OBJS)
	@$(CC) $(COV_CFLAGS) -o $@ $(OBJS) $(RT_OBJS) -lz -lm && echo "linked $@"

list:
	@for f in $(W2_SRCS); do echo "$$f"; done

clean:
	rm -rf $(BUILD)

# production port sources of this batch (absolute paths), one per line:
# read by tools/port/merge.py, which merges them into gamecore/ported's ONE
# production registry (docs/071). Same set as the `lib` archive.
.PHONY: list-ports
list-ports:
	@for f in $(W2_SRCS); do echo "$(ROOT)/$$f"; done

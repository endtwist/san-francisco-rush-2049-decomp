# game/tests/oracle_loop/Makefile — wave-2 batch `loop` (behavioural-identity ports).
#
#   make oracle  -> $(BUILD)/oracle   VALIDATION: our ports + our registry +
#                   the wave-1 runtime (game/runtime, read-only: mipsi,
#                   ROM fallback, pp_registry dispatch, oracle driver) + core
#   make lib     -> $(BUILD)/libgamecore_w2loop.a   our ports + registry only
#                   (production linkage is an integration decision)
# W2_SRCS comes from gen/sources.mk (tools/port2/loop/gen.py select). To build
# another source set (candidate selection), pass SRCDIR=dir W2_SRCS="a.c b.c ...".
ROOT    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
GC      := $(abspath $(ROOT)/../..)
PRT     := $(GC)/runtime
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
GCB     := $(if $(GC_BUILD_DIR),$(GC_BUILD_DIR),$(TMPBASE)/game-build)
BUILD   ?= $(GCB)/wave2-loop/main
SRCDIR  ?= $(GC)
CC      ?= cc
PP_CFLAGS ?= -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w
PP_CFLAGS += -I$(PRT) -I$(PRT)/test -I$(GC)/core -I$(GC)
HOST_CFLAGS ?= -O2 -std=c11 -ffp-contract=off -w -I$(PRT) -I$(GC)/core -I$(GC)

ifeq ($(origin W2_SRCS), undefined)
include $(ROOT)/sources.mk
endif
PORT_OBJS := $(patsubst %.c,$(BUILD)/obj/%.o,$(W2_SRCS))
RT_SRCS   := pp_registry.c pp_fallback_rom.c mipsi.c
RT_OBJS   := $(patsubst %.c,$(BUILD)/rt/%.o,$(RT_SRCS)) $(BUILD)/rt/w2_hand_stub.o $(BUILD)/rt/w2_oracle.o
CORE_OBJS := $(BUILD)/host/core.o
include $(GC)/tests/oracle_prodlibs.mk

.PHONY: oracle lib clean
oracle: $(BUILD)/oracle
lib: $(BUILD)/libgamecore_w2loop.a

$(BUILD)/obj/%.o: $(SRCDIR)/%.c $(PRT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/rt/%.o: $(PRT)/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
# the validation-only pieces (ROM fallback in the interpreter, the interpreter) are under runtime/test
$(BUILD)/rt/%.o: $(PRT)/test/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/rt/w2_hand_stub.o: $(ROOT)/rt/w2_hand_stub.c
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/host/%.o: $(GC)/core/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(HOST_CFLAGS) -c $< -o $@

$(BUILD)/oracle: $(PORT_OBJS) $(RT_OBJS) $(CORE_OBJS) | prod-libs
	@$(CC) -o $@ $(PORT_OBJS) $(RT_OBJS) $(CORE_OBJS) $(PROD_LINK) && echo "linked $@ ($(words $(PORT_OBJS)) objects)"
$(BUILD)/libgamecore_w2loop.a: $(PORT_OBJS)
	@rm -f $@ && ar rcs $@ $^ && echo "built $@"
clean:
	rm -rf $(BUILD)
$(BUILD)/rt/w2_oracle.o: $(ROOT)/rt/w2_oracle.c
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@

# production port sources of this batch (absolute paths), one per line:
# read by tools/port/merge.py, which merges them into gamecore/ported's ONE
# production registry. Same set as the `lib` archive.
.PHONY: list-ports
list-ports:
	@for f in $(W2_SRCS); do echo "$(SRCDIR)/$$f"; done

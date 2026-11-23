# game/tests/oracle_musyx/Makefile — wave-2 batch musyx (MusyX + game audio), behavioural-identity ports.
#   make oracle -> $(BUILD)/oracle : our ports + registry.c + the wave-1 validation runtime
#                  (rt/oracle_w2.c = wave-1 oracle + `entry` lines; game/runtime: mipsi, pp_registry, pp_fallback_rom; compiled
#                  read-only from that tree) + game/core + rt/hand_stub.c
#   make lib    -> $(BUILD)/libgamecore_w2_musyx.a : ports + registry only (no runtime; the
#                  integration links it with ported/rt and a fallback of its choice)
# Sources: sources.mk (tools/port2/musyx/finalize.py).
HERE    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
GC      := $(abspath $(HERE)/../..)
RT      := $(GC)/runtime
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
GCB     := $(if $(GC_BUILD_DIR),$(GC_BUILD_DIR),$(TMPBASE)/game-build)
BUILD   ?= $(GCB)/wave2-musyx/test
CC      ?= cc
PP_CFLAGS := -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w -I$(RT) -I$(RT)/test -I$(GC)/core -I$(GC)
HOST_CFLAGS := -O2 -std=c11 -ffp-contract=off -w -I$(RT) -I$(GC)/core -I$(GC)
# W2_SRCS: tree-relative (the batch's ports live in their subsystem directories; )
include $(HERE)/sources.mk
OBJS := $(patsubst %.c,$(BUILD)/obj/%.o,$(W2_SRCS))
VAL  := $(BUILD)/obj/rt/oracle_w2.o $(BUILD)/rt/mipsi.o $(BUILD)/rt/pp_registry.o $(BUILD)/rt/pp_fallback_rom.o \
        $(BUILD)/core/core.o $(BUILD)/obj/rt/hand_stub.o
include $(GC)/tests/oracle_prodlibs.mk
.PHONY: oracle lib clean
oracle: $(BUILD)/oracle
lib: $(BUILD)/libgamecore_w2_musyx.a
$(OBJS): $(BUILD)/obj/%.o: $(GC)/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/obj/rt/%.o: $(HERE)/rt/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/rt/%.o: $(RT)/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
# the validation-only pieces (ROM fallback in the interpreter, the interpreter) are under runtime/test
$(BUILD)/rt/%.o: $(RT)/test/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/core/%.o: $(GC)/core/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(HOST_CFLAGS) -c $< -o $@
$(BUILD)/oracle: $(OBJS) $(VAL) | prod-libs
	@$(CC) -o $@ $(OBJS) $(VAL) $(PROD_LINK) && echo "linked $@ ($(words $(OBJS)) objects)"
$(BUILD)/libgamecore_w2_musyx.a: $(OBJS)
	@rm -f $@ && ar rcs $@ $(OBJS) && echo "built $@"
clean:
	rm -rf $(BUILD)

# production port sources of this batch (absolute paths), one per line:
# read by tools/port/merge.py, which merges them into gamecore/ported's ONE
# production registry. Same set as the `lib` archive.
.PHONY: list-ports
list-ports:
	@:$(foreach f,$(filter-out %/registry.c,$(W2_SRCS)),$(info $(GC)/$(f)))

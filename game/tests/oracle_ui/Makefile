# game/tests/oracle_ui/Makefile — wave-2 `ui` batch (behavioural-identity ports).
#
#   make lib     -> $(BUILD)/libgamecore_w2ui.a  PRODUCTION: gen/*.c (oracle-PASS
#                   functions) + gen/registry.c + wave-1 pp_registry.c + loud-stub
#                   fallback (no mipsi)
#   make oracle  -> $(BUILD)/oracle  VALIDATION: gen/ + unvalidated/ candidates,
#                   unvalidated/registry_all.c, wave-1 ROM-in-mipsi fallback
#                   (game/runtime, read-only, compiled here) and support/oracle_w2.c
#                   (copy of the wave-1 oracle + `entry` lines for emulator-captured contexts)
# The wave-1 runtime is used as a library from game/runtime (never edited).
ROOT    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
GC      := $(abspath $(ROOT)/../..)
RT      := $(GC)/runtime
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
GCB     := $(if $(GC_BUILD_DIR),$(GC_BUILD_DIR),$(TMPBASE)/game-build)
BUILD   ?= $(GCB)/wave2-ui/build
CC      ?= cc
AR      ?= ar
PP_CFLAGS ?= -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w
PP_CFLAGS += -I$(RT) -I$(RT)/test -I$(GC)/core -I$(GC)
HOST_CFLAGS ?= -O2 -std=c11 -ffp-contract=off -w -I$(RT) -I$(GC)/core -I$(GC)

# the batch's ports live in their subsystem directories: sources.mk lists them (tree-relative)
include $(ROOT)/sources.mk
GEN_SRCS := $(addprefix $(GC)/,$(UI_GEN_SRCS))
UNV_SRCS := $(addprefix $(GC)/,$(UI_UNV_SRCS))
GEN_OBJS := $(patsubst $(GC)/%.c,$(BUILD)/obj/%.o,$(GEN_SRCS))
UNV_OBJS := $(patsubst $(GC)/%.c,$(BUILD)/obj/%.o,$(UNV_SRCS))
RT_PROD  := $(BUILD)/rt/pp_registry.o $(BUILD)/rt/pp_fallback_stub.o
RT_VAL   := $(BUILD)/rt/pp_registry.o $(BUILD)/rt/pp_fallback_rom.o $(BUILD)/rt/mipsi.o $(BUILD)/support/oracle_w2.o \
            $(BUILD)/host/core.o
include $(GC)/tests/oracle_prodlibs.mk
LIB      := $(BUILD)/libgamecore_w2ui.a

.PHONY: lib oracle clean
lib: $(LIB)
$(LIB): $(GEN_OBJS) $(BUILD)/registry.o $(RT_PROD)
	@rm -f $@
	@$(AR) rcs $@ $^
	@echo "built $@ ($(words $(GEN_OBJS)) validated functions + loud-stub fallback)"

oracle: $(BUILD)/oracle
$(BUILD)/oracle: $(GEN_OBJS) $(UNV_OBJS) $(BUILD)/registry_all.o $(RT_VAL) | prod-libs
	@$(CC) -o $@ $(GEN_OBJS) $(UNV_OBJS) $(BUILD)/registry_all.o $(RT_VAL) $(PROD_LINK) && echo "linked $@ ($(words $(GEN_OBJS)) validated + $(words $(UNV_OBJS)) unvalidated)"

$(GEN_OBJS) $(UNV_OBJS): $(BUILD)/obj/%.o: $(GC)/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/registry.o $(BUILD)/registry_all.o $(BUILD)/support/oracle_w2.o: $(BUILD)/%.o: $(ROOT)/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/rt/%.o: $(RT)/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
# the validation-only pieces (ROM fallback in the interpreter, the interpreter) are under runtime/test
$(BUILD)/rt/%.o: $(RT)/test/%.c $(RT)/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(BUILD)/host/%.o: $(GC)/core/%.c
	@mkdir -p $(dir $@)
	@$(CC) $(HOST_CFLAGS) -c $< -o $@
clean:
	rm -rf $(BUILD)

# production port sources of this batch (absolute paths), one per line:
# read by tools/port/merge.py, which merges them into gamecore/ported's ONE
# production registry. Same set as the `lib` archive.
.PHONY: list-ports
list-ports:
	@for f in $(GEN_SRCS); do echo "$$f"; done

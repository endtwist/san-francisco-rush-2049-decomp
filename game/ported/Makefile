# gamecore/ported/Makefile — builds the mechanically ported functions (docs/058).
#
#   make            -> $(BUILD)/libgamecore_ported.a   THE PRODUCTION LIBRARY (docs/071):
#                      ONE merged registry (tools/port/merge.py: wave 1 gen +
#                      overrides + every wave-2 batch's lib set, one entry per
#                      ROM address), the hand adapters (pp_hand_install() runs
#                      from pp_rt_init / the first pp_call) + the hand-port
#                      sources they need, host shims, loud-stub fallback (no mipsi).
#                      Consumers also link core.c/os_shim.c + $(SHIM_DEPS).
#   make regcheck   -> registry conflict check (test/regcheck.c + tools/port/regcheck.py)
#   make stubscan   -> $(BUILD)/stubscan: production stub inventory on real dumps (STUBS.md)
#   make oracle     -> $(BUILD)/oracle    VALIDATION: same objects + ROM-in-mipsi
#                      fallback + hand-port adapters + the differential oracle
#   make survey     -> $(BUILD)/survey    context discovery tool (tools/port/discover.py)
#   make prodcheck  -> links + runs a production smoke test (unported callee = loud stub)
#   make shimcheck  -> production smoke test of the host shims (shims/, docs/060)
#   make shimoracle -> $(BUILD)/shim_oracle: ROM-vs-shim differential (validation)
#   make clean
#
# Sources come from gen/sources.mk (written by tools/port/gen_all.py). Build
# outputs go outside the tree: BUILD defaults to $GC_BUILD_DIR/ported or
# $TMPDIR/game-build/ported.

ROOT    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
GC      := $(patsubst %/,%,$(dir $(ROOT)))
# this tree, for tools/port/merge.py and regcheck.py (they default to gamecore; docs/129)
export GC_TREE := $(GC)
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
GCB     := $(if $(GC_BUILD_DIR),$(GC_BUILD_DIR),$(TMPBASE)/game-build)
BUILD   ?= $(GCB)/ported
CC      ?= cc
AR      ?= ar
# gnu11: statement expressions + __attribute__((cleanup)) in generated code.
# -fwrapv: N64 integer overflow wraps. -ffp-contract=off: R4300 has no FMA.
# -fno-strict-aliasing: memcpy-punned float/int in the mirror accessors.
PP_CFLAGS ?= -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w
PP_CFLAGS += -I$(ROOT)/rt -I$(GC)/core -I$(GC)
HOST_CFLAGS ?= -O2 -std=c11 -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -I$(ROOT)/rt -I$(GC)/core -I$(GC)
# hand adapters: gnu11 (lanes may #include hand ports that use statement expressions)
HAND_CFLAGS ?= -O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter -I$(ROOT)/rt -I$(GC)/core -I$(GC)

include $(ROOT)/gen/sources.mk

PORT_SRCS := $(PP_GEN_SRCS) $(PP_OVR_SRCS) gen/registry.c rt/pp_registry.c
PORT_OBJS := $(patsubst %.c,$(BUILD)/obj/%.o,$(PORT_SRCS))
STUB_OBJ  := $(BUILD)/obj/rt/pp_fallback_stub.o
LIB       := $(BUILD)/libgamecore_ported.a

# ---- the merged production registry (docs/071) ----------------------------
# tools/port/merge.py writes $(MERGE)/{registry_prod.c,sources.mk,manifest.tsv,
# merge.log} (only when they change) and fails on any unresolved conflict
# (same ROM address from two parts, same pp_info symbol twice). Run for every
# goal except the validation-only ones.
MERGE     := $(BUILD)/merge
NOMERGE_GOALS := oracle survey shimoracle clean list list-oracle-link
ifneq ($(filter-out $(NOMERGE_GOALS),$(if $(MAKECMDGOALS),$(MAKECMDGOALS),all)),)
MERGE_OUT := $(shell python3 $(GC)/../tools/port/merge.py --out $(MERGE) 2>&1 || echo MERGE-FAILED)
ifneq ($(findstring MERGE-FAILED,$(MERGE_OUT)),)
$(error tools/port/merge.py failed: $(MERGE_OUT))
endif
include $(MERGE)/sources.mk
endif
# object of a production port source: ours under obj/, wave 2 under obj/wave2/
prod_obj = $(if $(filter $(ROOT)/%,$(1)),$(patsubst $(ROOT)/%.c,$(BUILD)/obj/%.o,$(1)),$(patsubst $(GC)/wave2/%.c,$(BUILD)/obj/wave2/%.o,$(1)))
PROD_PORT_OBJS := $(foreach f,$(PP_PROD_SRCS),$(call prod_obj,$(f)))
PROD_REG_OBJ   := $(BUILD)/obj/merge/registry_prod.o

# ---- host shims (docs/060; owner: shims workstream) -----------------------
# libc/libm/libultra callees of the ports: a shim table consulted by the
# production pp_unported_call (shims/pp_shim_fallback.c) before the
# unchanged loud stub, which is rt/pp_fallback_stub.c compiled under the name
# pp_stub_unported_call. gc_rom_sinf/gc_rom_cosf come from gamecore/physics
# (libgamecore.a, or SHIM_DEPS below for the stand-alone tests).
SHIM_GEN_SRCS := $(patsubst $(ROOT)/%,%,$(sort $(wildcard $(ROOT)/shims/gen/*.c)))
SHIM_SRCS := shims/shims.c $(SHIM_GEN_SRCS)
SHIM_OBJS := $(patsubst %.c,$(BUILD)/obj/%.o,$(SHIM_SRCS))
SHIM_FALLBACK_OBJS := $(BUILD)/obj/shims/pp_shim_fallback.o $(BUILD)/obj/rt/pp_fallback_stub_inner.o
SHIM_DEPS := $(BUILD)/host/physics/helpers.o $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(wildcard $(GC)/physics/pa_flag_reset.c $(GC)/physics/pa_input_smooth.c $(GC)/physics/pa_pre_sub.c $(GC)/physics/physics_host.c))

# hand-port adapters, AUTO-DISCOVERED (docs/059 sec. 12): every
# hand/<key>_adapters.c (key [a-z0-9_]+) is compiled in and its
# hand_<key>_register() is called by pp_hand_install(); the call list is
# generated here from the glob ($(HAND_DISC)), rewritten only when the set of
# keys changes. hand/<key>_adapters.mk (optional) adds the hand-port sources
# the adapters need: HAND_SRCS += $(GC)/<dir>/<file>.c
HAND_ADAPTERS := $(sort $(filter-out $(ROOT)/hand/hand_adapters.c,$(wildcard $(ROOT)/hand/*_adapters.c)))
HAND_KEYS     := $(patsubst $(ROOT)/hand/%_adapters.c,%,$(HAND_ADAPTERS))
HAND_BADKEYS  := $(shell for k in $(HAND_KEYS); do echo "$$k" | grep -qE '^[a-z0-9_]+$$' || echo "$$k"; done)
ifneq ($(strip $(HAND_BADKEYS)),)
$(error hand/<key>_adapters.c: key must be [a-z0-9_]+: $(HAND_BADKEYS))
endif
HAND_DISC     := $(BUILD)/gen_hand/hand_discovered.c
$(shell mkdir -p $(BUILD)/gen_hand && { echo '/* GENERATED by gamecore/ported/Makefile from hand/<key>_adapters.c -- do not edit */'; \
  echo '#include "pp_rt.h"'; for k in $(HAND_KEYS); do echo "const PPPortInfo *const *hand_$${k}_register(void);"; done; \
  echo 'void pp_hand_discovered_register(void)'; echo '{'; \
  for k in $(HAND_KEYS); do echo "    pp_hand_add_list_from(\"gamecore/ported/hand/$${k}_adapters.c\", hand_$${k}_register());"; done; echo '}'; } > $(HAND_DISC).tmp \
  && (cmp -s $(HAND_DISC).tmp $(HAND_DISC) || cp $(HAND_DISC).tmp $(HAND_DISC)))
HAND_SRCS := $(GC)/race/race.c
-include $(wildcard $(ROOT)/hand/*_adapters.mk)
HAND_SRCS := $(sort $(HAND_SRCS))
HAND_DEFS := $(foreach k,$(HAND_KEYS),-DPP_HAND_HAVE_$(k))

# validation-only pieces
VAL_SRCS  := rt/pp_fallback_rom.c rt/mipsi.c rt/oracle.c hand/hand_adapters.c $(patsubst $(ROOT)/%,%,$(HAND_ADAPTERS))
VAL_OBJS  := $(patsubst %.c,$(BUILD)/obj/%.o,$(VAL_SRCS)) $(BUILD)/obj/gen_hand/hand_discovered.o
# hand ports cross-checked by the hand adapters + the core shim
CORE_SRCS := $(GC)/core/core.c $(GC)/core/os_shim.c
HOST_OBJS := $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(HAND_SRCS) $(CORE_SRCS))

.PHONY: all lib oracle survey prodcheck regcheck stubscan shimcheck shimoracle clean list list-oracle-link
all lib: $(LIB)

# production = merged ports + merged registry + runtime + shims + shim table ->
# loud stub + every hand adapter lane and the hand-port sources it needs
PROD_HAND_OBJS := $(patsubst %.c,$(BUILD)/obj/%.o,hand/hand_adapters.c $(patsubst $(ROOT)/%,%,$(HAND_ADAPTERS))) \
                  $(BUILD)/obj/gen_hand/hand_discovered.o $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(HAND_SRCS))
PROD_OBJS := $(PROD_PORT_OBJS) $(PROD_REG_OBJ) $(BUILD)/obj/rt/pp_registry.o $(SHIM_OBJS) $(SHIM_FALLBACK_OBJS) $(PROD_HAND_OBJS)
$(LIB): $(PROD_OBJS)
	@mkdir -p $(dir $@)
	@rm -f $@
ifeq ($(OS),Windows_NT)
	$(file >$@.rsp,$(PROD_OBJS))
	@$(AR) rcs $@ @$@.rsp
else
	@$(AR) rcs $@ $(PROD_OBJS)
endif
	@echo "built $@ (merged registry: $(words $(PROD_PORT_OBJS)) port objects, $(words $(PROD_HAND_OBJS)) hand adapter/source objects, $(words $(SHIM_OBJS)) shim objects -> loud-stub fallback)"

$(BUILD)/obj/wave2/%.o: $(GC)/wave2/%.c $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@
$(PROD_REG_OBJ): $(MERGE)/registry_prod.c $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@

$(BUILD)/obj/shims/%.o: $(ROOT)/shims/%.c $(ROOT)/rt/pp_rt.h $(ROOT)/shims/pp_shims.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@

$(BUILD)/obj/rt/pp_fallback_stub_inner.o: $(ROOT)/rt/pp_fallback_stub.c $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -Dpp_unported_call=pp_stub_unported_call -c $< -o $@

$(BUILD)/obj/rt/pp_fallback_rom_shimoracle.o: $(ROOT)/rt/pp_fallback_rom.c $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -Dpp_unported_call=pp_rom_unported_call -c $< -o $@

$(BUILD)/obj/hand/%.o: $(ROOT)/hand/%.c $(ROOT)/rt/pp_rt.h $(HAND_DISC)
	@mkdir -p $(dir $@)
	$(CC) $(HAND_CFLAGS) $(HAND_DEFS) -c $< -o $@

$(BUILD)/obj/gen_hand/hand_discovered.o: $(HAND_DISC) $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(HAND_CFLAGS) -c $< -o $@

$(BUILD)/obj/%.o: $(ROOT)/%.c $(ROOT)/rt/pp_rt.h
	@mkdir -p $(dir $@)
	@$(CC) $(PP_CFLAGS) -c $< -o $@

$(BUILD)/host/%.o: $(GC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(HOST_CFLAGS) -c $< -o $@

oracle: $(BUILD)/oracle
# + the host shims (pp_shim_lookup: hand adapters that dispatch through them)
$(BUILD)/oracle: $(PORT_OBJS) $(VAL_OBJS) $(HOST_OBJS) $(SHIM_OBJS) $(SHIM_DEPS)
	@$(CC) -o $@ $(PORT_OBJS) $(VAL_OBJS) $(HOST_OBJS) $(SHIM_OBJS) $(SHIM_DEPS) -lz -lm && echo "linked $@"

# link inputs of the oracle (tools/port/mutgate.py relinks mutants from these)
list-oracle-link:
	@for f in $(PORT_OBJS) $(VAL_OBJS) $(HOST_OBJS) $(SHIM_OBJS) $(SHIM_DEPS); do echo "$$f"; done

survey: $(BUILD)/survey
$(BUILD)/survey: $(ROOT)/rt/survey.c $(ROOT)/rt/mipsi.c
	@mkdir -p $(dir $@)
	$(CC) -O2 -o $@ $^ -lz -lm

prodcheck: $(BUILD)/prodcheck
	$(BUILD)/prodcheck
$(BUILD)/prodcheck: $(ROOT)/test/test_prod.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS)
	$(CC) $(HOST_CFLAGS) -o $@ $(ROOT)/test/test_prod.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS) -lm

# registry conflict check (docs/071 sec. 4): runtime table checks (regcheck.c)
# + call-site signatures and IPA register maps (tools/port/regcheck.py)
regcheck: $(BUILD)/regcheck
	@$(BUILD)/regcheck -selftest 2>/dev/null || exit 1
	@python3 $(GC)/../tools/port/regcheck.py --selftest || exit 1
	@$(BUILD)/regcheck $(BUILD)/dispatch.tsv > $(BUILD)/regcheck.log 2>&1; rc=$$?; cat $(BUILD)/regcheck.log; \
	  python3 $(GC)/../tools/port/regcheck.py $(BUILD)/dispatch.tsv $(MERGE)/sources.mk || rc=1; exit $$rc
$(BUILD)/regcheck: $(ROOT)/test/regcheck.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS)
	$(CC) $(HOST_CFLAGS) -o $@ $(ROOT)/test/regcheck.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS) -lz -lm

# production stub inventory (docs/071 sec. 6): tools/port/stubs.py runs it over
# the real dumps and writes STUBS.md
stubscan: $(BUILD)/stubscan
$(BUILD)/stubscan: $(ROOT)/test/stubscan.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS)
	$(CC) $(HOST_CFLAGS) -o $@ $(ROOT)/test/stubscan.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS) -lz -lm

# shims (docs/060): production smoke test (no mipsi) and ROM-vs-shim oracle
shimcheck: $(BUILD)/shimcheck
	$(BUILD)/shimcheck
$(BUILD)/shimcheck: $(ROOT)/shims/test_shims_prod.c $(ROOT)/shims/pp_shims.h $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS)
	$(CC) $(HOST_CFLAGS) -o $@ $(ROOT)/shims/test_shims_prod.c $(LIB) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS) -lz -lm

SHIM_ORACLE_OBJS := $(BUILD)/obj/shims/shim_oracle.o $(SHIM_OBJS) $(PORT_OBJS) \
	$(BUILD)/obj/rt/mipsi.o $(BUILD)/obj/rt/pp_fallback_rom_shimoracle.o
shimoracle: $(BUILD)/shim_oracle
$(BUILD)/shim_oracle: $(SHIM_ORACLE_OBJS) $(patsubst $(GC)/%.c,$(BUILD)/host/%.o,$(CORE_SRCS)) $(SHIM_DEPS)
	@$(CC) -o $@ $^ -lz -lm && echo "linked $@"

list:
	@for f in $(PORT_SRCS); do echo "$$f"; done

clean:
	rm -rf $(BUILD)

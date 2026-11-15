# gamecore/Makefile — builds libgamecore.a from every subsystem's C files.
# Owner: core workstream (docs/041). Works with macOS clang and Linux gcc
# (GNU make 3.81+). Subsystem directories that don't exist yet are fine.
#
#   make            -> $(BUILD)/libgamecore.a
#   make test       -> ./run_all.sh (every */test.sh, pass/fail/skip table)
#   make symbols    -> list global symbols defined in more than one object
#                      (integration hazard: two subsystems defining one name)
#   make clean
#
# Library sources: gamecore/<subsystem>/*.c, EXCLUDING
#   - test_*.c                       (test drivers)
#   - any file that defines main()   (harnesses/tools; detected by grep)
#   - subdirectories (tools/, harness/, upstream/ ...) — one level only
# Build outputs go outside the source tree (the repo root is shared by
# parallel workstreams): BUILD defaults to $TMPDIR/gamecore-build/lib.

ROOT   := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
TMPBASE := $(patsubst %/,%,$(if $(TMPDIR),$(TMPDIR),/tmp))
BUILD  ?= $(TMPBASE)/gamecore-build/lib
CC     ?= cc
AR     ?= ar
CSTD   ?= -std=c11
# -ffp-contract=off: the N64 FPU has no FMA; keep single-precision rounding
# identical to the ROM (bit-exact fixtures depend on it).
CFLAGS ?= -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-but-set-variable
CFLAGS += $(CSTD) -ffp-contract=off -I$(ROOT) -I$(ROOT)/core

ALL_C  := $(sort $(wildcard $(ROOT)/*/*.c))
NOTEST := $(filter-out $(ROOT)/%/test_%.c,$(foreach f,$(ALL_C),$(if $(filter test_%,$(notdir $(f))),,$(f))))
HASMAIN := $(if $(NOTEST),$(shell grep -lE '^[[:space:]]*int[[:space:]]+main[[:space:]]*[[:punct:]]' $(NOTEST)),)
SRCS   := $(filter-out $(HASMAIN),$(NOTEST))
OBJS   := $(patsubst $(ROOT)/%.c,$(BUILD)/obj/%.o,$(SRCS))
LIB    := $(BUILD)/libgamecore.a

.PHONY: all lib test symbols clean list
all lib: $(LIB)

$(LIB): $(OBJS)
	@mkdir -p $(dir $@)
	@rm -f $@
	$(AR) rcs $@ $(OBJS)
	@echo "built $@ ($(words $(OBJS)) objects)"

$(BUILD)/obj/%.o: $(ROOT)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

list:
	@for f in $(SRCS); do echo "$$f"; done

test:
	@sh $(ROOT)/run_all.sh

# Global (T/D/B/S/C) symbols defined by more than one object.
symbols: $(OBJS)
	@nm -g $(OBJS) 2>/dev/null | awk '/:$$/{obj=$$1; next} NF>=3 && $$2 ~ /^[TDBSC]$$/ {print $$3, obj}' \
	  | sort | awk '{n[$$1]++; o[$$1]=o[$$1] " " $$2} END {d=0; for (s in n) if (n[s]>1) {print s ":" o[s]; d++} if (!d) print "no duplicate global symbols"}'

clean:
	rm -rf $(BUILD)

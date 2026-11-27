# game/tests/oracle_prodlibs.mk — the production libraries the wave-2 oracle programs link.
#
# The ports are native functions: they name the native state (game/native), the platform kernel and the boot layer, which live in the two production
# libraries (game/runtime: libgamecore_ported.a, game/Makefile: libgamecore.a). Included by tests/oracle_*/Makefile after GC and GCB are set.
#   $(PROD_LINK)   the link inputs: the PI map and the physics shim objects of the ported build, then the two archives
#   prod-libs      builds the archives and those objects (order-only prerequisite of the oracle program)
PROD_ARCHIVES := $(GCB)/ported/libgamecore_ported.a $(GCB)/lib/libgamecore.a
PROD_HOST_OBJS := $(addprefix $(GCB)/ported/host/,core/pi_map.o core/test/rdram_mirror.o physics/pa_flag_reset.o physics/pa_input_smooth.o physics/pa_pre_sub.o)
PROD_LINK := $(PROD_HOST_OBJS) $(PROD_ARCHIVES) -lz -lm -lpthread

.PHONY: prod-libs
prod-libs:
	@$(MAKE) -s -C $(GC)/runtime lib $(PROD_HOST_OBJS) GC_BUILD_DIR=$(GCB) BUILD=$(GCB)/ported >/dev/null   # BUILD named: the caller's own BUILD reaches this make through MAKEFLAGS
	@$(MAKE) -s -C $(GC) lib BUILD=$(GCB)/lib >/dev/null

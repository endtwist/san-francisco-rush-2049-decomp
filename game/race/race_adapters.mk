# hand/race_adapters.mk: hand-port sources that hand/race_adapters.c (race lane) needs in
# the validation oracle (auto-discovery, docs/059 sec. 12; written by gatefix).
HAND_SRCS += $(GC)/race/branch.c $(GC)/race/replay.c $(GC)/race/race_modes.c $(GC)/race/respawn.c

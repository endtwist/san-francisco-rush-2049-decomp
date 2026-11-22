# hand/race_adapters.mk: hand-port sources that hand/race_adapters.c (race lane) needs in
# the validation oracle (auto-discovery, ; written by gatefix).
HAND_SRCS += $(GC)/race/branch.c $(GC)/race/replay.c $(GC)/race/race_modes.c $(GC)/race/respawn.c $(GC)/race/race_countdown.c $(GC)/race/race_car_tracked.c $(GC)/race/race_car_snapshot.c $(GC)/race/race_car_reset.c $(GC)/race/race_road_next.c $(GC)/race/race_frame.c $(GC)/race/player_update.c $(GC)/race/drone_catchup.c $(GC)/race/race_state.c $(GC)/race/race_init.c $(GC)/race/stunt_frame.c

# hand/crash10_adapters.mk: hand-port sources that hand/crash10_adapters.c (crash10 lane,
# references/race-rules.md) needs in the validation oracle and the production library (auto-discovery,
# ).
HAND_SRCS += $(GC)/crash/crash_detect.c $(GC)/crash/crash_effect.c $(GC)/crash/crash_wreck.c

# hand/physai_adapters.mk: hand-port sources that hand/physai_adapters.c (physai
# lane, docs/067) needs in the validation oracle (auto-discovery, docs/059 sec. 12).
# pa_flag_reset.c, pa_input_smooth.c and pa_pre_sub.c are NOT listed: the
# Makefile's SHIM_DEPS already links them into the oracle (gamecore/physics/
# helpers.c forwards to them); listing them here would define them twice.
HAND_SRCS += $(filter-out %/pa_flag_reset.c %/pa_input_smooth.c %/pa_pre_sub.c,$(wildcard $(GC)/physics/pa_*.c)) $(wildcard $(GC)/ai/ai_*.c)

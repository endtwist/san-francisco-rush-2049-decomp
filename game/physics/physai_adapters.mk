# hand/physai_adapters.mk: hand-port sources that hand/physai_adapters.c (physai
# lane, references/car-physics.md) needs in the validation oracle (auto-discovery).
# pa_flag_reset.c, pa_input_smooth.c and pa_pre_sub.c are NOT listed: the
# Makefile's SHIM_DEPS already links them into the oracle (game/physics/
# helpers.c forwards to them); listing them here would define them twice.
HAND_SRCS += $(GC)/physics/pa_contact_impulse.c $(GC)/physics/pa_face_contact.c $(GC)/physics/pa_ground_speed.c $(GC)/physics/pa_phase_a.c $(GC)/physics/pa_phase_a_tail.c $(GC)/physics/pa_phase_b.c $(GC)/physics/pa_phase_c.c $(GC)/physics/pa_phase_d.c $(GC)/physics/pa_phase_e.c $(GC)/physics/pa_phase_f.c $(GC)/physics/pa_phase_g.c $(GC)/physics/pa_wheel_force.c $(GC)/physics/pa_wheel_pre_pass.c $(GC)/physics/coll_native.c $(GC)/ai/ai_drive.c $(GC)/ai/ai_path_nearest.c $(GC)/ai/ai_path_search.c $(GC)/ai/ai_steer_target.c

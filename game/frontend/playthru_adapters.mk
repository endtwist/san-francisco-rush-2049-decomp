# hand/playthru_adapters.mk: lane b13a "playthrough" hand ports.
HAND_SRCS += $(GC)/battle/battle_apply_damage.c $(GC)/battle/battle_player_reset.c $(GC)/battle/battle_hud_attach.c $(GC)/battle/battle_scorch_place.c
HAND_SRCS += $(GC)/frontend/fe10_ptres.c
HAND_SRCS += $(GC)/frontend/fe10_ptrec.c
HAND_SRCS += $(GC)/frontend/fe10_ptpg.c
HAND_SRCS += $(GC)/frontend/fe10_ptcir.c
HAND_SRCS += $(GC)/frontend/fe10_ptpak.c
# batch 14 post-race ports
HAND_SRCS += $(GC)/frontend/fe10_ptend.c
HAND_SRCS += $(GC)/frontend/fe10_ptrum.c
HAND_SRCS += $(GC)/frontend/fe10_ptcird.c
# batch 15 lane U
HAND_SRCS += $(GC)/frontend/fe10_ptu.c
HAND_SRCS += $(GC)/save/pak_dirty_mark.c $(GC)/save/pak_dirty_next.c $(GC)/save/pak_note_flush.c $(GC)/save/pak_note_flush_locked.c $(GC)/frontend/pak_error_box.c
HAND_SRCS += $(GC)/save/pak_ghost_save.c $(GC)/save/pak_note_check_repair.c $(GC)/save/pak_ghost_entry_add.c

# hand/playthru_adapters.mk: lane b13a "playthrough" hand ports (docs/095).
HAND_SRCS += $(GC)/frontend/fe10_ptres.c
HAND_SRCS += $(GC)/frontend/fe10_ptrec.c
HAND_SRCS += $(GC)/frontend/fe10_ptpg.c
HAND_SRCS += $(GC)/frontend/fe10_ptcir.c
HAND_SRCS += $(GC)/frontend/fe10_ptpak.c
# batch 14 post-race ports (docs/105)
HAND_SRCS += $(GC)/frontend/fe10_ptend.c
HAND_SRCS += $(GC)/frontend/fe10_ptrum.c
HAND_SRCS += $(GC)/frontend/fe10_ptcird.c
# batch 15 lane U (docs/110)
HAND_SRCS += $(GC)/frontend/fe10_ptu.c

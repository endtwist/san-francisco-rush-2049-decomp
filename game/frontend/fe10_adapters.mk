# hand/fe10_adapters.mk: SELECT TRACK / car-select hand ports (lane fe10, references/front-end-screens.md).
HAND_SRCS += $(GC)/frontend/fe10_track.c
HAND_SRCS += $(GC)/frontend/fe10_car.c
HAND_SRCS += $(GC)/frontend/fe10_carsetup.c
HAND_SRCS += $(GC)/frontend/fe10_tracksetup.c
HAND_SRCS += $(GC)/frontend/fe10_trackframe.c
HAND_SRCS += $(GC)/frontend/fe10_carfns1.c $(GC)/frontend/fe_car_slots_reset.c
HAND_SRCS += $(GC)/frontend/fe10_carfns2.c
HAND_SRCS += $(GC)/frontend/fe10_cheats.c
HAND_SRCS += $(GC)/frontend/fe10_trackdraw.c
HAND_SRCS += $(GC)/frontend/fe10_cardraw.c
HAND_SRCS += $(GC)/frontend/fe10_plydraw.c
HAND_SRCS += $(GC)/frontend/fe10_menudraw.c
HAND_SRCS += $(GC)/frontend/fe10_mainui.c
HAND_SRCS += $(GC)/frontend/fe10_video.c
HAND_SRCS += $(GC)/frontend/fe10_attract.c

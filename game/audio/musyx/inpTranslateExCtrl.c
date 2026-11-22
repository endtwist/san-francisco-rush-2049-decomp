/*
 * inpTranslateExCtrl — MusyX input layer: maps external controller numbers
 * to internal ones.
 *
 * 129 becomes 130, 130 becomes 160 (LFO 1), 131 becomes 161 (LFO 2), 132
 * becomes 131 and 133 becomes 132; 128 and everything else are unchanged.
 *
 * ROM: 0x80021548 (96 bytes)
 */
#include "pp_rt.h"

u8 pp_inpTranslateExCtrl(u8 controller);

u8 pp_inpTranslateExCtrl(u8 controller)
{
    switch ((s32)controller) {
        case 128:
            controller = 128;
            break;
        case 129:
            controller = 130;
            break;
        case 130:
            controller = 160;
            break;
        case 131:
            controller = 161;
            break;
        case 132:
            controller = 131;
            break;
        case 133:
            controller = 132;
            break;
    }
    return controller;
}

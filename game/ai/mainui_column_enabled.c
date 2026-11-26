/*
 * mainui_column_enabled -- says whether a column of the controls board (frontend/fe10_mainui.c) is shown.
 *
 * Column 8 is never shown; every other column is.
 *
 * ROM: 0x800D8154 (24 bytes)  mainui_column_enabled
 */
#include "native/types.h"

#define HIDDEN_COLUMN 8

s32 mainui_column_enabled(s32 column);

s32 mainui_column_enabled(s32 column)
{
    return column != HIDDEN_COLUMN;
}

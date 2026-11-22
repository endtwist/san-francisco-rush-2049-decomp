/*
 * input.h -- the converted input functions (game/input) that other directories call.
 */
#ifndef INPUT_H
#define INPUT_H
#include "pp_rt.h"

void pad_init(void);
void pp_pad_process(void);
void process_inputs(void);
void pp_rumble_init_all(void);
void pp_controller_poll(void);
void pp_input_init(void);
typedef struct Car Car;
void car_impact_feedback(Car *car);
s8 in_any_enable_get(s32 port);
s8 in_stick_dpad_get(s32 port);

#endif

/* Rush2049-Win/src/game.h — the app's game session (port of Game/Game.swift,
 * Game/GameCore.swift, Input/PadInput.swift, Core/Settings.swift). */
#ifndef RUSH_GAME_H
#define RUSH_GAME_H
#include <SDL.h>

/* the bridge + resources, then the game's own boot (RUSH_VENUE: with the
 * quick start's menu presses); GL context current (renderers). 0 ok */
int  game_init(void);
/* one display frame: held[] / pressed[] are SDL scancode states (pressed =
 * key-down edges since the last call). */
void game_update(const Uint8 *held, const Uint8 *pressed);
/* draw the frame into the current framebuffer (W x H pixels) */
void game_render(int W, int H, float dt);
int  game_wants_quit(void);
/* the VI field the game has reached (screenshot log) */
long game_field(void);
void game_shutdown(void);

#endif

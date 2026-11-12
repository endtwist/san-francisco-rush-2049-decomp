/* Rush2049-Win/src/audio.h — SDL audio output for the gamecore mixer (audio.c). */
#ifndef RUSH_AUDIO_H
#define RUSH_AUDIO_H
int  audio_start(void);          /* 1 running, 0 disabled / failed */
void audio_stop(void);           /* also writes RUSH_AUDIO_REC */
const char *audio_status(void);  /* debug-line text */
#endif

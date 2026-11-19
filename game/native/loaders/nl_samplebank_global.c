/*
 * nl_samplebank_global.c -- the game's one SampleBank (nl_samplebank.h): the sample bank the audio code reads sources against. audio_init opens it
 * over the samples resource; until then it has no pool and names the cartridge offset the bank starts at. Platform state, not game state.
 */
#include "native/loaders/nl_samplebank.h"

NlSampleBank nl_sample_bank = { NULL, 0x39B40u };

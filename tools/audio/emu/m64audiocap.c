/* m64audiocap: minimal mupen64plus audio plugin that writes every buffer the
 * game hands to the AI DAC (AI_DRAM_ADDR/AI_LEN) to a raw s16le stereo file.
 * Output: $M64AUDIOCAP (default /tmp/m64-audio/emu/ai.raw); rate log in ai.rate.
 * RDRAM in mupen is host-endian per 32-bit word: halfword at addr is at addr^2. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define M64P_PLUGIN_PROTOTYPES 1
#include "m64p_types.h"
#include "m64p_plugin.h"
static AUDIO_INFO ai; static FILE *out, *rate; static unsigned long frames;
EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle h, void *c, void (*d)(void*,int,const char*)) { return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginShutdown(void) { if (out) fclose(out); if (rate) fclose(rate); out=rate=0; return M64ERR_SUCCESS; }
EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *t, int *v, int *a, const char **n, int *caps) {
  if (t) *t = M64PLUGIN_AUDIO; if (v) *v = 0x020000; if (a) *a = 0x020000; if (n) *n = "m64audiocap"; if (caps) *caps = 0; return M64ERR_SUCCESS; }
EXPORT int CALL InitiateAudio(AUDIO_INFO info) { ai = info;
  const char *p = getenv("M64AUDIOCAP"); if (!p) p = "/tmp/m64-audio/emu/ai.raw";
  out = fopen(p, "wb"); char rp[600]; snprintf(rp, sizeof rp, "%s.rate", p); rate = fopen(rp, "w"); return 1; }
EXPORT void CALL AiDacrateChanged(int system) {
  unsigned clock = system == 1 ? 49656530 : (system == 2 ? 48628316 : 48681812);
  if (rate) { fprintf(rate, "frame_offset %lu dacrate %u rate %u\n", frames, *ai.AI_DACRATE_REG, clock / (*ai.AI_DACRATE_REG + 1)); fflush(rate); } }
EXPORT void CALL AiLenChanged(void) {
  uint32_t addr = *ai.AI_DRAM_ADDR_REG & 0xFFFFFF, len = *ai.AI_LEN_REG & 0x3FFF8;
  if (!out) return;
  { static int logged; if (rate && logged < 64) { fprintf(rate, "ai_buf frame_offset %lu addr 0x%06x len 0x%x\n", frames, addr, len); logged++; } }
  for (uint32_t i = 0; i + 4 <= len; i += 4) {
    uint32_t a = addr + i; int16_t l = *(int16_t *)(ai.RDRAM + ((a) ^ 2)); int16_t r = *(int16_t *)(ai.RDRAM + ((a + 2) ^ 2));
    fwrite(&l, 2, 1, out); fwrite(&r, 2, 1, out); frames++; }
}
EXPORT void CALL ProcessAList(void) {}
EXPORT int CALL RomOpen(void) { return 1; }
EXPORT void CALL RomClosed(void) { if (out) fflush(out); }
EXPORT void CALL SetSpeedFactor(int p) {}
EXPORT void CALL VolumeUp(void) {} EXPORT void CALL VolumeDown(void) {}
EXPORT int CALL VolumeGetLevel(void) { return 100; } EXPORT void CALL VolumeSetLevel(int l) {}
EXPORT void CALL VolumeMute(void) {} EXPORT const char * CALL VolumeGetString(void) { return "100%"; }

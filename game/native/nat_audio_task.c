/*
 * nat_audio_task -- the hand-off of a frame's audio command list to the host mixer (the platform layer's audio side; the declarations are in
 * nat_platform.h). The RSP microcode task does not exist natively: a frame's command list is handed to the host mixer as an AudioTask, a pointer to
 * the first of `blocks` AudioBlocks and their number. nat_audio_task_submit calls the sink once per non-empty task (a zero count posts nothing, as
 * hw_task_submit does), counts it in the device statistics (NAT_STAT_AUDIO_TASK) and keeps the last NAT_AUDIO_LOG tasks in a log.
 */
#include "nat_platform.h"

static NatAudioSink s_asink;
static void *s_asink_ud;
static AudioTask s_alog[NAT_AUDIO_LOG];
static void (*s_stat_hook)(void);
static int s_alog_n;
static unsigned s_alog_total;

void nat_audio_set_sink(NatAudioSink fn, void *ud) { s_asink = fn; s_asink_ud = ud; }
void nat_audio_set_stat_hook(void (*fn)(void)) { s_stat_hook = fn; }
void nat_audio_task_clear(void) { s_alog_n = 0; s_alog_total = 0; }
unsigned nat_audio_task_total(void) { return s_alog_total; }
int nat_audio_task_log(AudioTask *out, int max)
{
    int n = s_alog_n < max ? s_alog_n : max;
    for (int i = 0; i < n; i++) out[i] = s_alog[i];
    return n;
}

int32_t nat_audio_task_submit(const AudioTask *task)
{
    if (task == NULL || task->blocks == 0 || task->commands == NULL) return 0;
    if (s_alog_n < NAT_AUDIO_LOG) s_alog[s_alog_n++] = *task;
    s_alog_total++;
    if (s_stat_hook) s_stat_hook();
    if (s_asink) s_asink(task, s_asink_ud);
    return 1;
}


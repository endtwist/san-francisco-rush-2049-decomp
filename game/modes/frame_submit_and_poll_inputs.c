/*
 * frame_submit_and_poll_inputs — one frame step: waits for the display message, then reads the controllers.
 *
 * Sets the flag bytes gGameStateFlag = 1 and game_update_active = 0, posts a message (type 2750) to
 * the display thread's request queue (SERVICE_QUEUE_FRAME_REQUEST), then waits for a message on its reply queue (SERVICE_QUEUE_FRAME_REPLY; once
 * without blocking, once blocking) and drains any more. It then sets game_update_active = 1 and
 * frame_begun = 0, copies the display list cursor gfxp to frame_dl_start, calls viUpdateTime,
 * process_inputs and frame_callbacks_run. The state change code calls it three times
 * after entering state 1 to settle the frame timing.
 *
 * ROM: 0x800C9AE0 (256 bytes)
 * Native: the flags are gGameStateFlag, game_update_active.flag and frame_begun.flag; gfxp is the display list cursor gfxp, whose word the
 * original copies into the pointer frame_dl_start. The queues are platform handles (service_queues.h); the request is the display request record
 * frame_request_msg (the original's lies in this function's frame, sp - 0x28 at entry: the display thread reads its type while this thread waits),
 * the reply message is not used.
 */
#include "native/service_queues.h"
#include "boot/boot_vi.h"


void pp_frame_submit_and_poll_inputs(void);
void process_inputs(void);
void frame_callbacks_run(void);

void pp_frame_submit_and_poll_inputs(void)
{
    FrameMsg *message = frame_request_msg();
    OSMesg reply = NULL;

    gGameStateFlag = 1;
    message->type = FRAME_MSG_REQUEST;
    osSendMesg(service_queue(SERVICE_QUEUE_FRAME_REQUEST), message, OS_MESG_BLOCK);
    game_update_active.flag = 0;
    (void)osRecvMesg(service_queue(SERVICE_QUEUE_FRAME_REPLY), &reply, OS_MESG_NOBLOCK);
    osRecvMesg(service_queue(SERVICE_QUEUE_FRAME_REPLY), &reply, OS_MESG_BLOCK);
    while (osRecvMesg(service_queue(SERVICE_QUEUE_FRAME_REPLY), &reply, OS_MESG_NOBLOCK) != -1) {
    }
    game_update_active.flag = 1;
    frame_begun.flag = 0;
    frame_dl_start = gfxp;
    viUpdateTime();
    process_inputs();
    frame_callbacks_run();
}

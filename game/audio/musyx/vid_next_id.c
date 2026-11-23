/*
 * vid_next_id — MusyX synth: returns the next value of the voice id counter
 * (vid_list.next_id), skipping 0xFFFFFFFF.
 *
 * ROM: 0x8001EAEC (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

u32 pp_vid_next_id(void);

u32 pp_vid_next_id(void)
{
    {
        u32 value;
        do
            {
                value = vid_list.next_id++;
            }
        while (value == 4294967295u);
        return value;
    }
}

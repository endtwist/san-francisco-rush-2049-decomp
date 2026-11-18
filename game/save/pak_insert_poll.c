/*
 * pak_insert_poll — tracks pak insertion for each of the four ports.
 *
 * Does nothing until the pak system is active (0x8011EAE0). Per port it
 * reads the controller status byte at 0x80149440 + port * 4 + 2: with
 * bit 0 set and bit 1 clear the port's inserted byte (record +2) is set;
 * otherwise a previously inserted pak is cleared and the changed byte
 * (record +3) is set so pak_poll re-reads the port.
 *
 * ROM: 0x800A43FC (212 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_pak_insert_poll(void);

void pp_pak_insert_poll(void)
{
    {
        s32 i;
        if (LD(st_pak.active))
            {
                for (i = 0; i < 4; i++)
                    {
                        if ((LD(cont_status, i, status) & 1) && !(LD(cont_status, i, status) & 2))
                            {
                                if (!LD(paks, i, inserted))
                                    {
                                        ST(paks, i, inserted, 1);
                                    }
                            }
                        else
                            if (LD(paks, i, inserted))
                                {
                                    ST(paks, i, inserted, 0);
                                    ST(paks, i, changed, 1);
                                }
                    }
            }
    }
}

PPRet pp_thunk_pak_insert_poll(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_pak_insert_poll();
    return r;
}
const PPPortInfo pp_info_pak_insert_poll = { "pak_insert_poll", 0x800A43FCu, "", 'v', 32, pp_thunk_pak_insert_poll, 'g' };

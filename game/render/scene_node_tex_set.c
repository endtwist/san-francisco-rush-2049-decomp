/*
 * scene_node_tex_set — sets one or all of a scene node's texture words.
 *
 * Sets a texture word of scene node `node_index`. With `word` < 0 the value `value` is stored in all four texture pointers (tex[] of the node);
 * otherwise only in entry number `word`. The value is the texture record (NULL: none).
 *
 * ROM: 0x8008D870 (104 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word)
{
    ModelRec *node;
    s32 i;

    /* Node -1: a known bug of the original (references/battle-mode.md, "Known bug: the battle HUD's stray texture write"). With the
     * resurrect-in-place cheat, a battle player killed while holding weapon 0 or 1 who takes a pickup of the same kind in the last dead
     * frame keeps the HUD's released (-1) marker handles; its next fire draws the ring through node -1, and the original writes the
     * texture address into the record before models[0]: ghost_refs_a.count/.first/.last and steady_cam_leg_time[0]. The next screen
     * that walks that list (PLAYERS) follows the texture's texels as a node and the console froze. Reproduction:
     * tools/playable/scripts/playthru/u1_battle2p.txt (five pokes in its header); on the emulator (mupen64plus, the m64cov session
     * tools/coverage/sessions/_u1_battle2p_emu.txt) the same write lands and the game stops at the PLAYERS press. Decision of the
     * owner: native stops here with this fault. */
    if (node_index == -1)
        pp_fault("scene_node_tex_set: node -1, the original's battle HUD stray write (resurrect-in-place cheat only; it froze the "
                 "original console on the next PLAYERS screen)", (u32)word);
    node = &ARRAY_AT(models, node_index);

    if (word < 0) {
        for (i = 0; i < 4; i++)
            node->tex[i] = tex;
        return;
    }
    ARRAY_AT(node->tex, word) = tex;
}

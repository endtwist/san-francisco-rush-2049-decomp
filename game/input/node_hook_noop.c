/*
 * node_hook_noop — empty hook that takes a node and does nothing.
 *
 * Callers (snd_listener_vectors_set, the sound-listener free path) pass a node pointer and ignore the result.
 *
 * ROM: 0x800D52CC (8 bytes)
 */

void pp_node_hook_noop(const void *node);

void pp_node_hook_noop(const void *node)
{
    (void)node;
}

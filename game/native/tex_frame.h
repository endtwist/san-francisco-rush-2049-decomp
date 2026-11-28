/*
 * tex_frame.h -- the frame of a flipbook item (TexItem.output).
 */
#ifndef NATIVE_TEX_FRAME_H
#define NATIVE_TEX_FRAME_H
#include <stdint.h>

/* What a flipbook item shows when its sequence reaches it; the original keeps one word. A sequence whose texture has the flipbook-image flag
 * (NlTexture.flags bit 27) swaps the texture's image pointer: the frame is the item texture's image (.image, .word 0). Any other texture is drawn by a
 * display list whose set-image command the sequence rewrites: the frame is the command word the item texture's own list held (.word, .image NULL), an
 * address word of the display list in the form the list held it (physical, or KSEG0), or TEX_FRAME_NO_IMAGE for a list with no set-image command.
 * The original's word is .word when it is set, else the image's address. A frame made from the original's word has both: .word the word and .image the
 * place it names (NULL for a word that names none), so either reader finds its frame. .word comes first: the member's word as a plain u32 is .word. */
#define TEX_FRAME_IMAGE_FLAG 0x08000000u
#define TEX_FRAME_NO_IMAGE 0xDFu            /* the end-of-list opcode the original's walk returns for a list with no set-image command */
typedef struct TexFrame { uint32_t word; const uint8_t *image; } TexFrame;

#endif

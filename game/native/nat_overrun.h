/*
 * nat_overrun.h -- the element an index past the end of a native array names: what the original's address names there.
 *
 * The original forms base + index * stride with no bound, so an index past its table reads and writes the bytes that lie there: the next global, a
 * member of a record further on, heap bytes, bytes the model gives no member. NAT_AT (nat_bounds.h) hands such an index to nat_overrun_at, which
 * finds the array's place in the original (a root of the layout table, an array member of a root element or of a record over a heap payload), the
 * address the index names, and the element of the array's type there:
 *   - the native object itself when one of that type starts there (a root element or heap record of the record type, a scalar member of the same
 *     width: reads and writes are the object's);
 *   - for a record over heap bytes, the heap's view of that type at the place (nat_heap_view);
 *   - otherwise an overrun view: an element decoded from the original's bytes at the address, each byte from the home the model gives it (a root
 *     member through the record codec, an arena byte, a foreign run byte, else a loose byte: one the model holds nowhere). The bytes the code changes
 *     in a view go back to their homes (only those bytes) before the next overrun element is handed out and at nat_overrun_flush (the export of the
 *     test programs); the other live views over those bytes read them again, and a view handed out again is read again. A view the code did not
 *     change costs its encoding only. A byte that the view and another path both changed is a conflict (pp_fault); a write back over a view
 *     that holds changes of its own is counted (nat_overrun_stale).
 * An array with no place in the original (a host-only table, a local) keeps the fault "native array index out of range".
 *
 *   nat_overrun_at(first, elem_size, index, line)   element `index` (as the original's 32-bit index arithmetic forms it) of the array whose element 0
 *                                                   is `first`, elements of elem_size host bytes
 *   nat_overrun_flush()                             the overrun views' changed bytes into their homes; the views read again
 *   nat_overrun_origin(p, &word)                    the original's address of a member of a live overrun view (0: p is in none)
 *   nat_overrun_stale()                             bytes another path changed under a live view since the start (a measure for the harness)
 *   nat_loose_bytes_load(at, bytes, n)              a load put bytes (NULL: zeros) at the original's [at, at + n): what a loose byte there holds
 *   nat_original_bytes(place, off, dst, n, line)    the original's n bytes at the address of `place` + off (32-bit arithmetic), each from its home:
 *                                                   what a decoder of big-endian bytes (a road table) reads past its block
 *   nat_original_bytes_write(place, off, src, n, line)  the same bytes written into their homes (a byte image written past its block)
 */
#ifndef NAT_OVERRUN_H
#define NAT_OVERRUN_H
#include <stddef.h>
#include "pp_rt.h"

void *nat_overrun_at(const void *first, size_t elem_size, u32 index, unsigned line);
/* row `index` of a table whose rows the model keeps as separate roots (row 0 and row 1 name the original's row stride): the element of row_size host
 * bytes the original's row address names */
void *nat_overrun_row(const void *row0, const void *row1, size_t row_size, u32 index, unsigned line);
void nat_overrun_flush(void);
u32 nat_overrun_stale(void);
int nat_overrun_origin(const void *p, u32 *word);
void nat_loose_bytes_load(u32 at, const u8 *bytes, u32 n);
void nat_original_bytes(const void *place, u32 off, u8 *dst, u32 n, unsigned line);
void nat_original_bytes_write(const void *place, u32 off, const u8 *src, u32 n, unsigned line);

#endif

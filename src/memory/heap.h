/*
 * heap.h — bump-pointer slab allocator.
 *
 * All Lisp heap objects live in slabs owned by this module. Each
 * allocation is preceded by a one-word block header recording its size,
 * which lets the garbage collector walk the heap linearly at sweep time.
 */
#ifndef CL_HEAP_H
#define CL_HEAP_H

#include <stddef.h>
#include "types/object.h"

void cl_heap_init(void);

/* Allocate `bytes` of zeroed, 8-byte-aligned storage. Panics on OOM. */
void *cl_alloc(size_t bytes);

/*
 * Allocate a heap object of `total_bytes` (which must include the
 * leading GCHeader), set its type tag, and return it as a tagged
 * LispObject (TAG_SYMBOL for symbols, TAG_POINTER otherwise).
 */
LispObject cl_alloc_typed(CLType tag, size_t total_bytes);

/* Bytes currently allocated to live (non-freed) blocks. */
size_t cl_heap_bytes_used(void);

/*
 * Hook invoked at the top of cl_alloc(). The GC installs itself here so
 * allocation can trigger collection; NULL (the default) disables it.
 */
extern void (*cl_heap_gc_hook)(void);

/* ── GC sweep support ──────────────────────────────────────────────── */

/*
 * Linear heap walk over all live (non-freed) blocks. The iterator is
 * advanced past a block before that block is returned, so the caller
 * may free the returned object during the walk.
 */
typedef struct {
    void  *slab;    /* opaque; current Slab being walked */
    size_t offset;  /* offset of the next block header   */
} CLHeapIter;

void  cl_heap_iter_init(CLHeapIter *it);
void *cl_heap_iter_next(CLHeapIter *it);   /* next payload, or NULL at end */

/* Return a block to the free list. Returns the payload bytes reclaimed. */
size_t cl_heap_free_obj(void *payload);

#endif /* CL_HEAP_H */

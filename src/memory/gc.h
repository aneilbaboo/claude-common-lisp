/*
 * gc.h — tri-color mark-and-sweep garbage collector.
 *
 * White = unmarked, grey = marked and on the work queue, black =
 * marked with all children traced. After the mark phase, white heap
 * objects are unreachable and are swept back to the heap free list.
 */
#ifndef CL_GC_H
#define CL_GC_H

#include "types/object.h"

/* GCHeader.flags bits. */
#define GC_FLAG_MARK  ((uint32_t)1u << 0)  /* white→grey→black during collection */
#define GC_FLAG_PIN   ((uint32_t)1u << 1)  /* do not move (or sweep); used for FFI */
#define GC_FLAG_FINAL ((uint32_t)1u << 2)  /* run finalizer before freeing */

/* Install the allocation-pressure hook into the heap. Idempotent. */
void gc_init(void);

/* ── Root registration ─────────────────────────────────────────────── */
void gc_add_root(LispObject *slot);
void gc_remove_root(LispObject *slot);

/* ── Write barrier (no-op in phase 1; for a generational upgrade) ──── */
void gc_barrier(LispObject parent, LispObject child);
#define GC_WRITE(obj, field, val) \
    ((obj)->field = (val), gc_barrier((LispObject)(uintptr_t)(obj), (LispObject)(val)))

/* ── Per-type trace callbacks ──────────────────────────────────────── */
typedef void (*GCTrace)(LispObject obj, void (*mark)(LispObject));
void gc_register_trace(CLType tag, GCTrace fn);

/* ── Finalizers ────────────────────────────────────────────────────── */
typedef void (*GCFinalizer)(LispObject obj);
void gc_set_finalizer(LispObject obj, GCFinalizer fn);  /* sets GC_FLAG_FINAL */

/* ── Pinning (FFI) ─────────────────────────────────────────────────── */
void gc_pin(LispObject obj);    /* pinned objects survive collection */
void gc_unpin(LispObject obj);

/* ── Collection ────────────────────────────────────────────────────── */
void gc_collect(void);

typedef struct {
    size_t collections;    /* total collections so far          */
    size_t objects_freed;  /* of the most recent collection ... */
    size_t bytes_freed;
    size_t objects_live;
    size_t bytes_live;
} GCStats;
GCStats gc_stats(void);

#endif /* CL_GC_H */

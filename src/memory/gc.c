#include "memory/gc.h"
#include "memory/heap.h"

#include <stdio.h>
#include <stdlib.h>

#define GC_INITIAL_THRESHOLD (8u * 1024u * 1024u)  /* 8 MB */

/* ── Internal state (the GC's bookkeeping lives in malloc, not the
      Lisp heap, so collection never allocates Lisp objects) ─────────── */

static GCTrace tracers[T_TYPE_COUNT];

static LispObject **roots = NULL;
static size_t root_count = 0, root_capacity = 0;

typedef struct {
    GCHeader   *ptr;
    GCFinalizer fn;
} FinalizerEntry;
static FinalizerEntry *finalizers = NULL;
static size_t finalizer_count = 0, finalizer_capacity = 0;

static LispObject *grey_stack = NULL;   /* marked, children not yet traced */
static size_t grey_count = 0, grey_capacity = 0;

static size_t  gc_threshold = GC_INITIAL_THRESHOLD;
static int     in_collection = 0;
static GCStats stats;

static void *xrealloc(void *p, size_t bytes) {
    void *q = realloc(p, bytes);
    if (!q) {
        fprintf(stderr, "cl: fatal: out of memory in GC bookkeeping\n");
        abort();
    }
    return q;
}

/* Recover the tagged LispObject for a header found by a heap walk. */
static LispObject obj_from_header(GCHeader *h) {
    uintptr_t tag = (h->type == T_SYMBOL) ? TAG_SYMBOL : TAG_POINTER;
    return (LispObject)((uintptr_t)h | tag);
}

/* ── Marking ───────────────────────────────────────────────────────── */

static void gc_mark(LispObject o) {
    if (!IS_HEAP_OBJECT(o)) return;       /* immediates have no storage */
    GCHeader *h = OBJ_HEADER(o);
    if (h->flags & GC_FLAG_MARK) return;  /* already grey or black */
    h->flags |= GC_FLAG_MARK;             /* white → grey */
    if (grey_count == grey_capacity) {
        grey_capacity = grey_capacity ? grey_capacity * 2 : 256;
        grey_stack = xrealloc(grey_stack, grey_capacity * sizeof(*grey_stack));
    }
    grey_stack[grey_count++] = o;
}

static void trace_grey_objects(void) {
    while (grey_count > 0) {
        LispObject o = grey_stack[--grey_count];  /* grey → black */
        GCTrace fn = tracers[OBJ_TYPE(o)];
        if (fn) fn(o, gc_mark);
    }
}

/* ── Sweeping ──────────────────────────────────────────────────────── */

static void run_finalizer(GCHeader *h) {
    for (size_t i = 0; i < finalizer_count; i++) {
        if (finalizers[i].ptr == h) {
            GCFinalizer fn = finalizers[i].fn;
            finalizers[i] = finalizers[--finalizer_count];
            h->flags &= ~(uint32_t)GC_FLAG_FINAL;  /* fire exactly once */
            fn(obj_from_header(h));
            return;
        }
    }
}

static void sweep(void) {
    stats.objects_freed = 0;
    stats.bytes_freed = 0;
    stats.objects_live = 0;

    CLHeapIter it;
    cl_heap_iter_init(&it);
    GCHeader *h;
    while ((h = cl_heap_iter_next(&it)) != NULL) {
        if (h->flags & GC_FLAG_MARK) {
            h->flags &= ~(uint32_t)GC_FLAG_MARK;  /* reset for next cycle */
            stats.objects_live++;
        } else {
            if (h->flags & GC_FLAG_FINAL) run_finalizer(h);
            stats.bytes_freed += cl_heap_free_obj(h);
            stats.objects_freed++;
        }
    }
    stats.bytes_live = cl_heap_bytes_used();
}

/* ── Collection ────────────────────────────────────────────────────── */

void gc_collect(void) {
    if (in_collection) return;
    in_collection = 1;

    for (size_t i = 0; i < root_count; i++)
        gc_mark(*roots[i]);

    /* Pinned objects survive regardless of reachability. */
    CLHeapIter it;
    cl_heap_iter_init(&it);
    GCHeader *h;
    while ((h = cl_heap_iter_next(&it)) != NULL)
        if (h->flags & GC_FLAG_PIN)
            gc_mark(obj_from_header(h));

    trace_grey_objects();
    sweep();
    stats.collections++;

    /* Grow the trigger threshold when a cycle reclaims little. */
    if (stats.bytes_freed < stats.bytes_live / 4)
        gc_threshold *= 2;

    in_collection = 0;
}

static void gc_pressure_hook(void) {
    if (!in_collection && cl_heap_bytes_used() > gc_threshold)
        gc_collect();
}

void gc_init(void) {
    cl_heap_init();
    cl_heap_gc_hook = gc_pressure_hook;
}

/* ── Public bookkeeping API ────────────────────────────────────────── */

void gc_add_root(LispObject *slot) {
    if (root_count == root_capacity) {
        root_capacity = root_capacity ? root_capacity * 2 : 64;
        roots = xrealloc(roots, root_capacity * sizeof(*roots));
    }
    roots[root_count++] = slot;
}

void gc_remove_root(LispObject *slot) {
    for (size_t i = 0; i < root_count; i++) {
        if (roots[i] == slot) {
            roots[i] = roots[--root_count];
            return;
        }
    }
}

void gc_barrier(LispObject parent, LispObject child) {
    /* No-op in phase 1; needed for a future generational collector. */
    (void)parent;
    (void)child;
}

void gc_register_trace(CLType tag, GCTrace fn) {
    if ((size_t)tag < T_TYPE_COUNT) tracers[tag] = fn;
}

void gc_set_finalizer(LispObject obj, GCFinalizer fn) {
    if (!IS_HEAP_OBJECT(obj)) return;
    GCHeader *h = OBJ_HEADER(obj);
    for (size_t i = 0; i < finalizer_count; i++) {
        if (finalizers[i].ptr == h) {
            finalizers[i].fn = fn;
            return;
        }
    }
    if (finalizer_count == finalizer_capacity) {
        finalizer_capacity = finalizer_capacity ? finalizer_capacity * 2 : 64;
        finalizers = xrealloc(finalizers, finalizer_capacity * sizeof(*finalizers));
    }
    finalizers[finalizer_count].ptr = h;
    finalizers[finalizer_count].fn = fn;
    finalizer_count++;
    h->flags |= GC_FLAG_FINAL;
}

void gc_pin(LispObject obj) {
    if (IS_HEAP_OBJECT(obj)) OBJ_HEADER(obj)->flags |= GC_FLAG_PIN;
}

void gc_unpin(LispObject obj) {
    if (IS_HEAP_OBJECT(obj)) OBJ_HEADER(obj)->flags &= ~(uint32_t)GC_FLAG_PIN;
}

GCStats gc_stats(void) {
    return stats;
}

/* Hand-rolled unit tests for the tri-color mark-and-sweep collector. */
#include <stdio.h>

#include "memory/gc.h"
#include "memory/heap.h"
#include "types/object.h"

static int failures = 0;
#define ASSERT(cond) do { \
    if (!(cond)) { \
        failures++; \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

/* A stand-in cons until /types lands; the GC only sees the tracer. */
typedef struct {
    GCHeader hdr;
    LispObject car, cdr;
} TestCons;

static void trace_cons(LispObject o, void (*mark)(LispObject)) {
    TestCons *c = PTR_OF(o);
    mark(c->car);
    mark(c->cdr);
}

static LispObject make_cons(LispObject car, LispObject cdr) {
    LispObject o = cl_alloc_typed(T_CONS, sizeof(TestCons));
    TestCons *c = PTR_OF(o);
    c->car = car;
    c->cdr = cdr;
    return o;
}

static LispObject root_slots[6];
static int finalized_count = 0;

static void count_finalizer(LispObject o) {
    (void)o;
    finalized_count++;
}

static void test_roots_and_sweep(void) {
    /* Allocate 10 000 conses, root only 5; collection must free 9 995. */
    for (int i = 0; i < 5; i++) {
        root_slots[i] = NIL;
        gc_add_root(&root_slots[i]);
    }
    for (int i = 0; i < 10000; i++) {
        LispObject c = make_cons(MAKE_FIXNUM(i), NIL);
        if (i % 2000 == 0) root_slots[i / 2000] = c;
    }
    gc_collect();
    GCStats s = gc_stats();
    ASSERT(s.objects_freed == 9995);
    ASSERT(s.objects_live == 5);
}

static void test_transitive_reachability(void) {
    /* A 10-deep chain rooted only at its head must fully survive. */
    LispObject chain = NIL;
    for (int i = 0; i < 10; i++)
        chain = make_cons(MAKE_FIXNUM(i), chain);
    root_slots[5] = chain;
    gc_add_root(&root_slots[5]);
    gc_collect();
    GCStats s = gc_stats();
    ASSERT(s.objects_freed == 0);
    ASSERT(s.objects_live == 15);  /* 5 from previous test + chain of 10 */

    /* Verify chain contents survived the sweep intact. */
    TestCons *c = PTR_OF(root_slots[5]);
    ASSERT(FIXNUM_VAL(c->car) == 9);

    /* Dropping every root frees everything. */
    for (int i = 0; i < 6; i++)
        gc_remove_root(&root_slots[i]);
    gc_collect();
    s = gc_stats();
    ASSERT(s.objects_freed == 15);
    ASSERT(s.objects_live == 0);
}

static void test_finalizers(void) {
    /* A finalizer fires exactly once per object, before its memory is
       freed, and never again on later collections. */
    finalized_count = 0;
    for (int i = 0; i < 100; i++) {
        LispObject c = make_cons(NIL, NIL);
        gc_set_finalizer(c, count_finalizer);
    }
    gc_collect();
    ASSERT(finalized_count == 100);
    gc_collect();
    ASSERT(finalized_count == 100);

    /* A rooted finalizable object is not finalized while reachable. */
    root_slots[0] = make_cons(NIL, NIL);
    gc_set_finalizer(root_slots[0], count_finalizer);
    gc_add_root(&root_slots[0]);
    gc_collect();
    ASSERT(finalized_count == 100);
    gc_remove_root(&root_slots[0]);
    root_slots[0] = NIL;
    gc_collect();
    ASSERT(finalized_count == 101);
}

static void test_pinning(void) {
    /* Pinned objects survive collection without any root. */
    LispObject c = make_cons(MAKE_FIXNUM(7), NIL);
    gc_pin(c);
    gc_collect();
    GCStats s = gc_stats();
    ASSERT(s.objects_live == 1);
    ASSERT(FIXNUM_VAL(((TestCons *)PTR_OF(c))->car) == 7);

    gc_unpin(c);
    gc_collect();
    s = gc_stats();
    ASSERT(s.objects_freed == 1);
    ASSERT(s.objects_live == 0);
}

int main(void) {
    cl_heap_init();
    gc_init();
    gc_register_trace(T_CONS, trace_cons);

    test_roots_and_sweep();
    test_transitive_reachability();
    test_finalizers();
    test_pinning();

    if (failures == 0) printf("test_gc: all tests passed\n");
    return failures;
}

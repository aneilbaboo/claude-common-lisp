/* Hand-rolled unit tests for the slab allocator. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "memory/heap.h"
#include "types/object.h"

static int failures = 0;
#define ASSERT(cond) do { \
    if (!(cond)) { \
        failures++; \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

int main(void) {
    cl_heap_init();

    /* Alignment and zeroing. */
    for (size_t sz = 1; sz <= 257; sz += 8) {
        unsigned char *p = cl_alloc(sz);
        ASSERT(((uintptr_t)p & 7) == 0);
        int zeroed = 1;
        for (size_t i = 0; i < sz; i++)
            if (p[i]) zeroed = 0;
        ASSERT(zeroed);
    }

    /* Typed allocation sets the header and pointer tag. */
    LispObject c = cl_alloc_typed(T_CONS, sizeof(GCHeader) + 2 * sizeof(LispObject));
    ASSERT(TAG_OF(c) == TAG_POINTER);
    ASSERT(OBJ_TYPE(c) == T_CONS);
    ASSERT(IS_CONS(c));
    ASSERT(!IS_NIL(c));

    LispObject s = cl_alloc_typed(T_SYMBOL, sizeof(GCHeader) + 6 * sizeof(LispObject));
    ASSERT(TAG_OF(s) == TAG_SYMBOL);
    ASSERT(IS_SYMBOL(s));

    /* Accounting, free, and reuse. */
    size_t before = cl_heap_bytes_used();
    void *p = cl_alloc(64);
    ASSERT(cl_heap_bytes_used() == before + 64);
    size_t reclaimed = cl_heap_free_obj(p);
    ASSERT(reclaimed == 64);
    ASSERT(cl_heap_bytes_used() == before);
    void *q = cl_alloc(64);
    ASSERT(q == p);  /* free list reuses the freed block */

    /* Immediates round-trip through the tag scheme. */
    ASSERT(FIXNUM_VAL(MAKE_FIXNUM(42)) == 42);
    ASSERT(FIXNUM_VAL(MAKE_FIXNUM(-42)) == -42);
    ASSERT(FIXNUM_VAL(MAKE_FIXNUM((intptr_t)1 << 59)) == (intptr_t)1 << 59);
    ASSERT(CHAR_VAL(MAKE_CHAR('A')) == 'A');
    ASSERT(CHAR_VAL(MAKE_CHAR(0x1F600)) == 0x1F600);  /* astral plane */
    ASSERT(IS_FIXNUM(MAKE_FIXNUM(0)));
    ASSERT(!IS_HEAP_OBJECT(MAKE_FIXNUM(7)));
    ASSERT(IS_NIL(NIL));
    ASSERT(!IS_HEAP_OBJECT(NIL));

    if (failures == 0) printf("test_heap: all tests passed\n");
    return failures;
}

#include "memory/heap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SLAB_SIZE        (32u * 1024u * 1024u)  /* 32 MB initial heap */
#define ALIGN_UP(n)      (((n) + 7u) & ~(size_t)7u)
#define BLOCK_FREE_BIT   ((size_t)1)
#define BLOCK_SIZE_OF(h) ((h) & ~BLOCK_FREE_BIT)

/*
 * Slab data layout: a sequence of blocks, each a size_t header word
 * (payload size in bytes, bit 0 = free) followed by the payload.
 * data[] starts 8-aligned and all sizes are multiples of 8, so every
 * payload is 8-aligned.
 */
typedef struct Slab {
    struct Slab *next;
    size_t       capacity;  /* bytes available in data[] */
    size_t       bump;      /* offset of first unused byte */
    unsigned char data[];
} Slab;

static Slab  *slab_list   = NULL;  /* newest first */
static size_t bytes_used  = 0;     /* live payload bytes */
static int    initialized = 0;

void (*cl_heap_gc_hook)(void) = NULL;

static void heap_panic(const char *msg) {
    fprintf(stderr, "cl: fatal heap error: %s\n", msg);
    abort();
}

static Slab *slab_new(size_t capacity) {
    Slab *s = malloc(sizeof(Slab) + capacity);
    if (!s) heap_panic("out of memory allocating heap slab");
    s->next = slab_list;
    s->capacity = capacity;
    s->bump = 0;
    slab_list = s;
    return s;
}

void cl_heap_init(void) {
    if (initialized) return;
    slab_new(SLAB_SIZE);
    initialized = 1;
}

void *cl_alloc(size_t bytes) {
    if (!initialized) cl_heap_init();
    if (cl_heap_gc_hook) cl_heap_gc_hook();

    size_t size = ALIGN_UP(bytes ? bytes : 8);
    size_t block = sizeof(size_t) + size;

    Slab *s = slab_list;
    if (s->bump + block > s->capacity) {
        size_t cap = block > SLAB_SIZE ? block : SLAB_SIZE;
        s = slab_new(cap);
    }

    size_t *hdr = (size_t *)(void *)(s->data + s->bump);
    s->bump += block;
    *hdr = size;
    void *payload = hdr + 1;
    memset(payload, 0, size);
    bytes_used += size;
    return payload;
}

LispObject cl_alloc_typed(CLType tag, size_t total_bytes) {
    if (total_bytes < sizeof(GCHeader))
        heap_panic("cl_alloc_typed: size smaller than GCHeader");
    GCHeader *h = cl_alloc(total_bytes);
    h->type = (uint32_t)tag;
    h->flags = 0;
    uintptr_t ptr_tag = (tag == T_SYMBOL) ? TAG_SYMBOL : TAG_POINTER;
    return (LispObject)((uintptr_t)h | ptr_tag);
}

size_t cl_heap_bytes_used(void) {
    return bytes_used;
}

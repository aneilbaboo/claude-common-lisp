/*
 * object.h — universal LispObject tagged-pointer layout.
 *
 * A LispObject is a 64-bit word whose low 3 bits are a type tag.
 * Heap objects are 8-byte aligned, so pointer tags lose no information.
 */
#ifndef CL_OBJECT_H
#define CL_OBJECT_H

#include <stdint.h>
#include <stddef.h>

typedef uintptr_t LispObject;

/* ── Pointer tags (low 3 bits) ─────────────────────────────────────── */
enum {
    TAG_POINTER   = 0,  /* cons and all other heap objects             */
    TAG_FIXNUM    = 1,  /* 61-bit signed integer, value in bits 3..63  */
    TAG_CHAR      = 2,  /* 21-bit Unicode code point in bits 3..23     */
    TAG_FLOAT     = 3,  /* unboxed short float (payload in bits 3..63) */
    TAG_SYMBOL    = 4,  /* GC-managed symbol pointer                   */
    /* 5, 6 unused */
    TAG_IMMEDIATE = 7   /* NIL, T, UNBOUND, EOF and other sentinels    */
};

#define TAG_MASK ((uintptr_t)7)
#define TAG_OF(o)  ((uintptr_t)(o) & TAG_MASK)
#define PTR_OF(o)  ((void *)((uintptr_t)(o) & ~TAG_MASK))

/* NIL: an unambiguous, non-zero immediate (tag 7, payload 1). */
#define NIL ((LispObject)0x0F)

/* ── Heap object type codes (stored in the GCHeader word) ──────────── */
typedef enum {
    T_INVALID = 0,
    T_SYMBOL,
    T_CONS,
    T_FIXNUM,
    T_CHAR,
    T_FLOAT,
    T_VECTOR,
    T_STRING,
    T_FUNCTION,
    T_STREAM,
    T_PACKAGE,
    T_READTABLE,
    T_HASHTABLE,
    T_CONDITION,
    T_BIGNUM,
    T_RATIO,
    T_COMPLEX,
    T_ARRAY,
    T_GENERIC_FUNCTION,
    T_METHOD,
    T_CLASS,
    T_TYPE_COUNT
} CLType;

/*
 * Every heap-allocated object begins with this header.
 * The flags word is owned by the garbage collector (see memory/gc.h).
 */
typedef struct {
    uint32_t type;   /* a CLType */
    uint32_t flags;
} GCHeader;

#define OBJ_HEADER(o) ((GCHeader *)PTR_OF(o))
#define OBJ_TYPE(o)   ((CLType)OBJ_HEADER(o)->type)

/* True for any tagged word that refers to a heap object. */
static inline int IS_HEAP_OBJECT(LispObject o) {
    uintptr_t tag = TAG_OF(o);
    return (tag == TAG_POINTER || tag == TAG_SYMBOL) && PTR_OF(o) != NULL;
}

static inline int HEAP_TYPE_P(LispObject o, CLType t) {
    return IS_HEAP_OBJECT(o) && OBJ_TYPE(o) == t;
}

/* ── Immediate constructors / accessors ────────────────────────────── */
static inline LispObject MAKE_FIXNUM(intptr_t n) {
    return ((LispObject)n << 3) | TAG_FIXNUM;
}
static inline intptr_t FIXNUM_VAL(LispObject o) {
    return (intptr_t)o >> 3;   /* arithmetic shift restores the sign */
}

static inline LispObject MAKE_CHAR(uint32_t codepoint) {
    return ((LispObject)(codepoint & 0x1FFFFF) << 3) | TAG_CHAR;
}
static inline uint32_t CHAR_VAL(LispObject o) {
    return (uint32_t)((o >> 3) & 0x1FFFFF);
}

/* ── Predicates ────────────────────────────────────────────────────── */
#define IS_NIL(o)      ((LispObject)(o) == NIL)
#define IS_FIXNUM(o)   (TAG_OF(o) == TAG_FIXNUM)
#define IS_CHAR(o)     (TAG_OF(o) == TAG_CHAR)
#define IS_CONS(o)     HEAP_TYPE_P((o), T_CONS)
#define IS_SYMBOL(o)   (TAG_OF(o) == TAG_SYMBOL && PTR_OF(o) != NULL)
#define IS_STRING(o)   HEAP_TYPE_P((o), T_STRING)

static inline int IS_FUNCTION(LispObject o) {
    return IS_HEAP_OBJECT(o) &&
           (OBJ_TYPE(o) == T_FUNCTION || OBJ_TYPE(o) == T_GENERIC_FUNCTION);
}

static inline int IS_NUMBER(LispObject o) {
    if (TAG_OF(o) == TAG_FIXNUM || TAG_OF(o) == TAG_FLOAT) return 1;
    if (!IS_HEAP_OBJECT(o)) return 0;
    switch (OBJ_TYPE(o)) {
    case T_BIGNUM: case T_RATIO: case T_FLOAT: case T_COMPLEX:
        return 1;
    default:
        return 0;
    }
}

#endif /* CL_OBJECT_H */

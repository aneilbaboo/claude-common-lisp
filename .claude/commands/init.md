Purpose: scaffold the entire directory tree and Makefile from scratch.

Create the directory structure shown in CLAUDE.md §Project layout.
Write a minimal Makefile with targets: all, release, test, repl, clean.
Write src/main.c with a stub main() that prints "CL/C booting…" and returns 0.
Write src/types/object.h with the core tagged-pointer LispObject definition:
  - Use a 64-bit uintptr_t with the low 3 bits as a type tag.
  - Tag values: 0=pointer/cons, 1=fixnum, 2=character, 3=unboxed-float,
    4=symbol-ptr (GC-managed), 5=unused, 6=unused, 7=immediate-other
  - Define NIL as ((LispObject)0x0F) — an unambiguous non-zero immediate.
  - Define T_SYMBOL, T_CONS, T_FIXNUM, T_CHAR, T_FLOAT, T_VECTOR,
    T_STRING, T_FUNCTION, T_STREAM, T_PACKAGE, T_READTABLE,
    T_HASHTABLE, T_CONDITION, T_BIGNUM, T_RATIO, T_COMPLEX,
    T_ARRAY, T_GENERIC_FUNCTION, T_METHOD, T_CLASS enum values
    stored in the heap header word.
  - Define accessor macros: FIXNUM_VAL, CHAR_VAL, TAG_OF, PTR_OF,
    IS_NIL, IS_CONS, IS_SYMBOL, IS_NUMBER, IS_STRING, IS_FUNCTION.
  - Define MAKE_FIXNUM(n), MAKE_CHAR(c) inline constructors.
Write src/memory/heap.c/h with a bump-pointer slab allocator:
  - cl_alloc(size_t bytes) → void*  (zeroed, 8-byte aligned)
  - cl_alloc_typed(CLType tag, size_t payload_bytes) → LispObject
  - A 32 MB initial heap; panics with a message if OOM.
Commit message: "scaffold: project skeleton, tagged pointer model, bump allocator"

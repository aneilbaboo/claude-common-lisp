# CL/C — Common Lisp Implementation in C

A from-scratch ANSI Common Lisp implementation in C99, targeting full CLHS 7.0 conformance, with a command-line REPL and a fully replaceable reader layer.

## Project layout

```
cl/
├── CLAUDE.md               ← this file
├── Makefile
├── src/
│   ├── main.c              ← REPL entry point
│   ├── memory/
│   │   ├── gc.c / gc.h     ← garbage collector (tri-color mark-and-sweep)
│   │   └── heap.c / heap.h ← slab allocator
│   ├── types/
│   │   ├── object.h        ← universal LispObject tagged-pointer layout
│   │   ├── cons.c/h
│   │   ├── symbol.c/h
│   │   ├── number.c/h      ← fixnum, bignum, ratio, float, complex
│   │   ├── character.c/h
│   │   ├── string.c/h
│   │   ├── vector.c/h
│   │   ├── array.c/h
│   │   ├── stream.c/h
│   │   ├── function.c/h    ← closure, compiled-function, generic-function
│   │   ├── package.c/h
│   │   ├── hashtable.c/h
│   │   ├── condition.c/h
│   │   └── readtable.c/h
│   ├── reader/
│   │   ├── reader.c/h      ← core reader loop (CLHS §2.2 algorithm)
│   │   ├── readtable.c/h   ← readtable object + char-syntax dispatch
│   │   ├── macros.c/h      ← standard macro chars: ( ) ' ` , ; " #
│   │   └── dispatch.c/h    ← # dispatch table
│   ├── eval/
│   │   ├── eval.c/h        ← recursive evaluator + TCO trampoline
│   │   ├── env.c/h         ← lexical + dynamic environment frames
│   │   ├── special.c/h     ← special operators: quote if let* flet …
│   │   ├── lambda.c/h      ← lambda list parsing (§3.4 all 7 kinds)
│   │   ├── apply.c/h       ← APPLY / FUNCALL
│   │   └── compiler/       ← (phase 2) bytecode compiler + VM
│   │       ├── compile.c/h
│   │       ├── bytecode.h
│   │       └── vm.c/h
│   ├── packages/
│   │   ├── package.c/h     ← package system (§11)
│   │   └── obarray.c/h     ← global symbol table
│   ├── builtins/
│   │   ├── control.c/h     ← PROGN BLOCK RETURN-FROM TAGBODY GO CATCH THROW
│   │   ├── data.c/h        ← CAR CDR CONS LIST etc.
│   │   ├── predicate.c/h   ← TYPEP EQ EQL EQUAL EQUALP
│   │   ├── numbers.c/h     ← full numeric tower §12
│   │   ├── strings.c/h     ← §16
│   │   ├── sequences.c/h   ← §17
│   │   ├── hashtables.c/h  ← §18
│   │   ├── io.c/h          ← §21 streams, READ, PRINT family
│   │   ├── system.c/h      ← §25 environment, TIME, ROOM
│   │   ├── conditions.c/h  ← §9 condition system
│   │   └── clos.c/h        ← §7 CLOS (phase 3)
│   ├── printer/
│   │   ├── print.c/h       ← WRITE / PRIN1 / PRINC / PPRINT
│   │   └── format.c/h      ← FORMAT (§22.3)
│   └── repl/
│       ├── repl.c/h        ← read-eval-print loop
│       └── readline.c/h    ← linenoise integration
├── lib/
│   ├── linenoise/          ← git submodule: line editing
│   └── bdwgc/              ← optional: Boehm GC (behind -DUSE_BDWGC)
├── lisp/
│   ├── init.lisp           ← boot forms loaded at startup
│   ├── reader.lisp         ← user-replaceable reader in Lisp
│   └── stdlib/
│       ├── loop.lisp       ← LOOP macro (§6.1)
│       ├── format.lisp     ← FORMAT helpers
│       └── clos.lisp       ← CLOS bootstrap
└── tests/
    ├── unit/               ← C-level unit tests (cmocka or hand-rolled)
    ├── conformance/        ← CLHS-derived test forms
    └── reader/             ← reader-replacement integration tests
```

## Build system

```makefile
# Makefile targets expected by all commands below
make            # build ./cl binary (debug, ASAN)
make release    # optimised, no ASAN
make test       # run tests/unit/ + tests/conformance/
make repl       # build + launch REPL
make clean
```

Compiler flags baseline:

```
CC = clang (or gcc)
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined
```

## Recommended build order

```
/init        # scaffold
/gc          # memory foundation
/types       # all type structs
/packages    # symbol interning
/reader      # reader + replaceable hooks  ← architectural milestone
/eval        # evaluator
/builtins    # library functions
/conditions  # error system
/printer     # output
/repl        # command-line REPL           ← first usable milestone
/loop        # LOOP macro in Lisp
/setf        # generalised references
/clos        # object system               ← full CLHS milestone
/compiler    # bytecode compiler + VM      ← performance milestone
/conformance # test suite
/ffi         # C interop (optional)
```

## Key invariants to maintain throughout

1. Reader hooks checked on every call to `cl_read`. If `cl_reader_hooks->read_fn` is set, delegate unconditionally.
2. GC barriers on every pointer store (`GC_WRITE` macro).
3. No C global mutable state except the GC heap (future thread-safety). Use dynamic variables for everything reader/printer related.
4. All errors signal conditions, never `abort()` or `exit()` from library code; only `main()` and the REPL top-level may exit.
5. Conformance over speed in phases 1–3; optimise in /compiler.

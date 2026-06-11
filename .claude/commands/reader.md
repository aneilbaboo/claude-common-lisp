Purpose: implement the standard reader (CLHS §2, §23) with a fully replaceable reader layer.

Implement src/reader/reader.c, readtable.c, macros.c, dispatch.c.

─── Core reader loop (§2.2) ────────────────────────────────────────────

LispObject cl_read(LispObject stream, int eof_error_p,
                   LispObject eof_value, int recursive_p);

Implement the 10-step algorithm from CLHS §2.2 exactly:
  Step 1:  Read char x; if EOF handle per eof_error_p/eof_value.
  Step 2:  Invalid char → signal READER-ERROR.
  Step 3:  Whitespace → discard, goto 1.
  Step 4:  Terminating/non-terminating macro char →
             call its reader macro function (LispObject fn)(stream, char).
             If fn returns 0 values, goto 1; else return value.
  Step 5:  Single escape → read next char y; begin token with y as
           constituent-only-alphabetic; goto step 8.
  Step 6:  Multiple escape → begin empty token; goto step 9.
  Step 7:  Constituent → apply readtable case; begin token; goto step 8.
  Steps 8/9: Accumulate token (see spec); handle escape sequences.
  Step 10: Convert completed token → number or symbol (§2.3).

Token → object conversion (§2.3):
  - Try parse as number: integer, ratio, float (see §2.3.1 Figure 2-9).
  - Potential number check (§2.3.1.1): if matches potential-number
    syntax but fails to parse as a valid number, signal READER-ERROR.
  - Otherwise: symbol — split on package:: or package: prefix,
    intern in appropriate package, apply readtable case transformation.
  - Lone dot in non-recursive context → READER-ERROR.

─── Standard macro characters (§2.4) ──────────────────────────────────

Implement all as C functions matching signature:
  typedef LispObject (*ReaderMacroFn)(LispObject stream, LispObject ch);

  ( — left paren: build list; handle dotted pair; detect lone dot.
  ) — right paren: return a sentinel (only valid inside list reader).
  ' — single quote: return (QUOTE <next-object>).
  ; — semicolon: consume until newline; return no values (0-return).
  " — double quote: build string; handle escape sequences
        \" \\ and all standard §2.4.5 escapes.
  ` — backquote: implement full backquote/quasiquote transformation
        (§2.4.6): `,` → UNQUOTE, `,@` → UNQUOTE-SPLICING,
        nested backquote depth tracking.
  , — comma: only valid inside backquote; signal READER-ERROR otherwise.

─── # dispatch macro characters (§2.4.8) ───────────────────────────────

  #\   — character: parse name (SPACE, NEWLINE, TAB …) or single char.
  #'   — function: return (FUNCTION <next>).
  #(   — vector: read objects until ), return simple-vector.
  #*   — bit-vector: read 0/1 chars.
  #:   — uninterned symbol.
  #.   — read-time eval (only if *READ-EVAL* is true).
  #,   — deprecated load-time eval (signal style-warning).
  #B #O #X #R — radix: read integer in base 2/8/16/N.
  #C   — complex: (COMPLEX real imag).
  #A   — array: (MAKE-ARRAY dims :initial-contents …).
  #S   — structure: (MAKE-STRUCTURE name . slot-inits).
  #P   — pathname: call PARSE-NAMESTRING.
  #nR  — rational in base n (2–36).
  #nA  — n-dimensional array.
  #=   — labelled object; intern in *read-labels* table.
  ##   — reference back to a labelled object.
  #+/- — feature conditionals: read *FEATURES* list.
  #|…|# — block comment (nestable).

─── Replaceable reader ─────────────────────────────────────────────────

This is the key architectural feature. Every entry point that performs
reading must go through one of these three dispatch slots:

  /* In src/reader/reader.h */
  typedef struct {
    /* Each slot holds either a C function pointer (fast path)
       or a Lisp function object (user-replaced path).
       NULL means "use the C default." */
    LispObject read_fn;          // replaces cl_read entirely
    LispObject read_char_fn;     // replaces low-level char fetch
    LispObject unread_char_fn;
  } CLReaderHooks;

  extern CLReaderHooks *cl_reader_hooks;  // per-thread if threads added

When cl_read() is called:
  1. If cl_reader_hooks->read_fn is non-NULL (a Lisp function),
     funcall it with (stream eof-error-p eof-value recursive-p).
     Return its result.
  2. Otherwise run the built-in C algorithm.

Lisp-side replacer (exposed to user):
  (set-reader-function #'my-reader)      ; replace entire read
  (set-reader-char-function #'my-getc)   ; replace char source only

Both functions are defined in lisp/reader.lisp and callable from Lisp.
The C counterparts:
  void cl_set_reader_function(LispObject fn);    // fn = NIL → reset
  void cl_set_reader_char_function(LispObject fn);

─── Special variables (§23.1.2) ────────────────────────────────────────

  *READTABLE*           current readtable
  *READ-DEFAULT-FLOAT-FORMAT*  default float type (SINGLE-FLOAT)
  *READ-BASE*           default integer radix (10)
  *READ-SUPPRESS*       if true, reader returns NIL without interning
  *READ-EVAL*           if NIL, #. signals error

─── READ-PRESERVING-WHITESPACE ─────────────────────────────────────────
  Like READ but does not consume trailing whitespace.

─── WITH-STANDARD-IO-SYNTAX macro ──────────────────────────────────────
  Bind all reader/printer variables to standard values.

Write tests in tests/reader/:
  - Round-trip every macro character.
  - Replace reader with a Lisp function that upcases all symbols.
  - Nested backquote/unquote.
  - #= / ## circular structure.
  - *READ-SUPPRESS* skips intern.
  - User #-dispatch character survives COPY-READTABLE.

Commit message: "reader: CLHS §2/§23 compliant reader with replaceable-function hooks"

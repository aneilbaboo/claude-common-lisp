Purpose: implement WRITE and FORMAT (CLHS §22).

Implement src/printer/print.c and src/printer/format.c.

─── WRITE (§22.1) ──────────────────────────────────────────────────────

void cl_write_object(LispObject obj, LispObject stream, PrintParams *pp);

PrintParams mirrors all *PRINT-…* variables; collected at call time
from dynamic variables so FORMAT can override locally.

Per-type dispatch:
  NIL/T:         write "NIL" or "T"
  Fixnum:        write in *PRINT-BASE*, with #n r prefix if *PRINT-RADIX*
  Bignum:        same, using arbitrary-precision digit extraction
  Float:         per *PRINT-RADIX*, *READ-DEFAULT-FLOAT-FORMAT*; always
                 write with enough digits to read back exactly (Ryu or Grisu3)
  Ratio:         numerator/denominator separated by /
  Complex:       #C(real imag)
  Character:     #\name or #\x per *PRINT-ESCAPE* and *PRINT-READABLY*
  String:        with " escaping if *PRINT-ESCAPE*; length-limited by *PRINT-LENGTH*
  Symbol:        package-qualified per §22.1.3.3; vertical-bar escape if needed
  List/Cons:     ( items ... ) with dot notation for improper; depth/length limits
  Vector:        #(items ...) or abbreviated
  Bit-vector:    #*0110…
  Array:         #nA(…)
  Unreadable:    #<TypeName …> for streams, functions, packages, etc.
  Circular:      *PRINT-CIRCLE* → #1= / #1# labelling

─── PPRINT dispatch (§22.2) ────────────────────────────────────────────

Pretty-printer with:
  - Logical blocks: PPRINT-LOGICAL-BLOCK
  - Newline types: :linear :fill :miser :mandatory
  - Indentation: PPRINT-INDENT
  - Tabulation: PPRINT-TAB
  - Per-object dispatch table: *PRINT-PPRINT-DISPATCH*
  Default pretty-print rules for DEFUN, DEFMACRO, LET, IF, COND, DO, etc.

─── FORMAT (§22.3) ─────────────────────────────────────────────────────

LispObject cl_format(LispObject stream, LispObject fmt, int argc, LispObject *argv);

All directives (see /builtins §22 list above).
~< justification and ~> closing.
~[ conditional with integer/boolean/alist selection.
~{ iteration over list arguments.
~? indirection (recursive FORMAT).
~V and ~# for runtime numeric args.
Colon and at-sign modifiers applied per spec for every directive.
FORMATTER macro: compile format string to a closure at macroexpand time.

Write tests in tests/unit/test_printer.c:
  - round-trip: (read (write-to-string x)) ≡ x for all types with *PRINT-READABLY* T
  - *PRINT-CIRCLE* with (let ((x (list 1 2))) (setf (cddr x) x) x)
  - FORMAT ~A ~S ~D ~F ~E ~G ~{ ~} ~[ ~] ~< ~> ~? ~*

Commit message: "printer: WRITE/FORMAT CLHS §22 with pretty-printer and circular detection"

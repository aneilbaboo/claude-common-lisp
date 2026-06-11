Purpose: run the full conformance test suite.

Build and run the conformance test harness.

1. Generate tests from the HyperSpec
   For every function and macro defined in CLHS, there is a corresponding
   test file in tests/conformance/<chapter>/test_<symbol>.lisp.
   Each file contains at least:
     - A smoke test exercising the primary documented behaviour.
     - An error test confirming TYPE-ERROR / PROGRAM-ERROR on bad input.
     - Edge-case tests drawn verbatim from CLHS examples (clearly marked).

2. Test runner (tests/conformance/run.lisp)
   A pure-Lisp test runner (not an external framework):
     (defmacro assert-equal (expected form)
       `(let ((got ,form))
          (unless (equal got ,expected)
            (error "FAIL ~S: expected ~S got ~S" ',form ,expected got))))
   Print a summary: N passed / M failed / K errors.
   Exit with non-zero status on any failure (for CI).

3. Specific conformance priorities (in order):
   P1 — Reader: every token type, every macro character, every # sub-char.
   P2 — Evaluator: all special operators; tail recursion depth ≥ 10^6.
   P3 — Numbers: full numeric tower; all arithmetic + transcendental functions.
   P4 — Sequences: all CLHS examples in §17.
   P5 — Conditions: error/restart/handler hierarchy.
   P6 — CLOS: class inheritance, method dispatch, CHANGE-CLASS.
   P7 — Printer: round-trip for all types; FORMAT all directives.
   P8 — Streams: string streams, file streams, broadcast, echo.
   P9 — Packages: all §11 operations.

4. Reader-replacement conformance
   tests/reader/test_replace.lisp:
     - Replace reader with identity-wrapper; verify normal reading works.
     - Replace reader with one that wraps every symbol in (QUOTE …);
       verify the REPL returns quoted forms.
     - Replace reader char function with one that ROT13s every character
       before passing to the standard reader; feed ROT13-encoded source.
     - SET-READER-FUNCTION NIL → resets to built-in reader.

Run with:  make test
Or:        ./cl --script tests/conformance/run.lisp

Commit message: "conformance: full CLHS test suite + reader-replacement integration tests"

Purpose: implement the LOOP macro (CLHS §6.1) in Lisp.

Implement lisp/stdlib/loop.lisp.

The LOOP macro is one of the most complex parts of CLHS. Implement it
as a pure Lisp macro (no C required) that expands to TAGBODY/GO/LET forms.

Clauses to implement:

  Named loop:       LOOP NAMED name …
  Variable clauses: FOR/AS with all sub-forms:
    = expr
    IN list [BY step-fn]
    ON list [BY step-fn]
    FROM num [TO|UPTO|BELOW|DOWNTO|ABOVE num] [BY num]
    ACROSS vector
    BEING THE HASH-KEYS/HASH-VALUES OF ht [USING (…)]
    BEING THE SYMBOLS/EXTERNAL-SYMBOLS/PRESENT-SYMBOLS OF pkg
  WITH clause:      WITH var [= init]
  Collection:       COLLECT/COLLECTING expr [INTO var]
                    APPEND/APPENDING / NCONC/NCONCING
                    SUM/SUMMING / COUNT/COUNTING
                    MAXIMIZE/MAXIMIZING / MINIMIZE/MINIMIZING
  Termination:      WHILE test / UNTIL test
                    REPEAT count
                    ALWAYS test / NEVER test / THEREIS test
  Unconditional:    DO/DOING forms
  Conditional:      IF/WHEN/UNLESS test clause [AND clause] [ELSE clause]
  Initial/Final:    INITIALLY forms / FINALLY forms
  Return:           RETURN expr / RETURN-FROM name expr

The expander should:
  1. Parse the clause list into an AST with a recursive descent parser
     written in Lisp.
  2. Generate a single BLOCK / LET* / TAGBODY form.
  3. Signal a clear PROGRAM-ERROR at macroexpand time for invalid syntax.

Write tests in tests/conformance/test_loop.lisp.

Commit message: "loop: CLHS §6.1 LOOP macro in Lisp"

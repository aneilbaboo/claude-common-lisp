Purpose: implement the SETF generalised-reference system (CLHS §5.1).

Implement the SETF machinery in src/eval/setf.c and expose DEFINE-SETF-EXPANDER.

SETF places to implement from §5.1.2:
  (setf (car x) v)      → (rplaca x v)
  (setf (cdr x) v)      → (rplacd x v)
  (setf (nth n x) v)
  (setf (aref a …) v)   → (aset a … v) [cl_aset in C]
  (setf (svref v i) v)
  (setf (symbol-value s) v) → (set s v)
  (setf (symbol-function s) v) → (fset s v)
  (setf (get sym indicator) v)
  (setf (gethash key ht) v)
  (setf (slot-value obj slot) v) [phase 3 CLOS]
  (setf (values a b) expr)
  (setf (fill-pointer v) n)
  (setf (char s i) c)
  (setf (schar s i) c)
  (setf (bit bv …) v)
  (setf (elt seq i) v)
  (setf (subseq seq s e) v)

DEFINE-SETF-EXPANDER stores an expander function; GET-SETF-EXPANSION
retrieves it. SETF macro calls GET-SETF-EXPANSION and generates the
store form.

Also implement: PSETF PSETQ SHIFTF ROTATEF INCF DECF PUSH POP PUSHNEW.

Write tests in tests/conformance/test_setf.lisp.

Commit message: "setf: §5.1 generalised reference, INCF/DECF, PUSH/POP"

Purpose: implement the condition system (CLHS §9).

Implement src/builtins/conditions.c and the Lisp condition class hierarchy.

─── C-level non-local transfer ─────────────────────────────────────────

Use setjmp/longjmp behind a thin wrapper:
  typedef struct DynPoint { jmp_buf buf; LispObject tag; struct DynPoint *prev; } DynPoint;
  extern DynPoint *cl_dynamic_point_stack;  // thread-local in future

  #define CL_CATCH(tagvar, bodyexpr)  …
  void cl_throw(LispObject tag, LispObject value);

─── Handler stack ──────────────────────────────────────────────────────

  typedef struct HandlerFrame {
    LispObject condition_type;  // class name symbol
    LispObject handler_fn;      // Lisp function
    struct HandlerFrame *prev;
  } HandlerFrame;
  extern HandlerFrame *cl_handler_stack;

  void cl_push_handler(LispObject type, LispObject fn);
  void cl_pop_handler(void);
  LispObject cl_signal(LispObject condition);  // search handler stack

─── Restart stack ──────────────────────────────────────────────────────

  typedef struct RestartFrame {
    LispObject name;
    LispObject invoke_fn;
    LispObject interactive_fn;
    LispObject test_fn;
    LispObject report_fn;
    struct RestartFrame *prev;
  } RestartFrame;
  extern RestartFrame *cl_restart_stack;

  void cl_push_restart(RestartFrame *r);
  void cl_pop_restart(void);
  LispObject cl_find_restart(LispObject name, LispObject condition);
  LispObject cl_invoke_restart(LispObject restart, LispObject args);

─── Condition class hierarchy (bootstrap in Lisp) ──────────────────────

  CONDITION
    SERIOUS-CONDITION
      ERROR
        SIMPLE-ERROR
        TYPE-ERROR
        PROGRAM-ERROR
        CONTROL-ERROR
        PACKAGE-ERROR
        PRINT-NOT-READABLE
        READER-ERROR  (also STREAM-ERROR)
        STREAM-ERROR
          END-OF-FILE
        CELL-ERROR
          UNBOUND-VARIABLE
          UNDEFINED-FUNCTION
          UNBOUND-SLOT
        ARITHMETIC-ERROR
          DIVISION-BY-ZERO
          FLOATING-POINT-OVERFLOW
          FLOATING-POINT-UNDERFLOW
          FLOATING-POINT-INEXACT
          FLOATING-POINT-INVALID-OPERATION
        STORAGE-CONDITION
      WARNING
        SIMPLE-WARNING
        STYLE-WARNING

Implement DEFINE-CONDITION as a macro in lisp/init.lisp.
MAKE-CONDITION, CONDITION-REPORT, PRINT-OBJECT for conditions.

─── Interactive debugger (minimal) ─────────────────────────────────────

When an unhandled error reaches the top level:
  1. Print condition report to *ERROR-OUTPUT*.
  2. Print available restarts (ABORT, CONTINUE if applicable).
  3. Enter a sub-REPL at an incremented debug level (*DEBUG-IO*).
  4. ABORT returns to the enclosing REPL level.
  5. :backtrace prints the Lisp call stack (requires eval to maintain it).

Write tests in tests/unit/test_conditions.c:
  - HANDLER-CASE catches TYPE-ERROR.
  - RESTART-CASE / INVOKE-RESTART.
  - UNWIND-PROTECT cleanup runs on non-local exit.
  - Nested HANDLER-BIND; inner handler declines; outer handles.

Commit message: "conditions: §9 condition/restart system with minimal interactive debugger"

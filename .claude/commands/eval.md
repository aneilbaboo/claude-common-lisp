Purpose: implement the evaluator (CLHS §3.1) with proper TCO.

Implement src/eval/eval.c, env.c, special.c, lambda.c, apply.c.

─── Environment (§3.1.1) ───────────────────────────────────────────────

Lexical environment as an immutable linked list of frames:
  typedef struct EnvFrame {
    struct EnvFrame  *parent;
    size_t            count;
    LispObject       *names;   // symbol objects
    LispObject       *values;
    int               is_fenv; // function environment (vs value)
  } EnvFrame;

Dynamic variables via a per-thread stack of dynamic bindings
(specbind/specunbind pattern).

  LispObject env_lookup(LispObject sym, EnvFrame *env);
  LispObject env_lookup_fn(LispObject sym, EnvFrame *env);
  EnvFrame  *env_extend(EnvFrame *parent, LispObject names, LispObject vals);
  void       specbind(LispObject sym, LispObject val);
  void       specunbind(int n);

─── Evaluator (§3.1.2) ─────────────────────────────────────────────────

LispObject cl_eval(LispObject form, EnvFrame *env);

Dispatch:
  - Self-evaluating: number, character, string, vector, NIL, T → return as-is.
  - Symbol → env_lookup (lexical first, then dynamic via symbol value cell).
  - Cons → operator dispatch:
      If CAR is a symbol, check special-operator table first,
      then look up as function; signal UNDEFINED-FUNCTION if not found.
      If CAR is a lambda form, eval inline.
      If CAR is a cons (LAMBDA …), create closure, apply.
  - Anything else → signal EVAL-ERROR.

─── Tail-call optimisation ─────────────────────────────────────────────

Use a trampoline: cl_eval returns a THUNK object when the call is in
tail position; the trampoline loop re-invokes without growing the C
stack. Mark tail calls with a compile-time IS_TAIL flag threaded
through the evaluator recursion.

  typedef struct { int is_thunk; LispObject fn; LispObject args; EnvFrame *env; } Thunk;
  LispObject trampoline(LispObject form, EnvFrame *env);

─── Special operators (§3.1.2.1) ───────────────────────────────────────

Implement all 25 CLHS special operators:

  QUOTE           — return unevaluated form
  IF              — (if test then [else])
  PROGN           — sequence; return last; tail-call last
  LET / LET*      — parallel / sequential binding
  FLET / LABELS / MACROLET — local function/macro binding
  SETQ            — assignment
  FUNCTION        — #' — return function object or closure
  LAMBDA          — anonymous function (special in CL)
  BLOCK           — establish a named exit point
  RETURN-FROM     — non-local exit to BLOCK
  TAGBODY / GO    — unstructured branching
  CATCH / THROW   — dynamic non-local exit
  UNWIND-PROTECT  — cleanup forms
  MULTIPLE-VALUE-CALL — call with multiple values
  MULTIPLE-VALUE-PROG1
  VALUES (not special, but needed early)
  THE             — type declaration (ignored in interpreter, checked optionally)
  LOCALLY         — declare scope
  LOAD-TIME-VALUE
  SYMBOL-MACROLET
  EVAL-WHEN       — (:compile-toplevel :load-toplevel :execute)
  PROGV           — dynamic binding of runtime symbol list

─── Lambda lists (§3.4) ────────────────────────────────────────────────

Parse all 7 lambda list kinds:
  Ordinary            — &optional &rest &key &allow-other-keys &aux
  Generic function    — same as ordinary (used in /clos)
  Specialized         — (param class-or-eql-spec) (used in /clos)
  Macro               — &whole &environment &body nested-destructuring
  Destructuring       — recursive tree matching
  BOA constructor     — same as ordinary
  Defsetf short/long  — (used in /setf)

Implement:
  ParsedLambdaList parse_lambda_list(LispObject ll, LLKind kind);
  LispObject bind_args(ParsedLambdaList *pll, LispObject args, EnvFrame *parent);
  Signal PROGRAM-ERROR on malformed lambda lists.

─── APPLY / FUNCALL ────────────────────────────────────────────────────

LispObject cl_apply(LispObject fn, LispObject args);
LispObject cl_funcall(LispObject fn, int argc, LispObject *argv);

  - If fn is a built-in, call its C function pointer.
  - If fn is a closure, bind args per lambda list, eval body.
  - If fn is a generic function, dispatch via /clos method resolution.
  - Otherwise signal TYPE-ERROR.

─── DEFMACRO ────────────────────────────────────────────────────────────

Macros stored in the function cell with a MACRO wrapper flag.
Expansion via cl_macroexpand_1, cl_macroexpand.
cl_eval checks for macros before function dispatch.
MACROEXPAND-1 and MACROEXPAND available as Lisp builtins.

Write tests in tests/unit/test_eval.c:
  - LET scoping (inner shadows outer).
  - BLOCK/RETURN-FROM non-local exit.
  - CATCH/THROW across multiple levels.
  - TCO: (defun count (n) (if (= n 0) t (count (- n 1)))) with n=10^6.
  - Macro expansion of (and a b c) → nested IF.

Commit message: "eval: §3.1 evaluator, all 25 special operators, TCO trampoline, §3.4 lambda lists"

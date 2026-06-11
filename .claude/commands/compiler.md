Purpose: implement a bytecode compiler and VM (CLHS §3.2).

Implement src/eval/compiler/ — bytecode compiler and virtual machine.

This phase provides COMPILE and COMPILE-FILE, making the interpreter
optional (interpreter retained for EVAL of freshly constructed code).

─── Bytecode instruction set ───────────────────────────────────────────

  typedef enum {
    OP_CONST,        // push literal from const-vector
    OP_SYMBOL_VAL,   // push value of dynamic variable
    OP_SYMBOL_FN,    // push function of symbol
    OP_LOCAL_REF,    // push lexical var (depth, index)
    OP_LOCAL_SET,    // set lexical var
    OP_SETQ,         // set dynamic variable
    OP_CALL,         // call function, n args on stack
    OP_TAIL_CALL,    // tail-position call
    OP_RETURN,       // return top of stack
    OP_JUMP,         // unconditional jump
    OP_JUMP_IF_NIL,  // conditional jump
    OP_JUMP_IF_T,
    OP_PUSH_NIL,     // push NIL (common shorthand)
    OP_PUSH_T,
    OP_CONS,         // pop 2, push cons
    OP_CAR, OP_CDR,
    OP_LIST,         // pop n, push list
    OP_CLOSURE,      // create closure capturing env frame
    OP_MV_CALL,      // multiple-values call
    OP_SAVE_MV,      // save multiple values
    OP_RESTORE_MV,
    OP_BLOCK_ENTER,  // push block tag
    OP_BLOCK_EXIT,
    OP_RETURN_FROM,  // non-local exit
    OP_CATCH_ENTER,
    OP_CATCH_EXIT,
    OP_THROW,
    OP_UNWIND_PROTECT_ENTER,
    OP_UNWIND_PROTECT_EXIT,
    OP_NOP,
    OP_HALT
  } OpCode;

  typedef struct {
    OpCode op;
    uint32_t arg;   // operand (index, depth, count …)
  } Instruction;

─── Code object ────────────────────────────────────────────────────────

  typedef struct {
    GCHeader      hdr;
    LispObject    name;
    Instruction  *code;
    size_t        code_len;
    LispObject   *consts;    // constant pool
    size_t        const_len;
    uint8_t       req_args;
    uint8_t       opt_args;
    bool          has_rest;
    bool          has_keys;
    LispObject   *key_names;
    size_t        locals;    // stack frame slot count
    LispObject    source_form;  // for debugger
  } CodeObject;

─── Compiler (compile.c) ───────────────────────────────────────────────

LispObject cl_compile_form(LispObject form, EnvFrame *env);

  Walk the form; emit instructions into a CodeBuilder.
  Handle all special operators the evaluator handles.
  Tail-call recognition: when compiling the last form in PROGN / body,
    set tc=true and emit OP_TAIL_CALL instead of OP_CALL.
  Closure conversion: free variables captured from outer scopes are
    stored in a closed-over vector referenced via OP_CLOSURE.
  Constant folding: fold (+ 1 2) → 3 at compile time.
  Inline expansion: CAR CDR CONS + - * < > = etc. emit dedicated opcodes.
  Macroexpand before compiling: cl_macroexpand before dispatch.

─── Virtual machine (vm.c) ─────────────────────────────────────────────

LispObject cl_vm_run(CodeObject *code, LispObject *args, size_t nargs, EnvFrame *env);

  Register-based or stack-based (your choice; stack is simpler).
  main dispatch loop: switch(ip->op) { case OP_CONST: … }
  Tail-call optimisation: OP_TAIL_CALL overwrites the current frame.
  Multiple-values: a small fixed array of up to 64 values;
    OP_SAVE_MV / OP_RESTORE_MV saves/restores the count.

─── COMPILE and COMPILE-FILE ────────────────────────────────────────────

  (COMPILE name &optional definition)
    If name is NIL, compile definition; return function object.
    If name is a symbol, compile its function definition in-place.

  (COMPILE-FILE input-file &key output-file …)
    Read and compile each top-level form; write a FASL (fast-load)
    file (format: stream of serialised CodeObject + literal vectors).

  (LOAD file &key verbose print if-does-not-exist external-format)
    If file extension is .fasl, load compiled; else source-load.

Write tests in tests/unit/test_compiler.c:
  - Compile (lambda (x) (if x 1 0)), call, verify result.
  - Tail-call: compile COUNT-DOWN; call with 10^6; verify no stack overflow.
  - COMPILE-FILE round-trip: compile a file, load the FASL, call functions.

Commit message: "compiler: bytecode compiler + stack VM + COMPILE/COMPILE-FILE/LOAD"

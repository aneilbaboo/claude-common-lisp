Purpose: implement the command-line REPL with line editing.

Implement src/repl/repl.c and src/repl/readline.c.

─── Startup sequence (main.c) ──────────────────────────────────────────

int main(int argc, char **argv) {
  cl_types_init();       // register GC tracers
  cl_packages_init();    // bootstrap CL, CL-USER, KEYWORD packages
  cl_builtins_init();    // register all built-ins
  cl_reader_init();      // install default readtable into *READTABLE*
  cl_load("lisp/init.lisp", true);  // load DEFINE-CONDITION, LOOP, etc.
  if (argc > 1 && strcmp(argv[1], "--script") == 0)
    return cl_load_script(argv[2]);
  return cl_repl();
}

─── REPL loop ──────────────────────────────────────────────────────────

int cl_repl(void) {
  for (;;) {
    print_prompt();                  // "CL-USER> " (include debug level)
    LispObject form = cl_readline_read();  // handles multi-line input
    if (form == EOF_OBJECT) break;
    LispObject results = cl_eval_toplevel(form);
    cl_print_results(results);       // print each value on its own line
    gc_maybe_collect();
  }
}

─── Line editing (src/repl/readline.c) ──────────────────────────────────

  Use the linenoise library (lib/linenoise/, MIT license, no dependency).
  - Multi-line input: if READ signals END-OF-FILE mid-form, display "  "
    continuation prompt and accumulate chars until a complete form is read.
  - History: load/save ~/.cl_history (up to 500 entries).
  - Completion: complete symbol names from all accessible packages.
    Hook: linenoise_set_completion_callback(cl_complete_symbol).
  - Hints: after a function symbol, show its lambda-list as a grey hint.

─── Toplevel evaluation ────────────────────────────────────────────────

  cl_eval_toplevel(form):
    - Wrap in a HANDLER-CASE that catches ERROR.
    - On error: print report, offer restarts (:abort → continue REPL).
    - Track / = // = /// = and * = ** = *** = (§25.1.1 REPL history vars).
    - Track +, ++, +++ (last 3 evaluated forms).
    - Track -, the form currently being evaluated.

─── Special REPL commands ──────────────────────────────────────────────

  Detect bare symbols beginning with : at the REPL top level as commands:
    :quit / :exit   — exit
    :help           — print command list
    :pkg <name>     — change *PACKAGE*
    :load <file>    — (load file)
    :cd <dir>       — chdir
    :ls             — directory listing
    :apropos <str>  — call APROPOS

─── Script mode ────────────────────────────────────────────────────────

  cl --script file.lisp [args...]
  Bind *SCRIPT-ARGS* to the argument list.
  Exit code = 0 unless an unhandled error occurs (exit code 1).
  No REPL; process forms sequentially from file.

─── Flags ──────────────────────────────────────────────────────────────

  --no-init       skip loading lisp/init.lisp
  --load <file>   load file then enter REPL
  --eval <form>   eval form then continue
  --batch         non-interactive; exit after --load / --eval

Write a smoke test in tests/unit/test_repl.c using popen() to drive
the binary and assert expected output.

Commit message: "repl: command-line REPL with linenoise, history, completion, script mode"

Purpose: implement all CLHS §4 types as C structs with constructors, predicates, and GC trace functions.

Implement one .c/.h pair per type listed in src/types/.
For each type, follow this pattern:

  typedef struct { GCHeader hdr; <fields> } CL<Type>;
  LispObject cl_make_<type>(<args>);        // allocate + init
  int        cl_<type>p(LispObject o);       // type predicate
  void       trace_<type>(LispObject o, void (*mark)(LispObject)); // GC

Type specifications:

CONS (§14):
  LispObject car, cdr;
  cl_make_cons(LispObject car, LispObject cdr)
  Accessors: cl_car, cl_cdr, cl_rplaca, cl_rplacd.

SYMBOL (§10):
  LispObject name;       // a STRING
  LispObject value;      // dynamic value cell (UNBOUND sentinel if unbound)
  LispObject function;   // function cell
  LispObject plist;      // property list (a-list)
  LispObject package;    // home package or NIL
  uint32_t   flags;      // constant, special, exported …
  cl_intern(const char *name, size_t len, LispObject package) → LispObject
  cl_gensym(const char *prefix) → LispObject

NUMBER (§12):
  Fixnum: immediate — fits in MAKE_FIXNUM, range ±(2^60-1).
  Bignum: struct { GCHeader; int sign; uint32_t *digits; size_t len; }
  Ratio:  struct { GCHeader; LispObject numerator, denominator; }
          always stored in canonical form (positive denominator, gcd=1).
  Float:  three subtypes SHORT/SINGLE/DOUBLE/LONG stored as C double
          in immediate tag or heap struct.
  Complex: struct { GCHeader; LispObject real, imag; }
  Implement: cl_add, cl_sub, cl_mul, cl_div, cl_mod, cl_rem,
             cl_numerator, cl_denominator, cl_floor, cl_ceiling,
             cl_truncate, cl_round for all combinations.
  Coercion tower: fixnum < bignum < ratio < single-float < double-float < complex.

CHARACTER (§13):
  Immediate tag (T_CHAR). 21-bit Unicode code point in bits 3–23.
  MAKE_CHAR(codepoint), CHAR_VAL(obj).
  Standard character names: SPACE, NEWLINE, TAB, BACKSPACE, RETURN,
  ESCAPE, DELETE, RUBOUT (alias DELETE), PAGE, null, ALTMODE (ESC).

STRING (§16):
  struct { GCHeader; size_t length; size_t fill_pointer; uint32_t *chars; int adjustable; }
  UTF-32 storage. cl_make_string, cl_string_char, cl_string_set,
  cl_string_length, cl_string_upcase, cl_string_downcase,
  cl_string_equal (case-insensitive), cl_string_lessp …

VECTOR / ARRAY (§15, §17):
  struct { GCHeader; CLType element_type; size_t rank; size_t *dims;
           size_t total; LispObject *data; int adjustable; int has_fill_pointer;
           size_t fill_pointer; LispObject displaced_to; size_t displaced_offset; }
  cl_make_array, cl_aref, cl_aset, cl_array_dimension, cl_array_rank.

FUNCTION (§3.4, §4.3):
  Two subtypes:
  a) Interpreted closure:
     struct { GCHeader; LispObject lambda_list; LispObject body;
              LispObject env; LispObject name; }
  b) Built-in (C function pointer):
     struct { GCHeader; const char *name; LispObject (*cfn)(LispObject args, LispObject env); }
  cl_make_closure, cl_make_builtin, cl_functionp.

STREAM (§21):
  struct { GCHeader; int direction; /* :input :output :io :probe */
           int type; /* file, string, synonym, broadcast, concatenated, two-way, echo */
           union { FILE *file; struct StringStream ss; } u;
           int interactive; }
  cl_make_file_stream, cl_make_string_stream, cl_stream_read_char,
  cl_stream_unread_char, cl_stream_write_char, cl_stream_read_line.

PACKAGE (§11):
  struct { GCHeader; LispObject name; LispObject nicknames;
           LispObject use_list; LispObject used_by_list;
           CLHashTable *external; CLHashTable *internal; }
  Bootstrap packages: CL, CL-USER, KEYWORD, COMMON-LISP-USER (alias).
  cl_make_package, cl_find_package, cl_use_package, cl_export, cl_import,
  cl_intern, cl_find_symbol, cl_package_name.

READTABLE (§23):
  struct { GCHeader;
           uint8_t  syntax[128];        // ASCII syntax type
           uint32_t unicode_count;
           UnicodeEntry *unicode_syntax; // sparse Unicode extension
           LispObject macro_table[128]; // reader macro functions (LispObject or NULL)
           LispObject dispatch_table;   // #-dispatch: hashtable char→fn
           int case_mode; /* :upcase :downcase :preserve :invert */
         }
  Syntax type codes: INVALID, WHITESPACE, CONSTITUENT, SINGLE_ESCAPE,
                     MULTIPLE_ESCAPE, TERMINATING_MACRO, NON_TERMINATING_MACRO.
  cl_make_readtable, cl_copy_readtable, cl_set_syntax_from_char,
  cl_set_macro_character, cl_get_macro_character,
  cl_set_dispatch_macro_character, cl_get_dispatch_macro_character,
  cl_readtable_case.

HASHTABLE (§18):
  Open-addressing with robin-hood hashing.
  struct { GCHeader; int test; /* eq eql equal equalp */
           size_t count; size_t capacity; float rehash_size; float rehash_threshold;
           HTEntry *buckets; }
  cl_make_hash_table, cl_gethash, cl_sethash, cl_remhash, cl_clrhash,
  cl_maphash, cl_hash_table_count.

CONDITION (§9):
  struct { GCHeader; LispObject class_name; LispObject slots; LispObject backtrace; }
  Condition class hierarchy is a simplified CLOS subset (see /clos).
  cl_make_condition, cl_signal, cl_error, cl_warn, cl_cerror.

Register all trace functions with gc_register_trace() in a cl_types_init() function
called from main() before any allocation.

Write unit tests in tests/unit/test_types.c.

Commit message: "types: all CLHS §4 types with GC trace, constructors, predicates"

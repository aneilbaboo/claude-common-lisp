Purpose: implement the package system (CLHS §11).

Implement src/packages/package.c and src/packages/obarray.c.

Requirements:

1. Global package registry
   A CLHashTable mapping STRING name → PACKAGE object.
   cl_find_package(LispObject name_or_string) → LispObject | NIL

2. Interning algorithm (§11.1.2.3)
   cl_intern(const char *name, size_t len, LispObject package)
     → (values symbol status)    [status: :internal :external :inherited]
   - Search package's own internal + external tables first.
   - Search USE list (external symbols only).
   - If not found, create a new symbol, add to internal table.

3. FIND-SYMBOL, EXPORT, UNEXPORT, IMPORT, UNINTERN, SHADOW,
   SHADOWING-IMPORT, USE-PACKAGE, UNUSE-PACKAGE all per CLHS.

4. Keyword package: every symbol interned in KEYWORD is automatically
   exported and self-evaluating (value cell = itself).

5. Package locks: a simple "locked" flag; signal PACKAGE-ERROR if
   a locked package is modified (CL package is locked after boot).

6. Bootstrap sequence in cl_packages_init():
   a. Create COMMON-LISP (nickname CL).
   b. Create COMMON-LISP-USER (nickname CL-USER), use CL.
   c. Create KEYWORD.
   d. Set *PACKAGE* dynamic variable to CL-USER.

Write tests in tests/unit/test_packages.c:
  - intern same name twice → same object.
  - export + import across packages.
  - keyword self-evaluation.
  - unintern removes symbol from package.

Commit message: "packages: §11 package system with intern, export, use-package"

Purpose: a minimal C foreign function interface.

Implement a simple FFI so Lisp code can call C library functions.

This is an implementation extension beyond CLHS; document it under the
COMMON-LISP-EXTENSIONS package.

1. DLOPEN / DLSYM wrapper
   (load-shared-object "libm.so") → handle
   (find-foreign-symbol handle "sin") → foreign-function object

2. Type descriptors
   :int8 :int16 :int32 :int64 :uint8 :uint16 :uint32 :uint64
   :float :double :pointer :string :void
   (define-foreign-function sin-fn :double (:double) "sin" :library "libm.so")

3. Calling convention
   Use libffi (add to lib/libffi/ as a git submodule, or detect via pkg-config).
   (sin-fn 1.5707963) → 1.0d0

4. Pinned objects
   cl_pin(LispObject obj) → sets GC_PIN bit, returns stable C pointer.
   cl_unpin(LispObject obj).
   (with-pinned-object (obj) body) — Lisp macro.

5. Lisp-callable from C
   LispObject cl_funcall_from_c(const char *symbol_name, int argc, ...);
   Documents how to embed the CL/C runtime in a host application.

Commit message: "ffi: libffi-based C foreign function interface"

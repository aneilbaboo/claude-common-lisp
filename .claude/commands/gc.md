Purpose: implement a tri-color mark-and-sweep garbage collector.

Implement src/memory/gc.c and src/memory/gc.h.

Requirements (all from CLHS §1.1 — the standard does not mandate a GC
algorithm, but demands correct reclamation of unreachable objects):

1. Object header layout
   Every heap-allocated object begins with a GCHeader struct:
     typedef struct { uint32_t type; uint32_t flags; } GCHeader;
   Flags bits: BIT0=marked (white→grey→black during collection),
               BIT1=pinned (do not move; used for FFI), BIT2=finalizable.

2. Root registration
   void gc_add_root(LispObject *slot);    // register a GC root pointer
   void gc_remove_root(LispObject *slot);

3. Write barrier
   #define GC_WRITE(obj, field, val)  ((obj)->field = (val), gc_barrier(obj, val))
   void gc_barrier(LispObject parent, LispObject child);
   (Required for future generational upgrade; no-op in phase 1.)

4. Collection
   void gc_collect(void);
   - Mark phase: BFS from all registered roots; follow all LispObject
     fields in each reachable object (use per-type trace functions).
   - Sweep phase: iterate the heap slab list; free unmarked objects;
     call finalizers for objects with BIT2 set before freeing.
   - Reset all mark bits.

5. Per-type trace callbacks
   typedef void (*GCTrace)(LispObject obj, void (*mark)(LispObject));
   void gc_register_trace(CLType tag, GCTrace fn);
   Each type module (cons, symbol, string, …) registers its own tracer
   in its init function.

6. Trigger
   cl_alloc() calls gc_collect() when bytes_allocated > gc_threshold.
   gc_threshold starts at 8 MB, doubles after each collection that
   reclaims < 25% of live data.

Write unit tests in tests/unit/test_gc.c that:
  - Allocate 10 000 conses, root only 5, collect, assert 9 995 freed.
  - Test finalizer callback fires exactly once per object.

Commit message: "gc: tri-color mark-and-sweep with per-type trace callbacks"

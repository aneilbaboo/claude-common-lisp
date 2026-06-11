Purpose: implement CLOS — the Common Lisp Object System (CLHS §7).

Implement src/builtins/clos.c and lisp/stdlib/clos.lisp.
This is the largest phase; implement incrementally.

Phase A — Class objects and slot definitions:
  Represent classes as heap objects:
    struct CLClass {
      GCHeader hdr;
      LispObject name;
      LispObject direct_superclasses;
      LispObject direct_subclasses;
      LispObject class_precedence_list;  // computed by C3 linearisation
      LispObject direct_slots;           // list of SLOT-DEFINITION objects
      LispObject effective_slots;        // inherited + own
      LispObject direct_methods;
      LispObject prototype;
      size_t     instance_size;
    };
  Slot definition:
    name, initform, initarg, type, allocation (:instance :class :virtual),
    readers, writers, documentation.

  Implement C3 linearisation for the class precedence list (§4.3.5).

  Built-in classes for all CLHS types (T, NULL, SYMBOL, NUMBER, …)
  must be in the class hierarchy from boot (§4.3.7 Figure 4-8).

Phase B — Instances and SLOT-VALUE:
  Generic instance layout: an array of slot values prefixed by the class pointer.
  (slot-value obj 'name) → lookup effective slot index, aref.
  (setf (slot-value obj 'name) val) → aset.
  SLOT-BOUNDP, SLOT-MAKUNBOUND.
  SLOT-EXISTS-P.

Phase C — Generic functions and methods:
  DEFGENERIC: creates a GENERIC-FUNCTION object.
  DEFMETHOD: creates a METHOD object and adds to the GF.
  Method dispatch (§7.6.6):
    1. Compute applicable methods: for each method, all specialisers
       must be satisfied by the actual argument classes.
       EQL specialisers also supported: (eql value).
    2. Sort by specificity using the class precedence lists.
    3. Call effective method (§7.6.6.4):
       Standard method combination: call-next-method chains :before, :after, :around.
  Standard method combination (§7.6.6.1).
  User-defined method combinations: DEFINE-METHOD-COMBINATION.

Phase D — DEFCLASS macro:
  Expand to ENSURE-CLASS + slot accessor DEFMETHOD forms.
  ENSURE-CLASS, FIND-CLASS, (SETF FIND-CLASS).
  Class redefinition protocol (§7.2): update instances lazily.
  CHANGE-CLASS (§7.2), REINITIALIZE-INSTANCE (§7.3).

Phase E — Standard meta-object protocol (minimal):
  STANDARD-OBJECT, STANDARD-CLASS, STANDARD-GENERIC-FUNCTION,
  STANDARD-METHOD, STANDARD-SLOT-DEFINITION.
  COMPUTE-APPLICABLE-METHODS.
  MAKE-INSTANCE → ALLOCATE-INSTANCE + INITIALIZE-INSTANCE + SHARED-INITIALIZE.
  PRINT-OBJECT generic function (default method → #<ClassName addr>).
  DESCRIBE-OBJECT.

Phase F — Condition system integration:
  Condition classes defined via DEFINE-CONDITION use the CLOS class system.

Write tests in tests/conformance/test_clos.lisp:
  - Class inheritance, slot inheritance, CPL.
  - Primary + :before + :after methods.
  - CALL-NEXT-METHOD.
  - EQL specialiser dispatch.
  - CHANGE-CLASS.
  - PRINT-OBJECT override.

Commit message: "clos: CLHS §7 CLOS: classes, instances, generic functions, method dispatch"

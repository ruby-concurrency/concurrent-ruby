#include "atomic_fixnum.h"
#include "atomic_reference.h"

CR_DEFINE_ATOMIC_DATA_TYPE(atomic_fixnum_type, "Concurrent::CAtomicFixnum");

VALUE atomic_fixnum_allocate(VALUE klass) {
  cr_atomic_t *atomic;
  VALUE obj = TypedData_Make_Struct(klass, cr_atomic_t, &atomic_fixnum_type, atomic);
  RB_OBJ_WRITE(obj, &atomic->value, Qnil);
  return obj;
}

VALUE method_atomic_fixnum_initialize(int argc, VALUE *argv, VALUE self) {
  cr_atomic_t *atomic;
  VALUE value = LL2NUM(0);
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);

  rb_check_arity(argc, 0, 1);
  if (argc == 1) {
    Check_Type(argv[0], T_FIXNUM);
    value = argv[0];
  }
  RB_OBJ_WRITE(self, &atomic->value, value);
  return self;
}

VALUE method_atomic_fixnum_value(VALUE self) {
  cr_atomic_t *atomic;
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);
  return cr_atomic_value_load(atomic);
}

VALUE method_atomic_fixnum_value_set(VALUE self, VALUE value) {
  cr_atomic_t *atomic;
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);

  Check_Type(value, T_FIXNUM);
  cr_atomic_value_set(atomic, value);
  RB_OBJ_WRITTEN(self, Qundef, value);
  return value;
}

static VALUE atomic_fixnum_add(int argc, VALUE *argv, VALUE self, int sign) {
  cr_atomic_t *atomic;
  long long delta = 1;
  VALUE old_value, new_value;
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);

  rb_check_arity(argc, 0, 1);
  if (argc == 1) {
    Check_Type(argv[0], T_FIXNUM);
    delta = NUM2LL(argv[0]);
  }
  delta *= sign;

  do {
    old_value = cr_atomic_value_load(atomic);
    new_value = LL2NUM(NUM2LL(old_value) + delta);
  } while (cr_atomic_value_cas(atomic, old_value, new_value) != old_value);
  RB_OBJ_WRITTEN(self, old_value, new_value);
  return new_value;
}

VALUE method_atomic_fixnum_increment(int argc, VALUE *argv, VALUE self) {
  return atomic_fixnum_add(argc, argv, self, 1);
}

VALUE method_atomic_fixnum_decrement(int argc, VALUE *argv, VALUE self) {
  return atomic_fixnum_add(argc, argv, self, -1);
}

VALUE method_atomic_fixnum_compare_and_set(VALUE self, VALUE expect_value, VALUE new_value) {
  cr_atomic_t *atomic;
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);

  Check_Type(expect_value, T_FIXNUM);
  Check_Type(new_value, T_FIXNUM);
  if (cr_atomic_value_cas(atomic, expect_value, new_value) == expect_value) {
    RB_OBJ_WRITTEN(self, expect_value, new_value);
    return Qtrue;
  }
  return Qfalse;
}

VALUE method_atomic_fixnum_update(VALUE self) {
  cr_atomic_t *atomic;
  VALUE old_value, new_value;
  TypedData_Get_Struct(self, cr_atomic_t, &atomic_fixnum_type, atomic);

  do {
    old_value = cr_atomic_value_load(atomic);
    new_value = rb_yield(old_value);
    Check_Type(new_value, T_FIXNUM);
  } while (cr_atomic_value_cas(atomic, old_value, new_value) != old_value);
  RB_OBJ_WRITTEN(self, old_value, new_value);
  return new_value;
}

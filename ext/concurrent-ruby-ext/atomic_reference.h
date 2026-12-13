#ifndef CONCURRENT_RUBY_ATOMIC_REFERENCE_H
#define CONCURRENT_RUBY_ATOMIC_REFERENCE_H 1

#include <ruby.h>
#include <ruby/version.h>

#ifdef HAVE_RUBY_ATOMIC_H
#include <ruby/atomic.h>
#endif

#if RUBY_API_VERSION_CODE >= 20700
#define CR_GC_COMPACTION 1
#endif

/* Storage shared by CAtomicReference, CAtomicBoolean, and CAtomicFixnum. */
typedef struct {
  VALUE value;
} cr_atomic_t;

void cr_atomic_mark(void *ptr);
size_t cr_atomic_memsize(const void *ptr);
#ifdef CR_GC_COMPACTION
void cr_atomic_compact(void *ptr);
#define CR_ATOMIC_DCOMPACT_INIT .dcompact = cr_atomic_compact,
#else
#define CR_ATOMIC_DCOMPACT_INIT
#endif

#define CR_DEFINE_ATOMIC_DATA_TYPE(var, name)                         \
  static const rb_data_type_t var = {                                 \
    .wrap_struct_name = (name),                                       \
    .function = {                                                     \
      .dmark = cr_atomic_mark,                                        \
      .dfree = RUBY_TYPED_DEFAULT_FREE,                               \
      .dsize = cr_atomic_memsize,                                     \
      CR_ATOMIC_DCOMPACT_INIT                                         \
    },                                                                \
    .flags = RUBY_TYPED_FREE_IMMEDIATELY | RUBY_TYPED_WB_PROTECTED,   \
  }

/* Each helper uses the ruby/atomic.h macro when it exists and the GCC/Clang
 * __atomic builtin otherwise. RUBY_ATOMIC_VALUE_CAS and
 * RUBY_ATOMIC_VALUE_EXCHANGE exist from Ruby 3.0, RUBY_ATOMIC_PTR_LOAD from
 * 3.3, and RUBY_ATOMIC_VALUE_SET from 4.0. Compilers without the builtins,
 * such as MSVC, emulate load and set with the CAS and exchange macros, so they
 * need Ruby >= 3.0. */

static inline VALUE cr_atomic_value_load(cr_atomic_t *atomic) {
#if defined(RUBY_ATOMIC_PTR_LOAD)
  return (VALUE)RUBY_ATOMIC_PTR_LOAD(atomic->value);
#elif defined(__GNUC__) || defined(__clang__)
  return __atomic_load_n(&atomic->value, __ATOMIC_SEQ_CST);
#elif defined(RUBY_ATOMIC_VALUE_CAS)
  /* A CAS from Qnil to Qnil returns the current value without changing it. */
  return RUBY_ATOMIC_VALUE_CAS(atomic->value, Qnil, Qnil);
#else
#error "concurrent-ruby-ext requires Ruby >= 3.0 or GCC/Clang atomic builtins"
#endif
}

/* The helpers below store without a write barrier. The types are
 * RUBY_TYPED_WB_PROTECTED, so callers must call RB_OBJ_WRITTEN after each
 * successful store. */

static inline void cr_atomic_value_set(cr_atomic_t *atomic, VALUE new_value) {
#if defined(RUBY_ATOMIC_VALUE_SET)
  RUBY_ATOMIC_VALUE_SET(atomic->value, new_value);
#elif defined(__GNUC__) || defined(__clang__)
  __atomic_store_n(&atomic->value, new_value, __ATOMIC_SEQ_CST);
#elif defined(RUBY_ATOMIC_VALUE_EXCHANGE)
  (void)RUBY_ATOMIC_VALUE_EXCHANGE(atomic->value, new_value);
#else
#error "concurrent-ruby-ext requires Ruby >= 3.0 or GCC/Clang atomic builtins"
#endif
}

/* Returns the slot's previous value. The swap happened only if that value
 * equals expect_value. */
static inline VALUE cr_atomic_value_cas(cr_atomic_t *atomic, VALUE expect_value, VALUE new_value) {
#if defined(RUBY_ATOMIC_VALUE_CAS)
  return RUBY_ATOMIC_VALUE_CAS(atomic->value, expect_value, new_value);
#elif defined(__GNUC__) || defined(__clang__)
  VALUE previous = expect_value;
  __atomic_compare_exchange_n(&atomic->value, &previous, new_value, 0,
                              __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  return previous;
#else
#error "concurrent-ruby-ext requires Ruby >= 3.0 or GCC/Clang atomic builtins"
#endif
}

static inline VALUE cr_atomic_value_exchange(cr_atomic_t *atomic, VALUE new_value) {
#if defined(RUBY_ATOMIC_VALUE_EXCHANGE)
  return RUBY_ATOMIC_VALUE_EXCHANGE(atomic->value, new_value);
#elif defined(__GNUC__) || defined(__clang__)
  return __atomic_exchange_n(&atomic->value, new_value, __ATOMIC_SEQ_CST);
#else
#error "concurrent-ruby-ext requires Ruby >= 3.0 or GCC/Clang atomic builtins"
#endif
}

VALUE ir_alloc(VALUE klass);
VALUE ir_initialize(int argc, VALUE *argv, VALUE self);
VALUE ir_get(VALUE self);
VALUE ir_set(VALUE self, VALUE new_value);
VALUE ir_get_and_set(VALUE self, VALUE new_value);
VALUE ir_compare_and_set(VALUE self, VALUE expect_value, VALUE new_value);

#endif

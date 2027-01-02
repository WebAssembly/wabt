const char* s_atomicops_source_declarations = R"w2c_template(#include <stdatomic.h>
)w2c_template"
R"w2c_template(
#ifndef WASM_RT_C11_AVAILABLE
)w2c_template"
R"w2c_template(#error "C11 is required for Wasm threads and shared memory support"
)w2c_template"
R"w2c_template(#endif
)w2c_template"
R"w2c_template(
#define ATOMIC_ALIGNMENT_CHECK(addr, t1) \
)w2c_template"
R"w2c_template(  if (UNLIKELY(addr % sizeof(t1))) {     \
)w2c_template"
R"w2c_template(    TRAP(UNALIGNED);                     \
)w2c_template"
R"w2c_template(  }
)w2c_template"
R"w2c_template(
#if !WABT_BIG_ENDIAN
)w2c_template"
R"w2c_template(#define DEFINE_SHARED_LOAD(name, t1, atomic_type, t2, t3, force_read)         \
)w2c_template"
R"w2c_template(  static inline t3 name##_unchecked(uint8_t* const wasm_rt_local_memory_base, \
)w2c_template"
R"w2c_template(                                    wasm_rt_shared_memory_t* mem, u64 addr) { \
)w2c_template"
R"w2c_template(    t1 result = atomic_load_explicit((_Atomic volatile t1*)&mem->data[addr],  \
)w2c_template"
R"w2c_template(                                     memory_order_relaxed);                   \
)w2c_template"
R"w2c_template(    t3 ret = (t3)(t2)result;                                                  \
)w2c_template"
R"w2c_template(    force_read(ret);                                                          \
)w2c_template"
R"w2c_template(    return ret;                                                               \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS0(name, _shared_, t1, return, t3)
)w2c_template"
R"w2c_template(#else
)w2c_template"
R"w2c_template(// Big endian should not use atomic_load_explicit to load float* as Wasm stores
)w2c_template"
R"w2c_template(// these in little endian. Loading arbitrary values into float's may result in
)w2c_template"
R"w2c_template(// loading bytes that get interpreted as signalling nans etc. We avoid this by
)w2c_template"
R"w2c_template(// loading into an unsigned type of the same size.
)w2c_template"
R"w2c_template(#define DEFINE_SHARED_LOAD(name, t1, atomic_type, t2, t3, force_read)         \
)w2c_template"
R"w2c_template(  static inline t3 name##_unchecked(uint8_t* const wasm_rt_local_memory_base, \
)w2c_template"
R"w2c_template(                                    wasm_rt_shared_memory_t* mem, u64 addr) { \
)w2c_template"
R"w2c_template(    atomic_type raw = WASM_ADJUST_ENDIAN_##atomic_type(                       \
)w2c_template"
R"w2c_template(        atomic_load_explicit((_Atomic volatile atomic_type*)&mem->data[addr], \
)w2c_template"
R"w2c_template(                             memory_order_relaxed));                          \
)w2c_template"
R"w2c_template(    t1 result;                                                                \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&result, &raw, sizeof(t1));                                \
)w2c_template"
R"w2c_template(    t3 ret = (t3)(t2)result;                                                  \
)w2c_template"
R"w2c_template(    force_read(ret);                                                          \
)w2c_template"
R"w2c_template(    return ret;                                                               \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS0(name, _shared_, t1, return, t3)
)w2c_template"
R"w2c_template(#endif
)w2c_template"
R"w2c_template(
DEFINE_SHARED_LOAD(i32_load_shared, u32, u32, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load_shared, u64, u64, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(f32_load_shared, f32, u32, f32, f32, FORCE_READ_FLOAT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(f64_load_shared, f64, u64, f64, f64, FORCE_READ_FLOAT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i32_load8_s_shared, s8, u8, s32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load8_s_shared, s8, u8, s64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i32_load8_u_shared, u8, u8, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load8_u_shared, u8, u8, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i32_load16_s_shared, s16, u16, s32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load16_s_shared, s16, u16, s64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i32_load16_u_shared, u16, u16, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load16_u_shared, u16, u16, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load32_s_shared, s32, u32, s64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_SHARED_LOAD(i64_load32_u_shared, u32, u32, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(
#if !WABT_BIG_ENDIAN
)w2c_template"
R"w2c_template(#define DEFINE_SHARED_STORE(name, t1, atomic_type, t2)                        \
)w2c_template"
R"w2c_template(  static inline void name##_unchecked(                                        \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                   \
)w2c_template"
R"w2c_template(    t1 wrapped = (t1)value;                                                   \
)w2c_template"
R"w2c_template(    atomic_store_explicit((_Atomic volatile t1*)&mem->data[addr], wrapped,    \
)w2c_template"
R"w2c_template(                          memory_order_relaxed);                              \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name, _shared_, t1, , void, t2)
)w2c_template"
R"w2c_template(#else
)w2c_template"
R"w2c_template(// Big endian should not use atomic_store_explicit to store float* for the same
)w2c_template"
R"w2c_template(// reason as the load
)w2c_template"
R"w2c_template(#define DEFINE_SHARED_STORE(name, t1, atomic_type, t2)                        \
)w2c_template"
R"w2c_template(  static inline void name##_unchecked(                                        \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                   \
)w2c_template"
R"w2c_template(    t1 wrapped = (t1)value;                                                   \
)w2c_template"
R"w2c_template(    atomic_type raw;                                                          \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&raw, &wrapped, sizeof(t1));                               \
)w2c_template"
R"w2c_template(    atomic_store_explicit((_Atomic volatile atomic_type*)&mem->data[addr],    \
)w2c_template"
R"w2c_template(                          WASM_ADJUST_ENDIAN_##atomic_type(raw),              \
)w2c_template"
R"w2c_template(                          memory_order_relaxed);                              \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name, _shared_, t1, , void, t2)
)w2c_template"
R"w2c_template(#endif
)w2c_template"
R"w2c_template(
DEFINE_SHARED_STORE(i32_store_shared, u32, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i64_store_shared, u64, u64, u64)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(f32_store_shared, f32, u32, f32)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(f64_store_shared, f64, u64, f64)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i32_store8_shared, u8, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i32_store16_shared, u16, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i64_store8_shared, u8, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i64_store16_shared, u16, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_SHARED_STORE(i64_store32_shared, u32, u32, u64)
)w2c_template"
R"w2c_template(
#define DEFINE_ATOMIC_LOAD(name, t1, t2, t3, force_read)                      \
)w2c_template"
R"w2c_template(  static inline t3 name##_unchecked(uint8_t* const wasm_rt_local_memory_base, \
)w2c_template"
R"w2c_template(                                    wasm_rt_memory_t* mem, u64 addr) {        \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 result;                                                                \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&result, MEM_ADDR_MEMOP(mem, addr), sizeof(t1));           \
)w2c_template"
R"w2c_template(    t3 ret = (t3)(t2)WASM_ADJUST_ENDIAN_##t1(result);                         \
)w2c_template"
R"w2c_template(    force_read(ret);                                                          \
)w2c_template"
R"w2c_template(    return ret;                                                               \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS0(name, _, t1, return, t3)                                    \
)w2c_template"
R"w2c_template(  static inline t3 name##_shared_unchecked(                                   \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr) {                                                             \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 result = atomic_load((_Atomic volatile t1*)&mem->data[addr]);          \
)w2c_template"
R"w2c_template(    t3 ret = (t3)(t2)WASM_ADJUST_ENDIAN_##t1(result);                         \
)w2c_template"
R"w2c_template(    force_read(ret);                                                          \
)w2c_template"
R"w2c_template(    return ret;                                                               \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS0(name##_shared, _shared_, t1, return, t3)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_LOAD(i32_atomic_load, u32, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i64_atomic_load, u64, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i32_atomic_load8_u, u8, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i64_atomic_load8_u, u8, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i32_atomic_load16_u, u16, u32, u32, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i64_atomic_load16_u, u16, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_LOAD(i64_atomic_load32_u, u32, u64, u64, FORCE_READ_INT)
)w2c_template"
R"w2c_template(
#define DEFINE_ATOMIC_STORE(name, t1, t2)                                     \
)w2c_template"
R"w2c_template(  static inline void name##_unchecked(                                        \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_memory_t* mem,        \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                   \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 wrapped = WASM_ADJUST_ENDIAN_##t1((t1)value);                          \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(MEM_ADDR_MEMOP(mem, addr), &wrapped, sizeof(t1));          \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name, _, t1, , void, t2)                                    \
)w2c_template"
R"w2c_template(  static inline void name##_shared_unchecked(                                 \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                   \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 wrapped = WASM_ADJUST_ENDIAN_##t1((t1)value);                          \
)w2c_template"
R"w2c_template(    atomic_store((_Atomic volatile t1*)&mem->data[addr], wrapped);            \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name##_shared, _shared_, t1, , void, t2)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_STORE(i32_atomic_store, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i64_atomic_store, u64, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i32_atomic_store8, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i32_atomic_store16, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i64_atomic_store8, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i64_atomic_store16, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_STORE(i64_atomic_store32, u32, u64)
)w2c_template"
R"w2c_template(
#if WABT_BIG_ENDIAN
)w2c_template"
R"w2c_template(// Since native read-modify-write  operations expect values to have the host
)w2c_template"
R"w2c_template(// endianness, we can use them. So we have to do this in multiple steps, while
)w2c_template"
R"w2c_template(// checking that the value hasn't changed in the middle.
)w2c_template"
R"w2c_template(#define WASM_RT_ATOMIC_RMW(t, ptr, value, opname, op, ret)    \
)w2c_template"
R"w2c_template(  do {                                                        \
)w2c_template"
R"w2c_template(    t raw = atomic_load(ptr);                                 \
)w2c_template"
R"w2c_template(    while (1) {                                               \
)w2c_template"
R"w2c_template(      ret = WASM_ADJUST_ENDIAN_##t(raw);                      \
)w2c_template"
R"w2c_template(      t new_raw = WASM_ADJUST_ENDIAN_##t((ret)op(value));     \
)w2c_template"
R"w2c_template(      if (atomic_compare_exchange_weak(ptr, &raw, new_raw)) { \
)w2c_template"
R"w2c_template(        break;                                                \
)w2c_template"
R"w2c_template(      }                                                       \
)w2c_template"
R"w2c_template(    }                                                         \
)w2c_template"
R"w2c_template(  } while (0)
)w2c_template"
R"w2c_template(#else
)w2c_template"
R"w2c_template(#define WASM_RT_ATOMIC_RMW(t, ptr, value, opname, op, ret) \
)w2c_template"
R"w2c_template(  ret = atomic_##opname(ptr, value)
)w2c_template"
R"w2c_template(#endif
)w2c_template"
R"w2c_template(
#define DEFINE_ATOMIC_RMW(name, opname, op, t1, t2)                           \
)w2c_template"
R"w2c_template(  static inline t2 name##_unchecked(uint8_t* const wasm_rt_local_memory_base, \
)w2c_template"
R"w2c_template(                                    wasm_rt_memory_t* mem, u64 addr,          \
)w2c_template"
R"w2c_template(                                    t2 value) {                               \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 wrapped = (t1)value;                                                   \
)w2c_template"
R"w2c_template(    t1 ret;                                                                   \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&ret, MEM_ADDR_MEMOP(mem, addr), sizeof(t1));              \
)w2c_template"
R"w2c_template(    ret = WASM_ADJUST_ENDIAN_##t1(ret);                                       \
)w2c_template"
R"w2c_template(    t1 newval = WASM_ADJUST_ENDIAN_##t1(ret op wrapped);                      \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(MEM_ADDR_MEMOP(mem, addr), &newval, sizeof(t1));           \
)w2c_template"
R"w2c_template(    return (t2)ret;                                                           \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name, _, t1, return, t2, t2)                                \
)w2c_template"
R"w2c_template(  static inline t2 name##_shared_unchecked(                                   \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                   \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                         \
)w2c_template"
R"w2c_template(    t1 wrapped = (t1)value;                                                   \
)w2c_template"
R"w2c_template(    t1 ret;                                                                   \
)w2c_template"
R"w2c_template(    WASM_RT_ATOMIC_RMW(t1, (_Atomic volatile t1*)&mem->data[addr], wrapped,   \
)w2c_template"
R"w2c_template(                       opname, op, ret);                                      \
)w2c_template"
R"w2c_template(    return (t2)ret;                                                           \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name##_shared, _shared_, t1, return, t2, t2)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_RMW(i32_atomic_rmw8_add_u, fetch_add, +, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw16_add_u, fetch_add, +, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw_add, fetch_add, +, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw8_add_u, fetch_add, +, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw16_add_u, fetch_add, +, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw32_add_u, fetch_add, +, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw_add, fetch_add, +, u64, u64)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_RMW(i32_atomic_rmw8_sub_u, fetch_sub, -, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw16_sub_u, fetch_sub, -, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw_sub, fetch_sub, -, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw8_sub_u, fetch_sub, -, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw16_sub_u, fetch_sub, -, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw32_sub_u, fetch_sub, -, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw_sub, fetch_sub, -, u64, u64)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_RMW(i32_atomic_rmw8_and_u, fetch_and, &, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw16_and_u, fetch_and, &, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw_and, fetch_and, &, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw8_and_u, fetch_and, &, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw16_and_u, fetch_and, &, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw32_and_u, fetch_and, &, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw_and, fetch_and, &, u64, u64)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_RMW(i32_atomic_rmw8_or_u, fetch_or, |, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw16_or_u, fetch_or, |, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw_or, fetch_or, |, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw8_or_u, fetch_or, |, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw16_or_u, fetch_or, |, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw32_or_u, fetch_or, |, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw_or, fetch_or, |, u64, u64)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_RMW(i32_atomic_rmw8_xor_u, fetch_xor, ^, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw16_xor_u, fetch_xor, ^, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i32_atomic_rmw_xor, fetch_xor, ^, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw8_xor_u, fetch_xor, ^, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw16_xor_u, fetch_xor, ^, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw32_xor_u, fetch_xor, ^, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_RMW(i64_atomic_rmw_xor, fetch_xor, ^, u64, u64)
)w2c_template"
R"w2c_template(
#define DEFINE_ATOMIC_XCHG(name, opname, t1, t2)                               \
)w2c_template"
R"w2c_template(  static inline t2 name##_unchecked(uint8_t* const wasm_rt_local_memory_base,  \
)w2c_template"
R"w2c_template(                                    wasm_rt_memory_t* mem, u64 addr,           \
)w2c_template"
R"w2c_template(                                    t2 value) {                                \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                          \
)w2c_template"
R"w2c_template(    t1 wrapped = WASM_ADJUST_ENDIAN_##t1((t1)value);                           \
)w2c_template"
R"w2c_template(    t1 ret;                                                                    \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&ret, MEM_ADDR_MEMOP(mem, addr), sizeof(t1));               \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(MEM_ADDR_MEMOP(mem, addr), &wrapped, sizeof(t1));           \
)w2c_template"
R"w2c_template(    return (t2)WASM_ADJUST_ENDIAN_##t1(ret);                                   \
)w2c_template"
R"w2c_template(  }                                                                            \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name, _, t1, return, t2, t2)                                 \
)w2c_template"
R"w2c_template(  static inline t2 name##_shared_unchecked(                                    \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem,  \
)w2c_template"
R"w2c_template(      u64 addr, t2 value) {                                                    \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t1);                                          \
)w2c_template"
R"w2c_template(    t1 wrapped = WASM_ADJUST_ENDIAN_##t1((t1)value);                           \
)w2c_template"
R"w2c_template(    t1 ret = atomic_##opname((_Atomic volatile t1*)&mem->data[addr], wrapped); \
)w2c_template"
R"w2c_template(    return (t2)WASM_ADJUST_ENDIAN_##t1(ret);                                   \
)w2c_template"
R"w2c_template(  }                                                                            \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS1(name##_shared, _shared_, t1, return, t2, t2)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_XCHG(i32_atomic_rmw8_xchg_u, exchange, u8, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i32_atomic_rmw16_xchg_u, exchange, u16, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i32_atomic_rmw_xchg, exchange, u32, u32)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i64_atomic_rmw8_xchg_u, exchange, u8, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i64_atomic_rmw16_xchg_u, exchange, u16, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i64_atomic_rmw32_xchg_u, exchange, u32, u64)
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_XCHG(i64_atomic_rmw_xchg, exchange, u64, u64)
)w2c_template"
R"w2c_template(
#define DEFINE_ATOMIC_CMP_XCHG(name, t1, t2)                                  \
)w2c_template"
R"w2c_template(  static inline t1 name##_unchecked(uint8_t* const wasm_rt_local_memory_base, \
)w2c_template"
R"w2c_template(                                    wasm_rt_memory_t* mem, u64 addr,          \
)w2c_template"
R"w2c_template(                                    t1 expected, t1 replacement) {            \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t2);                                         \
)w2c_template"
R"w2c_template(    t2 expected_wrapped = WASM_ADJUST_ENDIAN_##t2((t2)expected);              \
)w2c_template"
R"w2c_template(    t2 replacement_wrapped = WASM_ADJUST_ENDIAN_##t2((t2)replacement);        \
)w2c_template"
R"w2c_template(    t2 ret;                                                                   \
)w2c_template"
R"w2c_template(    wasm_rt_memcpy(&ret, MEM_ADDR_MEMOP(mem, addr), sizeof(t2));              \
)w2c_template"
R"w2c_template(    if (ret == expected_wrapped) {                                            \
)w2c_template"
R"w2c_template(      wasm_rt_memcpy(MEM_ADDR_MEMOP(mem, addr), &replacement_wrapped,         \
)w2c_template"
R"w2c_template(                     sizeof(t2));                                             \
)w2c_template"
R"w2c_template(    }                                                                         \
)w2c_template"
R"w2c_template(    return (t1)WASM_ADJUST_ENDIAN_##t2(ret);                                  \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS2(name, _, t2, return, t1, t1, t1)                            \
)w2c_template"
R"w2c_template(  static inline t1 name##_shared_unchecked(                                   \
)w2c_template"
R"w2c_template(      uint8_t* const wasm_rt_local_memory_base, wasm_rt_shared_memory_t* mem, \
)w2c_template"
R"w2c_template(      u64 addr, t1 expected, t1 replacement) {                                \
)w2c_template"
R"w2c_template(    ATOMIC_ALIGNMENT_CHECK(addr, t2);                                         \
)w2c_template"
R"w2c_template(    t2 expected_wrapped = WASM_ADJUST_ENDIAN_##t2((t2)expected);              \
)w2c_template"
R"w2c_template(    t2 replacement_wrapped = WASM_ADJUST_ENDIAN_##t2((t2)replacement);        \
)w2c_template"
R"w2c_template(    atomic_compare_exchange_strong((_Atomic volatile t2*)&mem->data[addr],    \
)w2c_template"
R"w2c_template(                                   &expected_wrapped, replacement_wrapped);   \
)w2c_template"
R"w2c_template(    return (t1)WASM_ADJUST_ENDIAN_##t2(expected_wrapped);                     \
)w2c_template"
R"w2c_template(  }                                                                           \
)w2c_template"
R"w2c_template(  DEF_MEM_CHECKS2(name##_shared, _shared_, t2, return, t1, t1, t1)
)w2c_template"
R"w2c_template(
DEFINE_ATOMIC_CMP_XCHG(i32_atomic_rmw8_cmpxchg_u, u32, u8);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i32_atomic_rmw16_cmpxchg_u, u32, u16);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i32_atomic_rmw_cmpxchg, u32, u32);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i64_atomic_rmw8_cmpxchg_u, u64, u8);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i64_atomic_rmw16_cmpxchg_u, u64, u16);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i64_atomic_rmw32_cmpxchg_u, u64, u32);
)w2c_template"
R"w2c_template(DEFINE_ATOMIC_CMP_XCHG(i64_atomic_rmw_cmpxchg, u64, u64);
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_wait32_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u32 expected,
)w2c_template"
R"w2c_template(    u64 timeout) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  (void)mem;
)w2c_template"
R"w2c_template(  (void)expected;
)w2c_template"
R"w2c_template(  (void)timeout;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u32);
)w2c_template"
R"w2c_template(  TRAP(OOB);
)w2c_template"
R"w2c_template(  return 0;
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS2(memory_atomic_wait32, _, u32, return, u32, u32, u64)
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_wait32_shared_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_shared_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u32 expected,
)w2c_template"
R"w2c_template(    u64 timeout) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u32);
)w2c_template"
R"w2c_template(  return wasm_rt_atomic_wait32(mem, addr, WASM_ADJUST_ENDIAN_u32(expected),
)w2c_template"
R"w2c_template(                               (int64_t)timeout);
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS2(memory_atomic_wait32_shared,
)w2c_template"
R"w2c_template(                _shared_,
)w2c_template"
R"w2c_template(                u32,
)w2c_template"
R"w2c_template(                return,
)w2c_template"
R"w2c_template(                u32,
)w2c_template"
R"w2c_template(                u32,
)w2c_template"
R"w2c_template(                u64)
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_wait64_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u64 expected,
)w2c_template"
R"w2c_template(    u64 timeout) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  (void)mem;
)w2c_template"
R"w2c_template(  (void)expected;
)w2c_template"
R"w2c_template(  (void)timeout;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u64);
)w2c_template"
R"w2c_template(  TRAP(OOB);
)w2c_template"
R"w2c_template(  return 0;
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS2(memory_atomic_wait64, _, u64, return, u32, u64, u64)
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_wait64_shared_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_shared_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u64 expected,
)w2c_template"
R"w2c_template(    u64 timeout) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u64);
)w2c_template"
R"w2c_template(  return wasm_rt_atomic_wait64(mem, addr, WASM_ADJUST_ENDIAN_u64(expected),
)w2c_template"
R"w2c_template(                               (int64_t)timeout);
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS2(memory_atomic_wait64_shared,
)w2c_template"
R"w2c_template(                _shared_,
)w2c_template"
R"w2c_template(                u64,
)w2c_template"
R"w2c_template(                return,
)w2c_template"
R"w2c_template(                u32,
)w2c_template"
R"w2c_template(                u64,
)w2c_template"
R"w2c_template(                u64)
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_notify_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u32 count) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  (void)mem;
)w2c_template"
R"w2c_template(  (void)count;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u32);
)w2c_template"
R"w2c_template(  return 0;
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS1(memory_atomic_notify, _, u32, return, u32, u32)
)w2c_template"
R"w2c_template(
static inline u32 memory_atomic_notify_shared_unchecked(
)w2c_template"
R"w2c_template(    uint8_t* const wasm_rt_local_memory_base,
)w2c_template"
R"w2c_template(    wasm_rt_shared_memory_t* mem,
)w2c_template"
R"w2c_template(    u64 addr,
)w2c_template"
R"w2c_template(    u32 count) {
)w2c_template"
R"w2c_template(  (void)wasm_rt_local_memory_base;
)w2c_template"
R"w2c_template(  ATOMIC_ALIGNMENT_CHECK(addr, u32);
)w2c_template"
R"w2c_template(  return wasm_rt_atomic_notify(mem, addr, count);
)w2c_template"
R"w2c_template(}
)w2c_template"
R"w2c_template(DEF_MEM_CHECKS1(memory_atomic_notify_shared, _shared_, u32, return, u32, u32)
)w2c_template"
R"w2c_template(
#define atomic_fence() atomic_thread_fence(memory_order_seq_cst)
)w2c_template"
;

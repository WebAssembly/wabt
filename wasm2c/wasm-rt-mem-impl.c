/*
 * Copyright 2018 WebAssembly Community Group participants
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "wasm-rt-impl.h"

#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <time.h>
#endif

#ifdef WASM_RT_GROW_FAILED_HANDLER
extern void WASM_RT_GROW_FAILED_HANDLER();
#endif

#define PTHREAD_MEMORY_LOCK_VAR_INIT(name)      \
  if (pthread_mutex_init(&(name), NULL) != 0) { \
    fprintf(stderr, "Lock init failed\n");      \
    abort();                                    \
  }
#define PTHREAD_MEMORY_LOCK_AQUIRE(name)      \
  if (pthread_mutex_lock(&(name)) != 0) {     \
    fprintf(stderr, "Lock acquire failed\n"); \
    abort();                                  \
  }
#define PTHREAD_MEMORY_LOCK_RELEASE(name)     \
  if (pthread_mutex_unlock(&(name)) != 0) {   \
    fprintf(stderr, "Lock release failed\n"); \
    abort();                                  \
  }

#define WIN_MEMORY_LOCK_VAR_INIT(name) InitializeCriticalSection(&(name))
#define WIN_MEMORY_LOCK_AQUIRE(name) EnterCriticalSection(&(name))
#define WIN_MEMORY_LOCK_RELEASE(name) LeaveCriticalSection(&(name))

static bool u64_mult_overflow(uint64_t a, uint64_t b, uint64_t* result) {
  uint64_t x = a * b;
  *result = x;
  if (a != 0 && x / a != b) {
    // overflow
    return true;
  }
  return false;
}

#if WASM_RT_USE_MMAP

#ifdef _WIN32
static void* os_mmap(size_t size) {
  void* ret = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_NOACCESS);
  return ret;
}

static int os_munmap(void* addr, size_t size) {
  // Windows can only unmap the whole mapping
  (void)size; /* unused */
  BOOL succeeded = VirtualFree(addr, 0, MEM_RELEASE);
  return succeeded ? 0 : -1;
}

static int os_mprotect(void* addr, size_t size) {
  if (size == 0) {
    return 0;
  }
  void* ret = VirtualAlloc(addr, size, MEM_COMMIT, PAGE_READWRITE);
  if (ret == addr) {
    return 0;
  }
  VirtualFree(addr, 0, MEM_RELEASE);
  return -1;
}

static void os_print_last_error(const char* msg) {
  DWORD errorMessageID = GetLastError();
  if (errorMessageID != 0) {
    LPSTR messageBuffer = 0;
    // The api creates the buffer that holds the message
    size_t size = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
            FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL, errorMessageID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPSTR)&messageBuffer, 0, NULL);
    (void)size;
    printf("%s. %s\n", msg, messageBuffer);
    LocalFree(messageBuffer);
  } else {
    printf("%s. No error code.\n", msg);
  }
}

#else /* !_WIN32 */

static void* os_mmap(size_t size) {
  int map_prot = PROT_NONE;
  int map_flags = MAP_ANONYMOUS | MAP_PRIVATE;
  uint8_t* addr = mmap(NULL, size, map_prot, map_flags, -1, 0);
  if (addr == MAP_FAILED)
    return NULL;
  return addr;
}

static int os_munmap(void* addr, size_t size) {
  return munmap(addr, size);
}

static int os_mprotect(void* addr, size_t size) {
  if (size == 0) {
    return 0;
  }
  return mprotect(addr, size, PROT_READ | PROT_WRITE);
}

static void os_print_last_error(const char* msg) {
  perror(msg);
}

#endif /* _WIN32 */

static uint64_t round_up_to_os_page_size(uint64_t size) {
  // page size should be initialized
  assert(g_native_page_size);
  // Keep an explicit check that isn't removed from the release builds
  if (!g_native_page_size) {
    return 0;
  }
  uint64_t remainder = size % g_native_page_size;
  if (remainder != 0) {
    uint64_t increment = g_native_page_size - remainder;
    uint64_t new_size = size + increment;
    if (new_size < size) {
      // overflow. Return 0 on error
      return 0;
    }
    size = new_size;
  }
  return size;
}

// Only used for memory32. Returns the virtual memory reservation size including
// guard pages.
static uint64_t get_mmap_size_for_memory32(uint64_t max_pages,
                                           uint32_t page_size) {
  bool is_default32 = page_size == WASM_DEFAULT_PAGE_SIZE;
#if WASM_RT_MEMCHECK_GUARD_PAGES
  if (is_default32) {
    /* Reserve 8GiB. */
    const uint64_t max_size = 0x200000000ul;
    return max_size;
  }
#endif

  uint64_t max_size = page_size;
  if (max_pages != 0) {
    if (u64_mult_overflow(max_pages, page_size, &max_size)) {
      return 0;
    }
  } else if (is_default32) {
    /* Reserve 4GiB. */
    max_size = 0x100000000ul;
  }
  return round_up_to_os_page_size(max_size);
}

#endif /* WASM_RT_USE_MMAP */

// On 32-bit hosts a byte length can exceed SIZE_MAX, which calloc and realloc
// would silently truncate.
static bool u64_fits_size_t(uint64_t size) {
  return size <= SIZE_MAX;
}

// Include operations for memory
#define WASM_RT_MEM_OPS
#include "wasm-rt-mem-impl-helper.inc"
#undef WASM_RT_MEM_OPS

// Include operations for shared memory
#define WASM_RT_MEM_OPS_SHARED
#include "wasm-rt-mem-impl-helper.inc"
#undef WASM_RT_MEM_OPS_SHARED

#ifdef WASM_RT_C11_AVAILABLE

#include <stdatomic.h>

#define WASM_RT_WAIT_BUCKETS 256

typedef struct wasm_rt_waiter_t {
  const wasm_rt_shared_memory_t* memory;
  uint64_t addr;
  bool woken;
#if WASM_RT_USE_CRITICALSECTION
  CONDITION_VARIABLE cv;
#else
  pthread_cond_t cv;
#endif
  struct wasm_rt_waiter_t* prev;
  struct wasm_rt_waiter_t* next;
} wasm_rt_waiter_t;

typedef struct {
  WASM_RT_MUTEX lock;
  wasm_rt_waiter_t* head;
  wasm_rt_waiter_t* tail;
} wasm_rt_wait_bucket_t;

static wasm_rt_wait_bucket_t s_wait_buckets[WASM_RT_WAIT_BUCKETS];

#if WASM_RT_USE_CRITICALSECTION
static INIT_ONCE s_wait_table_once = INIT_ONCE_STATIC_INIT;

static BOOL CALLBACK wasm_rt_wait_table_init_once(PINIT_ONCE once,
                                                  PVOID param,
                                                  PVOID* ctx) {
  (void)once;
  (void)param;
  (void)ctx;
  for (size_t i = 0; i < WASM_RT_WAIT_BUCKETS; ++i) {
    InitializeCriticalSection(&s_wait_buckets[i].lock);
    s_wait_buckets[i].head = NULL;
    s_wait_buckets[i].tail = NULL;
  }
  return TRUE;
}

static void wasm_rt_wait_table_init(void) {
  InitOnceExecuteOnce(&s_wait_table_once, wasm_rt_wait_table_init_once, NULL,
                      NULL);
}

static inline void wasm_rt_wait_bucket_lock(wasm_rt_wait_bucket_t* b) {
  EnterCriticalSection(&b->lock);
}

static inline void wasm_rt_wait_bucket_unlock(wasm_rt_wait_bucket_t* b) {
  LeaveCriticalSection(&b->lock);
}
#else
static pthread_once_t s_wait_table_once = PTHREAD_ONCE_INIT;

static void wasm_rt_wait_table_init_once(void) {
  for (size_t i = 0; i < WASM_RT_WAIT_BUCKETS; ++i) {
    PTHREAD_MEMORY_LOCK_VAR_INIT(s_wait_buckets[i].lock);
    s_wait_buckets[i].head = NULL;
    s_wait_buckets[i].tail = NULL;
  }
}

static void wasm_rt_wait_table_init(void) {
  pthread_once(&s_wait_table_once, wasm_rt_wait_table_init_once);
}

static inline void wasm_rt_wait_bucket_lock(wasm_rt_wait_bucket_t* b) {
  PTHREAD_MEMORY_LOCK_AQUIRE(b->lock);
}

static inline void wasm_rt_wait_bucket_unlock(wasm_rt_wait_bucket_t* b) {
  PTHREAD_MEMORY_LOCK_RELEASE(b->lock);
}
#endif

static wasm_rt_wait_bucket_t* wasm_rt_wait_bucket_for(
    const wasm_rt_shared_memory_t* memory,
    uint64_t addr) {
  uintptr_t h = ((uintptr_t)memory >> 4) ^ (uintptr_t)(addr >> 2) ^
                (uintptr_t)(addr >> 10);
  return &s_wait_buckets[h & (WASM_RT_WAIT_BUCKETS - 1)];
}

static void wasm_rt_waiter_enqueue(wasm_rt_wait_bucket_t* b,
                                   wasm_rt_waiter_t* w) {
  w->prev = b->tail;
  w->next = NULL;
  if (b->tail) {
    b->tail->next = w;
  } else {
    b->head = w;
  }
  b->tail = w;
}

static void wasm_rt_waiter_unlink(wasm_rt_wait_bucket_t* b,
                                  wasm_rt_waiter_t* w) {
  if (w->prev) {
    w->prev->next = w->next;
  } else if (b->head == w) {
    b->head = w->next;
  }
  if (w->next) {
    w->next->prev = w->prev;
  } else if (b->tail == w) {
    b->tail = w->prev;
  }
  w->prev = NULL;
  w->next = NULL;
}

static uint32_t wasm_rt_atomic_wait_impl(wasm_rt_shared_memory_t* memory,
                                         uint64_t addr,
                                         bool is64,
                                         uint64_t expected,
                                         int64_t timeout_ns) {
  uint64_t width = is64 ? sizeof(uint64_t) : sizeof(uint32_t);
  if (!memory || !memory->data || addr > memory->size ||
      memory->size - addr < width) {
    wasm_rt_trap(WASM_RT_TRAP_OOB);
  }
  if ((addr & (width - 1)) != 0) {
    wasm_rt_trap(WASM_RT_TRAP_UNALIGNED);
  }

  wasm_rt_wait_table_init();
  wasm_rt_wait_bucket_t* bucket = wasm_rt_wait_bucket_for(memory, addr);
  wasm_rt_wait_bucket_lock(bucket);

  bool matches;
  if (is64) {
    _Atomic volatile uint64_t* ptr =
        (_Atomic volatile uint64_t*)(memory->data + addr);
    matches = atomic_load(ptr) == expected;
  } else {
    _Atomic volatile uint32_t* ptr =
        (_Atomic volatile uint32_t*)(memory->data + addr);
    matches = atomic_load(ptr) == (uint32_t)expected;
  }

  if (!matches) {
    wasm_rt_wait_bucket_unlock(bucket);
    return 1; /* not-equal */
  }
  if (timeout_ns == 0) {
    wasm_rt_wait_bucket_unlock(bucket);
    return 2; /* timed-out */
  }

  wasm_rt_waiter_t waiter;
  waiter.memory = memory;
  waiter.addr = addr;
  waiter.woken = false;
  waiter.prev = NULL;
  waiter.next = NULL;

#if WASM_RT_USE_CRITICALSECTION
  InitializeConditionVariable(&waiter.cv);
  wasm_rt_waiter_enqueue(bucket, &waiter);
  if (timeout_ns < 0) {
    while (!waiter.woken) {
      SleepConditionVariableCS(&waiter.cv, &bucket->lock, INFINITE);
    }
  } else {
    uint64_t start_ms = GetTickCount64();
    uint64_t timeout_ms = ((uint64_t)timeout_ns + 999999ULL) / 1000000ULL;
    while (!waiter.woken) {
      uint64_t elapsed_ms = GetTickCount64() - start_ms;
      if (elapsed_ms >= timeout_ms) {
        break;
      }
      uint64_t rem_ms = timeout_ms - elapsed_ms;
      DWORD wait_ms = (rem_ms > (uint64_t)INFINITE - 1) ? (INFINITE - 1)
                                                        : (DWORD)rem_ms;
      if (!SleepConditionVariableCS(&waiter.cv, &bucket->lock, wait_ms) &&
          GetLastError() == ERROR_TIMEOUT) {
        if (GetTickCount64() - start_ms >= timeout_ms) {
          break;
        }
      }
    }
  }
#else
  if (pthread_cond_init(&waiter.cv, NULL) != 0) {
    wasm_rt_wait_bucket_unlock(bucket);
    fprintf(stderr, "Cond init failed\n");
    abort();
  }
  wasm_rt_waiter_enqueue(bucket, &waiter);
  if (timeout_ns < 0) {
    while (!waiter.woken) {
      pthread_cond_wait(&waiter.cv, &bucket->lock);
    }
  } else {
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    uint64_t add_sec = (uint64_t)timeout_ns / 1000000000ULL;
    uint64_t add_nsec = (uint64_t)timeout_ns % 1000000000ULL;
    uint64_t total_nsec = (uint64_t)deadline.tv_nsec + add_nsec;
    add_sec += total_nsec / 1000000000ULL;
    deadline.tv_nsec = (long)(total_nsec % 1000000000ULL);
    if (add_sec > (uint64_t)(INT64_MAX - deadline.tv_sec)) {
      /* Clamp far-future deadlines instead of overflowing time_t. */
      while (!waiter.woken) {
        pthread_cond_wait(&waiter.cv, &bucket->lock);
      }
    } else {
      deadline.tv_sec += (time_t)add_sec;
      while (!waiter.woken) {
        int rc = pthread_cond_timedwait(&waiter.cv, &bucket->lock, &deadline);
        if (rc == ETIMEDOUT) {
          break;
        }
      }
    }
  }
#endif

  bool woken = waiter.woken;
  if (!woken) {
    wasm_rt_waiter_unlink(bucket, &waiter);
  }
  wasm_rt_wait_bucket_unlock(bucket);
#if !WASM_RT_USE_CRITICALSECTION
  pthread_cond_destroy(&waiter.cv);
#endif
  return woken ? 0 : 2;
}

uint32_t wasm_rt_atomic_wait32(wasm_rt_shared_memory_t* memory,
                               uint64_t addr,
                               uint32_t expected,
                               int64_t timeout_ns) {
  return wasm_rt_atomic_wait_impl(memory, addr, false, expected, timeout_ns);
}

uint32_t wasm_rt_atomic_wait64(wasm_rt_shared_memory_t* memory,
                               uint64_t addr,
                               uint64_t expected,
                               int64_t timeout_ns) {
  return wasm_rt_atomic_wait_impl(memory, addr, true, expected, timeout_ns);
}

uint32_t wasm_rt_atomic_notify(wasm_rt_shared_memory_t* memory,
                               uint64_t addr,
                               uint32_t count) {
  if (!memory || !memory->data || addr > memory->size ||
      memory->size - addr < sizeof(uint32_t)) {
    wasm_rt_trap(WASM_RT_TRAP_OOB);
  }
  if ((addr & 3ULL) != 0) {
    wasm_rt_trap(WASM_RT_TRAP_UNALIGNED);
  }
  if (count == 0) {
    return 0;
  }

  wasm_rt_wait_table_init();
  wasm_rt_wait_bucket_t* bucket = wasm_rt_wait_bucket_for(memory, addr);
  wasm_rt_wait_bucket_lock(bucket);

  uint32_t woken = 0;
  wasm_rt_waiter_t* cur = bucket->head;
  while (cur && woken < count) {
    wasm_rt_waiter_t* next = cur->next;
    if (cur->memory == memory && cur->addr == addr) {
      wasm_rt_waiter_unlink(bucket, cur);
      cur->woken = true;
#if WASM_RT_USE_CRITICALSECTION
      WakeConditionVariable(&cur->cv);
#else
      pthread_cond_signal(&cur->cv);
#endif
      woken++;
    }
    cur = next;
  }

  wasm_rt_wait_bucket_unlock(bucket);
  return woken;
}

#endif /* WASM_RT_C11_AVAILABLE */

#undef C11_MEMORY_LOCK_VAR_INIT
#undef C11_MEMORY_LOCK_AQUIRE
#undef C11_MEMORY_LOCK_RELEASE
#undef PTHREAD_MEMORY_LOCK_VAR_INIT
#undef PTHREAD_MEMORY_LOCK_AQUIRE
#undef PTHREAD_MEMORY_LOCK_RELEASE
#undef WIN_MEMORY_LOCK_VAR_INIT
#undef WIN_MEMORY_LOCK_AQUIRE
#undef WIN_MEMORY_LOCK_RELEASE

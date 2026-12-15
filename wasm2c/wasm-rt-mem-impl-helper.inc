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

// This file is used as a template to generate code for regular memories or for
// shared memories. For this, the file must be included after defining either
// WASM_RT_MEM_OPS or WASM_RT_MEM_OPS_SHARED.

#if defined(WASM_RT_MEM_OPS) && defined(WASM_RT_MEM_OPS_SHARED)
#error \
    "Expected only one of { WASM_RT_MEM_OPS, WASM_RT_MEM_OPS_SHARED } to be defined"
#elif !defined(WASM_RT_MEM_OPS) && !defined(WASM_RT_MEM_OPS_SHARED)
#error \
    "Expected one of { WASM_RT_MEM_OPS, WASM_RT_MEM_OPS_SHARED } to be defined"
#endif

// Shared memory operations are defined only if we have C11
#if defined(WASM_RT_MEM_OPS) || \
    (defined(WASM_RT_MEM_OPS_SHARED) && defined(WASM_RT_C11_AVAILABLE))

#ifdef WASM_RT_MEM_OPS

// Memory operations on wasm_rt_memory_t
#define MEMORY_TYPE wasm_rt_memory_t
#define MEMORY_API_NAME(name) name
#define MEMORY_CELL_TYPE uint8_t*
#define MEMORY_LOCK_VAR_INIT(name)
#define MEMORY_LOCK_AQUIRE(name)
#define MEMORY_LOCK_RELEASE(name)

#else

// Memory operations on wasm_rt_shared_memory_t
#define MEMORY_TYPE wasm_rt_shared_memory_t
#define MEMORY_API_NAME(name) name##_shared
#define MEMORY_CELL_TYPE _Atomic volatile uint8_t*

#if WASM_RT_USE_CRITICALSECTION
#define MEMORY_LOCK_VAR_INIT(name) WIN_MEMORY_LOCK_VAR_INIT(name)
#define MEMORY_LOCK_AQUIRE(name) WIN_MEMORY_LOCK_AQUIRE(name)
#define MEMORY_LOCK_RELEASE(name) WIN_MEMORY_LOCK_RELEASE(name)
#elif WASM_RT_USE_PTHREADS
#define MEMORY_LOCK_VAR_INIT(name) PTHREAD_MEMORY_LOCK_VAR_INIT(name)
#define MEMORY_LOCK_AQUIRE(name) PTHREAD_MEMORY_LOCK_AQUIRE(name)
#define MEMORY_LOCK_RELEASE(name) PTHREAD_MEMORY_LOCK_RELEASE(name)
#endif

#endif

bool MEMORY_API_NAME(wasm_rt_memory_is_default32)(const MEMORY_TYPE* memory) {
  return memory->page_size == WASM_DEFAULT_PAGE_SIZE && !memory->is64;
}

#if WASM_RT_USE_MMAP
static bool MEMORY_API_NAME(wasm_rt_memory_is_masked64)(
    const MEMORY_TYPE* memory) {
#if WASM_RT_NONCONFORMING_MEM64_MASK
  return memory->is64 && memory->page_size == WASM_DEFAULT_PAGE_SIZE;
#else
  (void)memory;
  return false;
#endif
}
#endif

void MEMORY_API_NAME(wasm_rt_allocate_memory)(MEMORY_TYPE* memory,
                                              uint64_t initial_pages,
                                              uint64_t max_pages,
                                              bool is64,
                                              uint32_t page_size) {
  uint64_t byte_length;
  if (u64_mult_overflow(initial_pages, page_size, &byte_length) ||
      !u64_fits_size_t(byte_length)) {
    abort();
  }
  memory->size = byte_length;
  memory->pages = initial_pages;
  memory->max_pages = max_pages;
  memory->is64 = is64;
  memory->page_size = page_size;
  MEMORY_LOCK_VAR_INIT(memory->mem_lock);

#if WASM_RT_USE_MMAP
  const bool is_masked64 = MEMORY_API_NAME(wasm_rt_memory_is_masked64)(memory);
  if (!memory->is64 || is_masked64) {
    uint64_t mmap_size;
    if (!memory->is64) {
      mmap_size =
          get_mmap_size_for_memory32(memory->max_pages, memory->page_size);
    } else {
#if WASM_RT_NONCONFORMING_MEM64_MASK
      if (byte_length > WASM_RT_MEM64_VIRTUAL_SIZE) {
        abort();
      }
      mmap_size = get_mmap_size_for_memory64();
#else
      mmap_size = 0;
#endif
    }
    if (mmap_size == 0 || !u64_fits_size_t(mmap_size)) {
      abort();
    }
    uint8_t* addr = os_mmap(mmap_size);
    if (!addr) {
      os_print_last_error("os_mmap failed.");
      abort();
    }
    const uint64_t committed_size = round_up_to_os_page_size(byte_length);
    // If round up returned an invalid value, fail.
    if ((byte_length != 0 && committed_size == 0) ||
        !u64_fits_size_t(committed_size)) {
      abort();
    }
#if WASM_RT_NONCONFORMING_MEM64_MASK
    if (is_masked64 && committed_size > WASM_RT_MEM64_VIRTUAL_SIZE) {
      abort();
    }
#endif
    int ret = os_mprotect(addr, committed_size);
    if (ret != 0) {
      os_print_last_error("os_mprotect failed.");
      abort();
    }
    memory->data = (MEMORY_CELL_TYPE)addr;
    return;
  }
#endif

  memory->data = (MEMORY_CELL_TYPE)calloc(byte_length, 1);
  if (byte_length != 0 && !memory->data) {
    abort();
  }
}

// Returns 0 on success
static int MEMORY_API_NAME(expand_data_allocation)(MEMORY_TYPE* memory,
                                                   uint64_t old_size,
                                                   uint64_t new_size,
                                                   uint64_t delta_size) {
#if WASM_RT_USE_MMAP
  const bool is_masked64 = MEMORY_API_NAME(wasm_rt_memory_is_masked64)(memory);
  if (!memory->is64 || is_masked64) {
    const uint64_t old_commit_end = round_up_to_os_page_size(old_size);
    const uint64_t commit_end = round_up_to_os_page_size(new_size);
    // Safety check that all values make sense.
    if ((old_size != 0 && old_commit_end == 0) ||
        (new_size != 0 && commit_end == 0) || commit_end < old_commit_end) {
      return -1;
    }
#if WASM_RT_NONCONFORMING_MEM64_MASK
    if (is_masked64 && (new_size > WASM_RT_MEM64_VIRTUAL_SIZE ||
                        commit_end > WASM_RT_MEM64_VIRTUAL_SIZE)) {
      return -1;
    }
#endif
    // Expanded allocation sits on the same page. No change needed.
    if (commit_end == old_commit_end) {
      return 0;
    }
    return os_mprotect((void*)(memory->data + old_commit_end),
                       commit_end - old_commit_end);
  }
#endif

  uint8_t* new_data = realloc((void*)memory->data, new_size);
  if (new_data == NULL) {
    return -1;
  }
  memset((void*)(new_data + old_size), 0, delta_size);

  memory->data = (MEMORY_CELL_TYPE)new_data;
  return 0;
}

static uint64_t MEMORY_API_NAME(grow_memory_impl)(MEMORY_TYPE* memory,
                                                  uint64_t delta) {
  uint64_t old_pages = memory->pages;
  uint64_t new_pages = memory->pages + delta;
  if (delta == 0) {
    return old_pages;
  }
  if (new_pages < old_pages || new_pages > memory->max_pages) {
    return (uint64_t)-1;
  }

  uint64_t old_size, new_size, delta_size;
  if (u64_mult_overflow(old_pages, memory->page_size, &old_size) ||
      u64_mult_overflow(new_pages, memory->page_size, &new_size) ||
      u64_mult_overflow(delta, memory->page_size, &delta_size) ||
      !u64_fits_size_t(new_size)) {
    return (uint64_t)-1;
  }

  int err = MEMORY_API_NAME(expand_data_allocation)(memory, old_size, new_size,
                                                    delta_size);
  if (err != 0) {
    return (uint64_t)-1;
  }

  memory->pages = new_pages;
  memory->size = new_size;
  return old_pages;
}

uint64_t MEMORY_API_NAME(wasm_rt_grow_memory)(MEMORY_TYPE* memory,
                                              uint64_t delta) {
  MEMORY_LOCK_AQUIRE(memory->mem_lock);
  uint64_t ret = MEMORY_API_NAME(grow_memory_impl)(memory, delta);
  MEMORY_LOCK_RELEASE(memory->mem_lock);
#ifdef WASM_RT_GROW_FAILED_HANDLER
  if (ret == (uint64_t)-1) {
    WASM_RT_GROW_FAILED_HANDLER();
  }
#endif
  return ret;
}

void MEMORY_API_NAME(wasm_rt_free_memory)(MEMORY_TYPE* memory) {
#if WASM_RT_USE_MMAP
  if (!memory->is64) {
    const uint64_t mmap_size =
        get_mmap_size_for_memory32(memory->max_pages, memory->page_size);
    os_munmap((void*)memory->data, mmap_size);  // ignore error
    return;
  }
#if WASM_RT_NONCONFORMING_MEM64_MASK
  if (MEMORY_API_NAME(wasm_rt_memory_is_masked64)(memory)) {
    const uint64_t mmap_size = get_mmap_size_for_memory64();
    os_munmap((void*)memory->data, mmap_size);  // ignore error
    return;
  }
#endif
#endif
  free((void*)memory->data);
}

#undef MEMORY_LOCK_RELEASE
#undef MEMORY_LOCK_AQUIRE
#undef MEMORY_LOCK_VAR_INIT
#undef MEMORY_CELL_TYPE
#undef MEMORY_API_NAME
#undef MEMORY_TYPE

#endif

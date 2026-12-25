// The slice of libc that smtc and libc++ need, for a wasm module with no operating system.
#define __NO_CTYPE  // declarations only, no inline definitions
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

extern "C" {

// Declared here because glibc's <string.h> defines some of these inline.
void* memset(void*, int, size_t) noexcept;

extern unsigned char __heap_base;
int errno_value;
int* __errno_location() noexcept { return &errno_value; }

// Blocks are powers of two, with a 16-byte header holding the size class. Freed blocks go on a list per class.
static void* free_list[32];
static uintptr_t heap = 0;

void* malloc(size_t n) noexcept {
  if (n > (1u << 30)) return nullptr;
  int k = 5;
  while ((size_t{1} << k) < n + 16) ++k;
  if (void* p = free_list[k]) {
    free_list[k] = *static_cast<void**>(p);
    return p;
  }
  if (!heap) heap = (reinterpret_cast<uintptr_t>(&__heap_base) + 15) & ~uintptr_t{15};
  const uintptr_t block = heap, end = heap + (uintptr_t{1} << k);
  const uintptr_t have = __builtin_wasm_memory_size(0) * 65536;
  if (end > have) {
    // Grow by at least 1 MiB at a time.
    const size_t pages = ((end - have > 1 << 20 ? end - have : 1 << 20) + 65535) / 65536;
    if (__builtin_wasm_memory_grow(0, pages) == SIZE_MAX) return nullptr;
  }
  heap = end;
  *reinterpret_cast<int*>(block) = k;
  return reinterpret_cast<void*>(block + 16);
}

void free(void* p) noexcept {
  if (!p) return;
  const int k = *reinterpret_cast<int*>(static_cast<char*>(p) - 16);
  *static_cast<void**>(p) = free_list[k];
  free_list[k] = p;
}

void* calloc(size_t n, size_t size) noexcept {
  size_t bytes;
  if (__builtin_mul_overflow(n, size, &bytes)) return nullptr;
  void* p = malloc(bytes);
  return p ? memset(p, 0, bytes) : nullptr;
}

int posix_memalign(void** out, size_t align, size_t n) noexcept {
  if (align > 16) return EINVAL;
  *out = malloc(n);
  return *out ? 0 : ENOMEM;
}

void* aligned_alloc(size_t align, size_t n) noexcept { return align > 16 ? nullptr : malloc(n); }

void abort() noexcept { __builtin_trap(); }
void __abort_message(const char*, ...) { abort(); }  // how libc++abi reports a fatal error

int memcmp(const void* a, const void* b, size_t n) noexcept {
  const auto *x = static_cast<const unsigned char*>(a), *y = static_cast<const unsigned char*>(b);
  for (; n; --n, ++x, ++y)
    if (*x != *y) return *x - *y;
  return 0;
}

size_t strlen(const char* s) noexcept {
  size_t n = 0;
  while (s[n]) ++n;
  return n;
}

int strcmp(const char* a, const char* b) noexcept {
  while (*a && *a == *b) ++a, ++b;
  return static_cast<unsigned char>(*a) - static_cast<unsigned char>(*b);
}

// glibc's <ctype.h> reads this table: one word of class bits per character, from -128 to 255.
const unsigned short** __ctype_b_loc() noexcept {
  static unsigned short bits[384];
  static const unsigned short* table = nullptr;
  if (!table) {
    for (int c = 0; c < 128; ++c) {
      unsigned short b = 0;
      if (c >= '0' && c <= '9') b |= _ISdigit | _ISalnum;
      if ((c | 32) >= 'a' && (c | 32) <= 'z') b |= _ISalpha | _ISalnum;
      if (c == ' ' || (c >= '\t' && c <= '\r')) b |= _ISspace;
      bits[128 + c] = b;
    }
    table = bits + 128;
  }
  return &table;
}

int isspace(int c) noexcept { return (*__ctype_b_loc())[c] & _ISspace; }
int isdigit(int c) noexcept { return (*__ctype_b_loc())[c] & _ISdigit; }
int isalnum(int c) noexcept { return (*__ctype_b_loc())[c] & _ISalnum; }

// Digits in bases 2 to 16, saturating at limit. smtc never passes a sign or a prefix.
static unsigned long long number(const char* s, char** end, int base, unsigned long long limit) {
  unsigned long long v = 0;
  const char* p = s;
  for (;; ++p) {
    const int c = *p | 32;
    const int d = *p >= '0' && *p <= '9' ? *p - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;
    if (d >= base) break;
    if (v > (limit - d) / base) {
      errno = ERANGE;
      v = limit;
    } else {
      v = v * base + d;
    }
  }
  if (end) *end = const_cast<char*>(p);
  return v;
}

long strtol(const char* s, char** end, int base) noexcept { return number(s, end, base, LONG_MAX); }
unsigned long long strtoull(const char* s, char** end, int base) noexcept {
  return number(s, end, base, ULLONG_MAX);
}

const void* memchr(const void* s, int c, size_t n) noexcept {
  for (auto* p = static_cast<const unsigned char*>(s); n; --n, ++p)
    if (*p == static_cast<unsigned char>(c)) return p;
  return nullptr;
}

const char* strchr(const char* s, int c) noexcept {
  for (;; ++s) {
    if (*s == static_cast<char>(c)) return s;
    if (!*s) return nullptr;
  }
}

}  // extern "C"

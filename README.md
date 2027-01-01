# vec.h

A single-header, type-safe dynamic array library for C, implemented via macro-based code generation.

Copy `vec.h` into your project, instantiate the vector for the types you need with `DEFINE_VEC(TYPE, NAME)`, and use it without external dependencies or a separate build step.

```c
#include "vec.h"

DEFINE_VEC(int, vec_int)

int main(void) {
    vec_int v = {0};

    vec_int_push(&v, 10);
    vec_int_push(&v, 20);
    vec_int_push(&v, 30);

    int *first = vec_int_first(&v);   /* 10 */
    int *last  = vec_int_last(&v);    /* 30 */

    vec_int_pop(&v, 1);               /* remove 20, shift 30 left */
    vec_int_free(&v);
    return 0;
}
```

---

## Contents

- [Features](#features)
- [Installation](#installation)
- [Quick start](#quick-start)
- [API reference](#api-reference)
- [Memory and ownership](#memory-and-ownership)
- [Pointer invalidation and growth](#pointer-invalidation-and-growth)
- [Error handling](#error-handling)
- [Design notes](#design-notes)
- [Limitations](#limitations)
- [License](#license)

---

## Features

- **Single header.** Self-contained C11 header with no external dependencies.
- **Compile-time type safety.** Generates distinct structs and inline functions per type (`vec_int`, `vec_double`, etc.) without `void *` casts at call sites.
- **Zero-initialization as empty state.** `NAME v = {0};` is a valid empty vector; no `_init` function required.
- **Lazy allocation.** Memory is allocated on the first `push` and grows automatically by doubling.
- **Bounds-checked access.** Indexed operations (`get`, `set`, `pop`) validate against `length`.
- **Order-preserving removal.** `_pop(v, i)` shifts trailing elements left via `memmove`; `_pop_last(v)` removes the final element in O(1).
- **No hidden allocations per element.** A vector is one contiguous `realloc`-backed buffer of `TYPE`.

---

## Installation

Copy `vec.h` into your project and include it:

```c
#include "vec.h"
```

### Instantiation

`DEFINE_VEC(TYPE, NAME)` declares a struct typedef and a set of `static inline` functions. Instantiate it at file scope, once per `(TYPE, NAME)` pair per translation unit:

```c
DEFINE_VEC(int,         vec_int)
DEFINE_VEC(double,      vec_double)
DEFINE_VEC(point_t,     vec_point)
DEFINE_VEC(const char *, vec_str)
```

- Do not instantiate the same `NAME` twice in the same translation unit.
- If multiple `.c` files need the same vector type, instantiate it in one `.c` file or put the `DEFINE_VEC` call in a shared header (with an include guard).

### Configuration

`START_CAP` sets the initial capacity allocated on the first `push` (default `64`). Override it before `#include "vec.h"` if needed:

```c
#define START_CAP 16
#include "vec.h"
```

### Compilation

```sh
cc -std=c11 -Wall -Wextra main.c -o main
```

---

## Quick start

### Append and iterate

```c
DEFINE_VEC(int, vec_int)

vec_int v = {0};
for (int i = 0; i < 100; i++) {
    if (!vec_int_push(&v, i * 2)) {
        /* allocation failed */
        break;
    }
}

for (size_t i = 0; i < v.length; i++) {
    printf("%d\n", *vec_int_get(&v, i));
}

vec_int_free(&v);
```

### Remove elements

```c
vec_int v = {0};
vec_int_push(&v, 10);   /* [10] */
vec_int_push(&v, 20);   /* [10, 20] */
vec_int_push(&v, 30);   /* [10, 20, 30] */

vec_int_pop(&v, 1);     /* [10, 30]       — O(n), preserves order */
vec_int_pop_last(&v);   /* [10]           — O(1) */
vec_int_clear(&v);      /* []             — keeps capacity allocated */
vec_int_free(&v);       /* releases buffer, resets struct to zero */
```

### Struct elements

```c
typedef struct { int x, y; } point_t;
DEFINE_VEC(point_t, vec_point)

vec_point v = {0};
vec_point_push(&v, (point_t){1, 2});
vec_point_push(&v, (point_t){3, 4});

point_t *p = vec_point_first(&v);
printf("(%d, %d)\n", p->x, p->y);
vec_point_free(&v);
```

---

## API reference

For each `DEFINE_VEC(TYPE, NAME)` instantiation, the following definitions are generated.

### Struct

```c
typedef struct {
    TYPE   *data;
    size_t  length;
    size_t  capacity;
} NAME;
```

- `data`: pointer to the allocated buffer (`NULL` when empty and never grown).
- `length`: number of active elements.
- `capacity`: number of allocated element slots.
- Valid empty state: `NAME v = {0};`.

### Functions

| Function | Description |
|---|---|
| `bool NAME_push(NAME *v, TYPE value)` | Appends `value` to the end. Grows the buffer if `length == capacity`. Returns `false` on allocation failure or capacity overflow. |
| `bool NAME_pop(NAME *v, size_t i)` | Removes the element at index `i` and shifts subsequent elements left via `memmove`. O(n). Returns `false` if `i >= v->length`. |
| `bool NAME_pop_last(NAME *v)` | Removes the last element by decrementing `length`. O(1). Returns `false` if `v->length == 0`. |
| `TYPE *NAME_get(NAME *v, size_t i)` | Returns a pointer to the element at index `i`, or `NULL` if `i >= v->length`. |
| `bool NAME_set(NAME *v, size_t i, TYPE value)` | Overwrites the element at index `i` with `value`. Does not change `length`. Returns `false` if `i >= v->length`. |
| `bool NAME_free(NAME *v)` | Frees `v->data`, sets `v->data = NULL`, and resets `length` and `capacity` to `0`. Returns `false` if `v->data` was already `NULL`. |
| `bool NAME_clear(NAME *v)` | Sets `v->length = 0` while keeping the allocated buffer and `capacity`. Returns `false` if `v->length` was already `0`. |
| `bool NAME_is_empty(NAME *v)` | Returns `true` if `v->length == 0`. |
| `TYPE *NAME_first(NAME *v)` | Returns a pointer to `data[0]`, or `NULL` if empty. |
| `TYPE *NAME_last(NAME *v)` | Returns a pointer to `data[length - 1]`, or `NULL` if empty. |

---

## Memory and ownership

### Buffer ownership

The vector owns its internal `TYPE *data` buffer. `push` grows it with `realloc`; `free` releases it.

### Element ownership

The vector copies raw `TYPE` values into its buffer. It does **not** automatically free or destroy elements:

- For value types (`int`, `double`, `struct point_t`), nothing extra is required.
- For pointer elements (`char *`, heap-allocated structs), the caller owns the pointee memory. `clear`, `pop`, `pop_last`, and `free` drop the slot without calling `free()` on the stored pointer. The caller must retrieve and free elements before removing them if the vector owns them.

```c
char *s = *vec_str_get(&v, i);
free(s);
vec_str_pop(&v, i);
```

---

## Pointer invalidation and growth

- `push` doubles capacity when `v->length == v->capacity`: `capacity ? capacity * 2 : START_CAP`.
- Any `push` that triggers reallocation invalidates all `TYPE *` pointers previously returned by `get`, `first`, or `last` (the old buffer is freed).
- Pointers remain valid across `set`, `pop` (no reallocation occurs), and `clear`.

```c
int *p = vec_int_get(&v, 0);
vec_int_push(&v, 99);   /* p may now be dangling */
```

Do not retain element pointers across `push`.

---

## Error handling

All fallible functions return `bool` (`true` on success, `false` on failure) or `TYPE *` (`NULL` on failure/out-of-range):

- Out-of-range index in `get`, `set`, `pop` → `false` / `NULL`.
- `pop_last` or `first` / `last` on an empty vector → `false` / `NULL`.
- Allocation failure or `size_t` multiplication overflow in `push` → `false`, leaving the existing vector unchanged.
- `free` on an already-freed or never-allocated vector → `false` (safe no-op).
- `clear` on an already-empty vector → `false` (safe no-op).

The library does not log to `stderr` and does not call `abort()`. Failure is entirely caller-handled through return values.

---

## Design notes

### Why `DEFINE_VEC(TYPE, NAME)` instead of `void *` or `_Generic`

In C, a `void *` container works, but every call site must cast (`*(int *)vec_get(v, i)`) and passing the wrong type compiles silently.

`DEFINE_VEC` uses the preprocessor to generate concrete structs and `static inline` functions for each type. Each instantiation (`vec_int`, `vec_double`) is a distinct C type with functions whose signatures include `TYPE`. The compiler enforces type safety at every call without runtime dispatch or casts.

`_Generic` only selects among existing function names; it does not generate code. The token-pasting macro (`NAME##_push`) generates both the type and its functions in one step.

### Why zero-init (`{0}`) instead of `_init`

Every field of the struct is valid when zeroed:

- `data == NULL`
- `length == 0`
- `capacity == 0`

`push` handles `capacity == 0` via `capacity ? capacity * 2 : START_CAP`, and `realloc(NULL, size)` behaves like `malloc(size)`. No explicit constructor is necessary, and there is no "forgot to call init" failure mode.

### Why `pop` takes an index and `pop_last` exists separately

- `pop(v, i)` removes an arbitrary index and shifts the tail left (`memmove`), matching contiguous array semantics.
- `pop_last(v)` simply decrements `length` without moving memory.
- Neither returns the removed value because `TYPE` has no universal invalid sentinel (unlike pointer types with `NULL`). To read a value before removal, call `get` (or `last`) first.

### Why `get` / `first` / `last` return `TYPE *`

Returning `TYPE` by value would require a sentinel value for failure, which does not exist for arbitrary `TYPE` (for example, `0` is a valid `int` and a struct cannot be cast to `NULL`). Returning a pointer allows `NULL` to represent out-of-range/empty cleanly for any `TYPE`, and avoids copying large elements.

---

## Limitations

- **No `reserve` / `resize`.** Capacity grows only implicitly through `push`. Pre-sizing before a known number of appends is not supported yet.
- **No `insert` or unordered `swap_remove`.** Only removal at an index (with shift) and from the end are provided.
- **No shrinking on removal.** `clear` and `pop` retain `capacity`; only `free` releases the buffer.
- **No element destructors.** Owned pointer elements must be freed by the caller before removal.
- **Not thread-safe.** Concurrent access to the same vector requires external synchronization.
- **Single-file instantiation constraint.** `DEFINE_VEC` emits `static inline` definitions and a `typedef`; instantiating the same `NAME` twice in one translation unit is a redefinition error.

---

## License

MIT

# Common C Programming Mistakes — Sample Collection

A set of self-contained C programs, each demonstrating a single common programming mistake that leads to security vulnerabilities, crashes, or hangs. Every sample includes:

- A **buggy version** showing the exact mistake
- A **fixed version** showing the correct approach
- Detailed comments explaining what goes wrong and why

---

## Samples

### Memory Safety

| # | File | Bug | Description |
|---|------|-----|-------------|
| 01 | [01_stack_buffer_overflow.c](01_stack_buffer_overflow.c) | **Stack Buffer Overflow** | `strcpy()` with no bounds check overwrites the stack. Fix: use `strncpy()` or `snprintf()` with a size limit. |
| 02 | [02_heap_buffer_overflow.c](02_heap_buffer_overflow.c) | **Heap Buffer Overflow** | `malloc(strlen(s))` is off-by-one — forgets `+1` for the null terminator. Fix: `malloc(strlen(s) + 1)` or `strdup()`. |
| 06 | [06_use_after_free.c](06_use_after_free.c) | **Use-After-Free** | Dereferencing a pointer after `free()` reads garbage or corrupts the heap. Fix: set pointer to `NULL` after `free()`. |
| 07 | [07_double_free.c](07_double_free.c) | **Double Free** | Calling `free()` twice on the same pointer corrupts heap metadata. Fix: set pointer to `NULL` after `free()`; `free(NULL)` is a safe no-op. |
| 09 | [09_integer_overflow.c](09_integer_overflow.c) | **Integer Overflow → Buffer Overflow** | `count * sizeof(int)` wraps around to a small value, causing a tiny `malloc` followed by a massive write. Fix: check for overflow before multiplying, or use `calloc()`. |

### Concurrency — POSIX (Linux / macOS)

| # | File | Bug | Description |
|---|------|-----|-------------|
| 03 | [03_deadlock.c](03_deadlock.c) | **Deadlock** | Two threads lock two mutexes in opposite order. Fix: always acquire locks in a consistent global order. |
| 04 | [04_leaked_critical_section.c](04_leaked_critical_section.c) | **Leaked Critical Section** | `pthread_mutex_lock()` is called but the error path returns without `pthread_mutex_unlock()`. Fix: use a `goto cleanup` pattern to guarantee unlock. |
| 05 | [05_orphaned_critical_section.c](05_orphaned_critical_section.c) | **Orphaned Critical Section** | A thread is cancelled via `pthread_cancel()` while holding a mutex, leaving it permanently locked. Fix: register a cleanup handler with `pthread_cleanup_push()`. |
| 10 | [10_race_condition.c](10_race_condition.c) | **Race Condition** | Unsynchronized `counter++` from multiple threads loses updates. Fix: protect with a mutex or use atomic operations. |

### Concurrency — Win32 (Windows)

These are Windows-native equivalents of samples 03–05, using `CRITICAL_SECTION` / `EnterCriticalSection` / `LeaveCriticalSection` instead of POSIX mutexes.

| # | File | Bug | Description |
|---|------|-----|-------------|
| 03w | [03w_deadlock_win32.c](03w_deadlock_win32.c) | **Deadlock (Win32)** | Two threads enter two `CRITICAL_SECTION`s in opposite order. Fix: consistent lock ordering. |
| 04w | [04w_leaked_critical_section_win32.c](04w_leaked_critical_section_win32.c) | **Leaked Critical Section (Win32)** | `EnterCriticalSection()` without `LeaveCriticalSection()` on an error path. Fix: `goto cleanup` or `__try/__finally`. |
| 05w | [05w_orphaned_critical_section_win32.c](05w_orphaned_critical_section_win32.c) | **Orphaned Critical Section (Win32)** | `TerminateThread()` kills a thread while it holds a `CRITICAL_SECTION`. Fix: use cooperative cancellation with a flag instead. |

### Input Validation

| # | File | Bug | Description |
|---|------|-----|-------------|
| 08 | [08_format_string.c](08_format_string.c) | **Format String Vulnerability** | `printf(user_input)` lets attackers embed `%x`, `%n` to read/write memory. Fix: always use `printf("%s", user_input)`. |

---

## Building

### Linux / macOS

```bash
chmod +x compile.sh
./compile.sh            # build all → bin/
./compile.sh clean      # remove bin/
```

### Windows (MinGW / MSYS2 / TDM-GCC)

```cmd
compile.cmd             REM build all → bin\
compile.cmd clean       REM remove bin\
```

### Single file (manual)

```bash
# Non-threaded sample
gcc -Wall -Wextra -g -o sample 01_stack_buffer_overflow.c

# Threaded sample (POSIX)
gcc -Wall -Wextra -g -pthread -o sample 03_deadlock.c

# With AddressSanitizer (detects memory bugs at runtime)
gcc -Wall -Wextra -g -fsanitize=address -o sample 06_use_after_free.c
```

---

## Safety Notes

- Samples marked **"will hang"** (deadlock, leaked/orphaned CS) require `Ctrl+C` to exit.
- The dangerous buggy code paths are **commented out by default** in samples that would crash or hang. Uncomment the buggy section in `main()` to observe the failure.
- Use `-fsanitize=address` (AddressSanitizer) with samples 01, 02, 06, 07, and 09 to see the runtime detection in action.

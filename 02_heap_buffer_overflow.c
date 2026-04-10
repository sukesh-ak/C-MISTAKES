/*
 * 02_heap_buffer_overflow.c
 *
 * MISTAKE: Writing past the end of a heap-allocated buffer.
 *
 * A buffer is malloc'd for exactly strlen(src) bytes — forgetting the
 * null terminator. strcpy then writes one byte beyond the allocation,
 * corrupting the heap metadata or adjacent allocations.
 *
 * WHAT GOES WRONG:
 *   - malloc(strlen(src)) is off-by-one: needs strlen(src) + 1.
 *   - Heap metadata corruption can cause crashes on a later free(),
 *     or can be exploited for arbitrary code execution.
 *
 * FIX: Always allocate strlen(src) + 1, or use strdup() which does
 *      this automatically.
 *
 * Compile: gcc -o 02_heap_overflow 02_heap_buffer_overflow.c
 * Run:     ./02_heap_overflow
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *duplicate_string_buggy(const char *src)
{
    /* BUG: forgot +1 for the null terminator */
    char *dst = malloc(strlen(src));
    if (!dst) {
        perror("malloc");
        return NULL;
    }

    /* writes strlen(src)+1 bytes into a strlen(src)-byte buffer */
    strcpy(dst, src);
    return dst;
}

/* --- How to fix it --- */
char *duplicate_string_safe(const char *src)
{
    /* FIX: allocate space for the null terminator */
    char *dst = malloc(strlen(src) + 1);
    if (!dst) {
        perror("malloc");
        return NULL;
    }

    strcpy(dst, src);
    return dst;

    /* Even simpler: return strdup(src); */
}

int main(void)
{
    const char *original = "Hello, heap overflow!";

    printf("=== BUGGY version (heap buffer overflow) ===\n");
    char *buggy_copy = duplicate_string_buggy(original);
    if (buggy_copy) {
        printf("Copy: %s\n", buggy_copy);
        free(buggy_copy);
    }

    printf("\n=== FIXED version ===\n");
    char *safe_copy = duplicate_string_safe(original);
    if (safe_copy) {
        printf("Copy: %s\n", safe_copy);
        free(safe_copy);
    }

    return 0;
}

/*
 * 09_integer_overflow.c
 *
 * MISTAKE: An arithmetic overflow in a size calculation causes a
 *          tiny buffer to be allocated, followed by a massive copy.
 *
 * When count * element_size overflows a 32-bit unsigned integer, the
 * result wraps around to a small value. malloc() allocates a tiny
 * buffer, and the subsequent loop writes far beyond it.
 *
 * WHAT GOES WRONG:
 *   - count * sizeof(int) overflows: e.g., 0x40000001 * 4 = 4 (wraps).
 *   - malloc(4) succeeds — a 4-byte buffer.
 *   - The loop writes count (over a billion) integers → massive heap
 *     overflow, crash, or exploitable corruption.
 *
 * FIX: Check for overflow before multiplying, or use calloc() which
 *      performs an internal overflow check and returns NULL on failure.
 *
 * Compile: gcc -o 09_int_overflow 09_integer_overflow.c
 * Run:     ./09_int_overflow
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

/* BUGGY: no overflow check on size calculation */
int *allocate_array_buggy(uint32_t count)
{
    /* BUG: if count is large, count * sizeof(int) wraps around */
    uint32_t size = count * sizeof(int);
    printf("  Requested %u elements, computed size = %u bytes\n", count, size);

    int *array = malloc(size);
    if (!array) {
        perror("  malloc");
        return NULL;
    }

    /* Fill the array — writes 'count' elements into a possibly tiny buffer */
    for (uint32_t i = 0; i < count; i++) {
        array[i] = (int)i;  /* BUG: heap overflow if size wrapped */
    }

    return array;
}

/* FIXED: check for overflow before allocating */
int *allocate_array_safe(uint32_t count)
{
    /* FIX: check if multiplication would overflow */
    if (count > 0 && count > SIZE_MAX / sizeof(int)) {
        fprintf(stderr, "  Overflow detected! %u * %zu would wrap.\n",
                count, sizeof(int));
        return NULL;
    }

    size_t size = (size_t)count * sizeof(int);
    printf("  Requested %u elements, computed size = %zu bytes\n", count, size);

    /* Alternative FIX: use calloc() which checks internally */
    int *array = calloc(count, sizeof(int));
    if (!array) {
        perror("  calloc");
        return NULL;
    }

    for (uint32_t i = 0; i < count; i++) {
        array[i] = (int)i;
    }

    return array;
}

int main(void)
{
    /* This count causes overflow: 0x40000001 * 4 = 0x100000004,
       but truncated to 32 bits = 0x4 = just 4 bytes! */
    uint32_t malicious_count = 0x40000001;

    printf("=== Demonstrating integer overflow in size calculation ===\n\n");

    printf("Normal case (10 elements):\n");
    int *safe = allocate_array_safe(10);
    if (safe) {
        printf("  array[0]=%d, array[9]=%d\n", safe[0], safe[9]);
        free(safe);
    }

    printf("\nOverflow case (%u elements):\n", malicious_count);

    /*
     * BUGGY version — don't run this, it will crash or corrupt memory:
     *
     * printf("  [BUGGY]\n");
     * int *buggy = allocate_array_buggy(malicious_count);
     * free(buggy);
     */

    printf("  [SAFE]\n");
    int *result = allocate_array_safe(malicious_count);
    if (!result) {
        printf("  Allocation correctly refused — no overflow!\n");
    }
    free(result);

    return 0;
}

/*
 * 07_double_free.c
 *
 * MISTAKE: Calling free() on the same pointer twice.
 *
 * After the first free(), the allocator marks the memory as available.
 * A second free() on the same address corrupts the allocator's internal
 * data structures (free lists), leading to crashes or exploitable
 * conditions.
 *
 * WHAT GOES WRONG:
 *   - The allocator's free list gets corrupted.
 *   - Future malloc() calls may return overlapping regions.
 *   - Attackers can exploit this to achieve arbitrary write primitives.
 *   - Symptoms: "double free or corruption" abort from glibc.
 *
 * FIX: Set the pointer to NULL after free(). free(NULL) is safe and
 *      does nothing (C standard guarantees this).
 *
 * Compile: gcc -o 07_double_free 07_double_free.c
 *          gcc -o 07_double_free 07_double_free.c -fsanitize=address  (to detect)
 * Run:     ./07_double_free
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* BUGGY: frees the buffer twice */
void demonstrate_double_free(void)
{
    char *buffer = malloc(64);
    if (!buffer) return;

    strcpy(buffer, "Important data");
    printf("Buffer: %s\n", buffer);

    free(buffer);
    printf("First free done.\n");

    /* ... imagine more code here, programmer forgets buffer was freed ... */

    free(buffer);  /* BUG: double free — heap corruption / crash */
    printf("Second free done (you may not see this — likely crashed).\n");
}

/* FIXED: nullify after free; free(NULL) is a no-op */
void demonstrate_safe_free(void)
{
    char *buffer = malloc(64);
    if (!buffer) return;

    strcpy(buffer, "Important data");
    printf("Buffer: %s\n", buffer);

    free(buffer);
    buffer = NULL;  /* FIX: nullify immediately */
    printf("First free done. Pointer set to NULL.\n");

    /* Even if we accidentally call free again, free(NULL) is safe */
    free(buffer);   /* safe — does nothing */
    printf("Second free(NULL) — no crash, no corruption.\n");
}

int main(void)
{
    /*
     * Uncomment to see the crash:
     *
     * printf("=== BUGGY version (double free) ===\n");
     * demonstrate_double_free();
     */

    printf("=== FIXED version ===\n");
    demonstrate_safe_free();

    return 0;
}

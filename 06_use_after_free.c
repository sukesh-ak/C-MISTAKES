/*
 * 06_use_after_free.c
 *
 * MISTAKE: Accessing heap memory after it has been freed.
 *
 * A structure is allocated, freed, and then its fields are read.
 * The freed memory may have been reallocated for something else,
 * leading to corrupted data, crashes, or exploitable vulnerabilities.
 *
 * WHAT GOES WRONG:
 *   - After free(), the pointer is "dangling" — it still holds the
 *     old address, but that memory is no longer yours.
 *   - Reading it may return garbage (or stale data that looks correct).
 *   - Writing to it corrupts whatever now occupies that memory.
 *   - Attackers can exploit this by controlling what gets allocated
 *     into the freed slot.
 *
 * FIX: Set pointers to NULL immediately after free(). Check for NULL
 *      before dereferencing. Use tools like AddressSanitizer (ASan)
 *      to catch these at runtime.
 *
 * Compile: gcc -o 06_use_after_free 06_use_after_free.c
 *          gcc -o 06_use_after_free 06_use_after_free.c -fsanitize=address  (to detect)
 * Run:     ./06_use_after_free
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int   id;
    char  name[32];
    float balance;
} Account;

/* BUGGY: uses the account after freeing it */
void demonstrate_use_after_free(void)
{
    Account *acct = malloc(sizeof(Account));
    if (!acct) return;

    acct->id = 1001;
    strncpy(acct->name, "Alice", sizeof(acct->name) - 1);
    acct->name[sizeof(acct->name) - 1] = '\0';
    acct->balance = 5000.0f;

    printf("Before free: id=%d, name=%s, balance=%.2f\n",
           acct->id, acct->name, acct->balance);

    free(acct);

    /* BUG: acct is now a dangling pointer — reading freed memory */
    printf("After free:  id=%d, name=%s, balance=%.2f\n",
           acct->id, acct->name, acct->balance);

    /* BUG: writing to freed memory — heap corruption */
    acct->balance = 999999.0f;
    printf("After write: balance=%.2f (corrupted heap!)\n", acct->balance);
}

/* FIXED: nullify pointer after free, check before use */
void demonstrate_safe_usage(void)
{
    Account *acct = malloc(sizeof(Account));
    if (!acct) return;

    acct->id = 1001;
    strncpy(acct->name, "Alice", sizeof(acct->name) - 1);
    acct->name[sizeof(acct->name) - 1] = '\0';
    acct->balance = 5000.0f;

    printf("Before free: id=%d, name=%s, balance=%.2f\n",
           acct->id, acct->name, acct->balance);

    free(acct);
    acct = NULL;  /* FIX: immediately nullify the pointer */

    /* FIX: check before use — this safely detects the error */
    if (acct == NULL) {
        printf("After free: pointer is NULL — safe, cannot dereference.\n");
    } else {
        printf("After free: id=%d\n", acct->id);
    }
}

int main(void)
{
    printf("=== BUGGY version (use-after-free) ===\n");
    demonstrate_use_after_free();

    printf("\n=== FIXED version ===\n");
    demonstrate_safe_usage();

    return 0;
}

/*
 * 01_stack_buffer_overflow.c
 *
 * MISTAKE: Writing beyond the bounds of a stack-allocated buffer.
 *
 * The function get_user_input() copies user input into a fixed-size buffer
 * without checking length. An attacker (or careless user) can overwrite
 * the return address on the stack, hijacking control flow.
 *
 * WHAT GOES WRONG:
 *   - strcpy() does not check destination buffer size.
 *   - If argv[1] is longer than 15 characters, it overwrites adjacent
 *     stack memory (saved frame pointer, return address, etc.).
 *   - This is the classic stack-smashing vulnerability.
 *
 * FIX: Use strncpy() or snprintf() with an explicit size limit, and
 *      always null-terminate the result.
 *
 * Compile: gcc -o 01_stack_overflow 01_stack_buffer_overflow.c -fno-stack-protector
 * Run:     ./01_stack_overflow AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
 */

#include <stdio.h>
#include <string.h>

void get_user_input(const char *input)
{
    char buffer[16];  /* only 16 bytes on the stack */

    /* BUG: no bounds check — input can be arbitrarily long */
    strcpy(buffer, input);

    printf("You entered: %s\n", buffer);
}

/* --- How to fix it --- */
void get_user_input_safe(const char *input)
{
    char buffer[16];

    /* FIX: copy at most sizeof(buffer)-1 bytes, always null-terminate */
    strncpy(buffer, input, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    printf("You entered: %s\n", buffer);
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <string>\n", argv[0]);
        return 1;
    }

    printf("=== BUGGY version (stack buffer overflow) ===\n");
    get_user_input(argv[1]);

    printf("\n=== FIXED version ===\n");
    get_user_input_safe(argv[1]);

    return 0;
}

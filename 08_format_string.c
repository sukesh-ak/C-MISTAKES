/*
 * 08_format_string.c
 *
 * MISTAKE: Passing user-controlled input directly as a printf format string.
 *
 * When user input is used as the format string (instead of as an argument),
 * the attacker can embed format specifiers like %x, %s, %n to:
 *   - Read values from the stack (%x, %p)
 *   - Read arbitrary memory (%s with a crafted address)
 *   - Write to arbitrary memory (%n writes the byte count so far)
 *
 * WHAT GOES WRONG:
 *   - printf(user_input) interprets any % sequences in user_input.
 *   - Information disclosure: attacker reads stack/heap contents.
 *   - Arbitrary write: %n writes to memory → code execution.
 *
 * FIX: NEVER use user input as the format string. Always use a literal
 *      format string: printf("%s", user_input).
 *
 * Compile: gcc -o 08_format_string 08_format_string.c
 * Run:     ./08_format_string "%x %x %x %x"
 *          ./08_format_string "Hello"
 */

#include <stdio.h>

/* BUGGY: user input IS the format string */
void print_message_buggy(const char *user_input)
{
    printf(user_input);  /* BUG: format string vulnerability */
    printf("\n");
}

/* FIXED: user input is an ARGUMENT, not the format string */
void print_message_safe(const char *user_input)
{
    printf("%s", user_input);  /* FIX: %s treats input as plain text */
    printf("\n");
}

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <message>\n", argv[0]);
        fprintf(stderr, "Try:   %s '%%x %%x %%x %%x'  (to see stack leak)\n", argv[0]);
        return 1;
    }

    printf("=== BUGGY version (format string vulnerability) ===\n");
    printf("Input: %s\n", argv[1]);
    printf("Output: ");
    print_message_buggy(argv[1]);

    printf("\n=== FIXED version ===\n");
    printf("Input: %s\n", argv[1]);
    printf("Output: ");
    print_message_safe(argv[1]);

    return 0;
}

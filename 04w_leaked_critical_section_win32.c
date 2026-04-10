/*
 * 04w_leaked_critical_section_win32.c
 *
 * MISTAKE: A CRITICAL_SECTION is entered but never left on an error path,
 *          causing every subsequent thread to block forever.
 *
 * This is the Windows (Win32) version using CRITICAL_SECTION — the
 * native Windows equivalent of a mutex. The POSIX version is in
 * 04_leaked_critical_section.c.
 *
 * The function process_data() calls EnterCriticalSection(), then returns
 * early on an error WITHOUT calling LeaveCriticalSection(). The lock is
 * "leaked". All other threads that call EnterCriticalSection() will hang.
 *
 * WHAT GOES WRONG:
 *   - After the error path is taken, the CRITICAL_SECTION is permanently held.
 *   - All subsequent calls block on EnterCriticalSection().
 *   - The program appears to freeze (similar symptoms to a deadlock).
 *
 * FIX: Use a single exit point ("goto cleanup") or use __try/__finally
 *      (MSVC) to guarantee LeaveCriticalSection() is always called.
 *      In C++, use RAII (std::lock_guard with a thin wrapper).
 *
 * Compile (MSVC):  cl /W4 04w_leaked_critical_section_win32.c
 * Compile (MinGW): gcc -Wall -o 04w_leaked_cs 04w_leaked_critical_section_win32.c
 * Run:             04w_leaked_cs.exe
 */

#ifdef _WIN32

#include <stdio.h>
#include <windows.h>

CRITICAL_SECTION g_cs;
int shared_counter = 0;

int validate_input(int value)
{
    return (value >= 0) ? 0 : -1;
}

/* BUGGY: leaks the critical section on error */
int process_data_buggy(int value)
{
    EnterCriticalSection(&g_cs);

    if (validate_input(value) != 0) {
        fprintf(stderr, "  [BUG] Invalid input %d — returning early\n", value);
        return -1;  /* BUG: LeaveCriticalSection() never called! */
    }

    shared_counter += value;
    printf("  Counter is now: %d\n", shared_counter);

    LeaveCriticalSection(&g_cs);
    return 0;
}

/* FIXED: uses goto-cleanup pattern to guarantee LeaveCriticalSection */
int process_data_safe(int value)
{
    int result = 0;

    EnterCriticalSection(&g_cs);

    if (validate_input(value) != 0) {
        fprintf(stderr, "  [SAFE] Invalid input %d — cleaning up properly\n", value);
        result = -1;
        goto cleanup;  /* FIX: always reach LeaveCriticalSection */
    }

    shared_counter += value;
    printf("  Counter is now: %d\n", shared_counter);

cleanup:
    LeaveCriticalSection(&g_cs);
    return result;
}

DWORD WINAPI worker_buggy(LPVOID arg)
{
    int *values = (int *)arg;
    for (int i = 0; i < 3; i++) {
        printf("[Buggy Worker] Processing %d\n", values[i]);
        process_data_buggy(values[i]);
    }
    return 0;
}

DWORD WINAPI worker_safe(LPVOID arg)
{
    int *values = (int *)arg;
    for (int i = 0; i < 3; i++) {
        printf("[Safe Worker] Processing %d\n", values[i]);
        process_data_safe(values[i]);
    }
    return 0;
}

int main(void)
{
    HANDLE t1, t2;
    int data1[] = {10, -5, 20};
    int data2[] = {30,  7, 15};

    InitializeCriticalSection(&g_cs);

    /*
     * === BUGGY version ===
     * Thread 1 hits the error on -5 and leaks the critical section.
     * Thread 2 blocks forever on EnterCriticalSection().
     *
     * Uncomment to see the hang (Ctrl+C to exit):
     *
     * printf("=== BUGGY version (will hang) ===\n");
     * t1 = CreateThread(NULL, 0, worker_buggy, data1, 0, NULL);
     * t2 = CreateThread(NULL, 0, worker_buggy, data2, 0, NULL);
     * WaitForSingleObject(t1, INFINITE);
     * WaitForSingleObject(t2, INFINITE);
     * CloseHandle(t1);
     * CloseHandle(t2);
     */

    printf("=== FIXED version (handles error without leaking CS) ===\n");
    shared_counter = 0;
    t1 = CreateThread(NULL, 0, worker_safe, data1, 0, NULL);
    t2 = CreateThread(NULL, 0, worker_safe, data2, 0, NULL);
    WaitForSingleObject(t1, INFINITE);
    WaitForSingleObject(t2, INFINITE);
    CloseHandle(t1);
    CloseHandle(t2);

    printf("Final counter: %d\n", shared_counter);

    DeleteCriticalSection(&g_cs);
    return 0;
}

#else
#include <stdio.h>
int main(void)
{
    printf("This sample uses Win32 CRITICAL_SECTION and only compiles on Windows.\n");
    printf("See 04_leaked_critical_section.c for the POSIX (Linux/macOS) version.\n");
    return 0;
}
#endif

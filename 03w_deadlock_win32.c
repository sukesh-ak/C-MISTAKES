/*
 * 03w_deadlock_win32.c
 *
 * MISTAKE: Two threads enter two CRITICAL_SECTIONs in opposite order → deadlock.
 *
 * This is the Windows (Win32) version using CRITICAL_SECTION. The POSIX
 * version is in 03_deadlock.c.
 *
 * Thread A enters CS_1 then tries to enter CS_2.
 * Thread B enters CS_2 then tries to enter CS_1.
 * If A holds CS_1 while B holds CS_2, neither can proceed — deadlock.
 *
 * WHAT GOES WRONG:
 *   - The program hangs forever; no thread makes progress.
 *   - This is the textbook "lock-ordering" violation.
 *
 * FIX: Always acquire critical sections in a consistent, globally
 *      agreed order (e.g., always enter CS_1 before CS_2).
 *
 * Compile (MSVC):  cl /W4 03w_deadlock_win32.c
 * Compile (MinGW): gcc -Wall -o 03w_deadlock 03w_deadlock_win32.c
 * Run:             03w_deadlock.exe   (will hang — Ctrl+C to exit)
 */

#ifdef _WIN32

#include <stdio.h>
#include <windows.h>

CRITICAL_SECTION cs_1;
CRITICAL_SECTION cs_2;

/* Thread A: enters CS_1, then CS_2 */
DWORD WINAPI thread_a(LPVOID arg)
{
    (void)arg;

    printf("[Thread A] Entering CS_1...\n");
    EnterCriticalSection(&cs_1);
    printf("[Thread A] Acquired CS_1. Sleeping to force interleaving...\n");

    Sleep(100);

    printf("[Thread A] Entering CS_2...\n");
    EnterCriticalSection(&cs_2);            /* BUG: deadlock here */
    printf("[Thread A] Acquired CS_2.\n");

    LeaveCriticalSection(&cs_2);
    LeaveCriticalSection(&cs_1);
    return 0;
}

/* Thread B: enters CS_2, then CS_1 — OPPOSITE order */
DWORD WINAPI thread_b_buggy(LPVOID arg)
{
    (void)arg;

    printf("[Thread B] Entering CS_2...\n");
    EnterCriticalSection(&cs_2);
    printf("[Thread B] Acquired CS_2. Sleeping to force interleaving...\n");

    Sleep(100);

    printf("[Thread B] Entering CS_1...\n");
    EnterCriticalSection(&cs_1);            /* BUG: deadlock here */
    printf("[Thread B] Acquired CS_1.\n");

    LeaveCriticalSection(&cs_1);
    LeaveCriticalSection(&cs_2);
    return 0;
}

/* FIXED: Thread B enters in the SAME order as Thread A */
DWORD WINAPI thread_b_safe(LPVOID arg)
{
    (void)arg;

    printf("[Thread B SAFE] Entering CS_1 first (correct order)...\n");
    EnterCriticalSection(&cs_1);
    printf("[Thread B SAFE] Entering CS_2...\n");
    EnterCriticalSection(&cs_2);
    printf("[Thread B SAFE] Acquired both — no deadlock!\n");

    LeaveCriticalSection(&cs_2);
    LeaveCriticalSection(&cs_1);
    return 0;
}

int main(void)
{
    HANDLE ta, tb;

    InitializeCriticalSection(&cs_1);
    InitializeCriticalSection(&cs_2);

    printf("=== BUGGY version (will deadlock — Ctrl+C to exit) ===\n");
    ta = CreateThread(NULL, 0, thread_a,       NULL, 0, NULL);
    tb = CreateThread(NULL, 0, thread_b_buggy, NULL, 0, NULL);

    WaitForSingleObject(ta, INFINITE);
    WaitForSingleObject(tb, INFINITE);

    CloseHandle(ta);
    CloseHandle(tb);

    /* Never reached due to deadlock */
    printf("Both threads finished (you won't see this).\n");

    /*
     * To demonstrate the fix, comment out the buggy section above
     * and uncomment below:
     *
     * printf("\n=== FIXED version ===\n");
     * ta = CreateThread(NULL, 0, thread_a,      NULL, 0, NULL);
     * tb = CreateThread(NULL, 0, thread_b_safe, NULL, 0, NULL);
     * WaitForSingleObject(ta, INFINITE);
     * WaitForSingleObject(tb, INFINITE);
     * CloseHandle(ta);
     * CloseHandle(tb);
     * printf("Both threads finished successfully!\n");
     */

    DeleteCriticalSection(&cs_1);
    DeleteCriticalSection(&cs_2);
    return 0;
}

#else
#include <stdio.h>
int main(void)
{
    printf("This sample uses Win32 CRITICAL_SECTION and only compiles on Windows.\n");
    printf("See 03_deadlock.c for the POSIX (Linux/macOS) version.\n");
    return 0;
}
#endif

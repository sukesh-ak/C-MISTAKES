/*
 * 05w_orphaned_critical_section_win32.c
 *
 * MISTAKE: A thread is terminated (via TerminateThread) while holding
 *          a CRITICAL_SECTION, leaving it permanently locked — an
 *          "orphaned" critical section.
 *
 * This is the Windows (Win32) version using CRITICAL_SECTION. The POSIX
 * version is in 05_orphaned_critical_section.c.
 *
 * Unlike a "leaked" CS (where the code path simply forgets to call
 * LeaveCriticalSection), here the thread itself is killed while inside
 * the critical section. No code in that thread ever calls Leave.
 *
 * WHAT GOES WRONG:
 *   - TerminateThread() kills the thread immediately.
 *   - The CRITICAL_SECTION remains in the "owned" state with no owner.
 *   - Every other thread calling EnterCriticalSection() blocks forever.
 *   - Unlike POSIX robust mutexes, Win32 CRITICAL_SECTION has NO
 *     built-in recovery mechanism for this scenario.
 *
 * FIX:
 *   1. NEVER use TerminateThread() — it's almost always wrong.
 *   2. Use a cooperative cancellation flag that the thread checks.
 *   3. Use Structured Exception Handling (__try/__finally) in MSVC
 *      to guarantee LeaveCriticalSection on unwind.
 *
 * Compile (MSVC):  cl /W4 05w_orphaned_critical_section_win32.c
 * Compile (MinGW): gcc -Wall -o 05w_orphaned_cs 05w_orphaned_critical_section_win32.c
 * Run:             05w_orphaned_cs.exe
 */

#ifdef _WIN32

#include <stdio.h>
#include <windows.h>

CRITICAL_SECTION g_cs;
volatile int g_cancel_flag = 0;  /* cooperative cancellation */

/* ---- BUGGY version: no protection against TerminateThread ---- */

DWORD WINAPI worker_buggy(LPVOID arg)
{
    (void)arg;
    printf("[Buggy Worker] Entering critical section...\n");
    EnterCriticalSection(&g_cs);
    printf("[Buggy Worker] Inside CS. Doing long work...\n");

    Sleep(10000);  /* 10 seconds of "work" */

    /* If TerminateThread is called during Sleep, this never executes */
    printf("[Buggy Worker] Leaving critical section.\n");
    LeaveCriticalSection(&g_cs);
    return 0;
}

/* ---- FIXED version: cooperative cancellation ---- */

DWORD WINAPI worker_safe(LPVOID arg)
{
    (void)arg;
    printf("[Safe Worker] Entering critical section...\n");
    EnterCriticalSection(&g_cs);
    printf("[Safe Worker] Inside CS. Doing long work (checking cancel flag)...\n");

    /* FIX: check cancellation flag periodically instead of blocking */
    for (int i = 0; i < 100; i++) {
        if (g_cancel_flag) {
            printf("[Safe Worker] Cancel requested — leaving CS cleanly.\n");
            LeaveCriticalSection(&g_cs);
            return 1;
        }
        Sleep(100);  /* 100 ms chunks */
    }

    printf("[Safe Worker] Work complete. Leaving critical section.\n");
    LeaveCriticalSection(&g_cs);
    return 0;
}

DWORD WINAPI second_worker(LPVOID arg)
{
    (void)arg;
    Sleep(500);  /* let the first worker grab the CS */

    printf("[Second Worker] Trying to enter critical section...\n");
    EnterCriticalSection(&g_cs);
    printf("[Second Worker] Entered critical section — success!\n");
    LeaveCriticalSection(&g_cs);
    return 0;
}

int main(void)
{
    HANDLE t1, t2;

    InitializeCriticalSection(&g_cs);

    /*
     * === BUGGY version ===
     * Uncomment to see the hang:
     *
     * printf("=== BUGGY version (orphaned CS — will hang) ===\n");
     * t1 = CreateThread(NULL, 0, worker_buggy, NULL, 0, NULL);
     * Sleep(200);
     * printf("[Main] Terminating buggy worker (BAD!)...\n");
     * TerminateThread(t1, 0);
     * CloseHandle(t1);
     * printf("[Main] Worker terminated while holding CS.\n");
     * t2 = CreateThread(NULL, 0, second_worker, NULL, 0, NULL);
     * WaitForSingleObject(t2, INFINITE);  // hangs — CS is orphaned
     * CloseHandle(t2);
     */

    printf("=== FIXED version (cooperative cancellation) ===\n");
    g_cancel_flag = 0;

    t1 = CreateThread(NULL, 0, worker_safe, NULL, 0, NULL);
    Sleep(500);

    printf("[Main] Requesting cancellation...\n");
    g_cancel_flag = 1;  /* FIX: ask thread to stop — don't kill it */

    WaitForSingleObject(t1, INFINITE);
    CloseHandle(t1);
    printf("[Main] Safe worker exited cleanly.\n");

    /* Second worker should succeed — CS was properly released */
    t2 = CreateThread(NULL, 0, second_worker, NULL, 0, NULL);
    WaitForSingleObject(t2, INFINITE);
    CloseHandle(t2);

    printf("Done — no orphaned critical section!\n");

    DeleteCriticalSection(&g_cs);
    return 0;
}

#else
#include <stdio.h>
int main(void)
{
    printf("This sample uses Win32 CRITICAL_SECTION and only compiles on Windows.\n");
    printf("See 05_orphaned_critical_section.c for the POSIX (Linux/macOS) version.\n");
    return 0;
}
#endif

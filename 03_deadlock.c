/*
 * 03_deadlock.c
 *
 * MISTAKE: Two threads lock two mutexes in opposite order → deadlock.
 *
 * Thread A locks mutex_1 then tries to lock mutex_2.
 * Thread B locks mutex_2 then tries to lock mutex_1.
 * If A holds mutex_1 while B holds mutex_2, neither can proceed — deadlock.
 *
 * WHAT GOES WRONG:
 *   - The program hangs forever; no thread makes progress.
 *   - This is the textbook "lock-ordering" violation.
 *
 * FIX: Always acquire mutexes in a consistent, globally agreed order
 *      (e.g., always lock mutex_1 before mutex_2).
 *
 * Compile: gcc -o 03_deadlock 03_deadlock.c -pthread
 * Run:     ./03_deadlock          (will hang — press Ctrl+C to kill)
 */

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t mutex_1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_2 = PTHREAD_MUTEX_INITIALIZER;

/* Thread A: locks mutex_1, then mutex_2 */
void *thread_a(void *arg)
{
    (void)arg;

    printf("[Thread A] Locking mutex_1...\n");
    pthread_mutex_lock(&mutex_1);
    printf("[Thread A] Acquired mutex_1. Sleeping to force interleaving...\n");

    usleep(100000);  /* 100 ms — gives Thread B time to grab mutex_2 */

    printf("[Thread A] Locking mutex_2...\n");
    pthread_mutex_lock(&mutex_2);              /* BUG: deadlock here */
    printf("[Thread A] Acquired mutex_2.\n");

    pthread_mutex_unlock(&mutex_2);
    pthread_mutex_unlock(&mutex_1);
    return NULL;
}

/* Thread B: locks mutex_2, then mutex_1 — OPPOSITE order */
void *thread_b(void *arg)
{
    (void)arg;

    printf("[Thread B] Locking mutex_2...\n");
    pthread_mutex_lock(&mutex_2);
    printf("[Thread B] Acquired mutex_2. Sleeping to force interleaving...\n");

    usleep(100000);  /* 100 ms — gives Thread A time to grab mutex_1 */

    printf("[Thread B] Locking mutex_1...\n");
    pthread_mutex_lock(&mutex_1);              /* BUG: deadlock here */
    printf("[Thread B] Acquired mutex_1.\n");

    pthread_mutex_unlock(&mutex_1);
    pthread_mutex_unlock(&mutex_2);
    return NULL;
}

/* --- How to fix it --- */
/* Both threads must lock in the SAME order: mutex_1 first, mutex_2 second. */
void *thread_b_safe(void *arg)
{
    (void)arg;

    printf("[Thread B SAFE] Locking mutex_1 first (correct order)...\n");
    pthread_mutex_lock(&mutex_1);
    printf("[Thread B SAFE] Locking mutex_2...\n");
    pthread_mutex_lock(&mutex_2);
    printf("[Thread B SAFE] Acquired both mutexes — no deadlock!\n");

    pthread_mutex_unlock(&mutex_2);
    pthread_mutex_unlock(&mutex_1);
    return NULL;
}

int main(void)
{
    pthread_t ta, tb;

    printf("=== BUGGY version (will deadlock — Ctrl+C to exit) ===\n");
    pthread_create(&ta, NULL, thread_a, NULL);
    pthread_create(&tb, NULL, thread_b, NULL);

    pthread_join(ta, NULL);
    pthread_join(tb, NULL);

    /* This line is never reached due to deadlock */
    printf("Both threads finished (you won't see this).\n");

    /*
     * To demonstrate the fix, comment out the buggy section above
     * and uncomment below:
     *
     * printf("\n=== FIXED version ===\n");
     * pthread_create(&ta, NULL, thread_a,      NULL);
     * pthread_create(&tb, NULL, thread_b_safe,  NULL);
     * pthread_join(ta, NULL);
     * pthread_join(tb, NULL);
     * printf("Both threads finished successfully!\n");
     */

    return 0;
}

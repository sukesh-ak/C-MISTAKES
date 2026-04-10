/*
 * 04_leaked_critical_section.c
 *
 * MISTAKE: A mutex is locked but never unlocked on an error path,
 *          causing every subsequent thread to block forever.
 *
 * The function process_data() locks a mutex, then returns early on an
 * error condition WITHOUT unlocking. The mutex remains locked — it has
 * been "leaked". All other threads that try to acquire it will hang.
 *
 * WHAT GOES WRONG:
 *   - After the error path is taken once, the mutex is permanently held.
 *   - All subsequent calls to process_data() block on pthread_mutex_lock.
 *   - The program appears to freeze (similar symptoms to a deadlock).
 *
 * FIX: Use a single exit point ("goto cleanup"), or unlock the mutex on
 *      every return path. In C++, use RAII (std::lock_guard).
 *
 * Compile: gcc -o 04_leaked_cs 04_leaked_critical_section.c -pthread
 * Run:     ./04_leaked_cs
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

pthread_mutex_t data_mutex = PTHREAD_MUTEX_INITIALIZER;
int shared_counter = 0;

/* Simulates a function that may fail */
int validate_input(int value)
{
    return (value >= 0) ? 0 : -1;  /* negative values are "invalid" */
}

/* BUGGY: leaks the mutex on error */
int process_data_buggy(int value)
{
    pthread_mutex_lock(&data_mutex);

    if (validate_input(value) != 0) {
        fprintf(stderr, "  [BUG] Invalid input %d — returning early\n", value);
        return -1;  /* BUG: mutex is still locked! */
    }

    shared_counter += value;
    printf("  Counter is now: %d\n", shared_counter);

    pthread_mutex_unlock(&data_mutex);
    return 0;
}

/* FIXED: uses goto-cleanup pattern to guarantee unlock */
int process_data_safe(int value)
{
    int result = 0;

    pthread_mutex_lock(&data_mutex);

    if (validate_input(value) != 0) {
        fprintf(stderr, "  [SAFE] Invalid input %d — cleaning up properly\n", value);
        result = -1;
        goto cleanup;  /* FIX: always reach the unlock */
    }

    shared_counter += value;
    printf("  Counter is now: %d\n", shared_counter);

cleanup:
    pthread_mutex_unlock(&data_mutex);
    return result;
}

void *worker_buggy(void *arg)
{
    int *values = (int *)arg;

    for (int i = 0; i < 3; i++) {
        printf("[Buggy Worker] Processing %d\n", values[i]);
        process_data_buggy(values[i]);
    }
    return NULL;
}

void *worker_safe(void *arg)
{
    int *values = (int *)arg;

    for (int i = 0; i < 3; i++) {
        printf("[Safe Worker] Processing %d\n", values[i]);
        process_data_safe(values[i]);
    }
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;

    /* Second value is negative → triggers error path */
    int data1[] = {10, -5, 20};
    int data2[] = {30,  7, 15};

    /*
     * === BUGGY version ===
     * Thread 1 will hit the error on value -5 and leak the mutex.
     * Thread 2 will block forever trying to acquire it.
     *
     * Uncomment to see the hang (Ctrl+C to exit):
     *
     * printf("=== BUGGY version (will hang) ===\n");
     * pthread_create(&t1, NULL, worker_buggy, data1);
     * pthread_create(&t2, NULL, worker_buggy, data2);
     * pthread_join(t1, NULL);
     * pthread_join(t2, NULL);
     */

    printf("=== FIXED version (handles error without leaking mutex) ===\n");
    shared_counter = 0;
    pthread_create(&t1, NULL, worker_safe, data1);
    pthread_create(&t2, NULL, worker_safe, data2);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Final counter: %d\n", shared_counter);
    return 0;
}

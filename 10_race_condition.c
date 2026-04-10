/*
 * 10_race_condition.c
 *
 * MISTAKE: Two threads increment a shared counter without any
 *          synchronization, causing a data race.
 *
 * The operation counter++ is NOT atomic — it involves three steps:
 *   1. Read the current value of counter into a register.
 *   2. Increment the register.
 *   3. Write the register back to counter.
 *
 * If two threads interleave these steps, increments are lost.
 *
 * WHAT GOES WRONG:
 *   - Expected final value: 2,000,000 (two threads × 1,000,000 each).
 *   - Actual value: some number less than 2,000,000 (lost updates).
 *   - In real code: corrupted data structures, inconsistent state,
 *     security bypasses (e.g., race on a permission check).
 *
 * FIX: Protect the shared variable with a mutex, or use atomic
 *      operations (__atomic_add_fetch or <stdatomic.h>).
 *
 * Compile: gcc -o 10_race_condition 10_race_condition.c -pthread
 * Run:     ./10_race_condition
 */

#include <stdio.h>
#include <pthread.h>

#define ITERATIONS 1000000

/* Shared state — unprotected */
int counter_buggy = 0;

/* Shared state — protected */
int counter_safe = 0;
pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;

/* BUGGY: no synchronization */
void *increment_buggy(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        counter_buggy++;  /* BUG: not atomic, not protected */
    }
    return NULL;
}

/* FIXED: mutex-protected increment */
void *increment_safe(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock(&counter_mutex);
        counter_safe++;
        pthread_mutex_unlock(&counter_mutex);
    }
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;

    /* --- BUGGY version --- */
    printf("=== BUGGY version (data race) ===\n");
    printf("Each thread increments %d times. Expected total: %d\n",
           ITERATIONS, 2 * ITERATIONS);

    pthread_create(&t1, NULL, increment_buggy, NULL);
    pthread_create(&t2, NULL, increment_buggy, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Actual counter: %d", counter_buggy);
    if (counter_buggy != 2 * ITERATIONS) {
        printf("  <-- WRONG! Lost %d increments due to race condition",
               2 * ITERATIONS - counter_buggy);
    }
    printf("\n");

    /* --- FIXED version --- */
    printf("\n=== FIXED version (mutex-protected) ===\n");
    printf("Each thread increments %d times. Expected total: %d\n",
           ITERATIONS, 2 * ITERATIONS);

    pthread_create(&t1, NULL, increment_safe, NULL);
    pthread_create(&t2, NULL, increment_safe, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Actual counter: %d", counter_safe);
    if (counter_safe == 2 * ITERATIONS) {
        printf("  <-- CORRECT!");
    }
    printf("\n");

    return 0;
}

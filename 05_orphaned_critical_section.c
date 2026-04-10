/*
 * 05_orphaned_critical_section.c
 *
 * MISTAKE: A thread is cancelled (or crashes) while holding a mutex,
 *          leaving the mutex permanently locked — an "orphaned" lock.
 *
 * Unlike a "leaked" critical section (where the code path simply forgets
 * to unlock), here the thread itself dies while inside the critical
 * section. No code in that thread ever executes the unlock call.
 *
 * WHAT GOES WRONG:
 *   - pthread_cancel() kills the thread while it holds the mutex.
 *   - The mutex is left in a locked state with no owner.
 *   - Every other thread that tries to lock it will block forever.
 *
 * FIX: Register a cleanup handler with pthread_cleanup_push() that
 *      unlocks the mutex if the thread is cancelled. Alternatively,
 *      use robust mutexes (PTHREAD_MUTEX_ROBUST) so that the next
 *      locker gets EOWNERDEAD and can recover.
 *
 * Compile: gcc -o 05_orphaned_cs 05_orphaned_critical_section.c -pthread
 * Run:     ./05_orphaned_cs
 */

#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t shared_mutex = PTHREAD_MUTEX_INITIALIZER;

/* ---- BUGGY version: no cleanup handler ---- */

void *worker_buggy(void *arg)
{
    (void)arg;
    printf("[Buggy Worker] Locking mutex...\n");
    pthread_mutex_lock(&shared_mutex);
    printf("[Buggy Worker] Mutex acquired. Doing long work...\n");

    /* This sleep is a cancellation point — the thread can be killed here */
    sleep(10);

    /* If cancelled during sleep(), this line never executes */
    printf("[Buggy Worker] Unlocking mutex.\n");
    pthread_mutex_unlock(&shared_mutex);
    return NULL;
}

/* ---- FIXED version: cleanup handler ensures unlock ---- */

void cleanup_unlock_mutex(void *arg)
{
    pthread_mutex_t *mtx = (pthread_mutex_t *)arg;
    printf("[Cleanup] Thread cancelled — unlocking mutex in cleanup handler.\n");
    pthread_mutex_unlock(mtx);
}

void *worker_safe(void *arg)
{
    (void)arg;
    printf("[Safe Worker] Locking mutex...\n");
    pthread_mutex_lock(&shared_mutex);

    /* Register cleanup: if this thread is cancelled, unlock the mutex */
    pthread_cleanup_push(cleanup_unlock_mutex, &shared_mutex);

    printf("[Safe Worker] Mutex acquired. Doing long work...\n");
    sleep(10);  /* cancellation point */
    printf("[Safe Worker] Work complete. Unlocking mutex.\n");

    /* The '0' means: don't execute the handler on normal exit (we unlock manually) */
    pthread_cleanup_pop(0);
    pthread_mutex_unlock(&shared_mutex);
    return NULL;
}

void *second_worker(void *arg)
{
    (void)arg;
    sleep(1);  /* let the first worker grab the mutex */

    printf("[Second Worker] Trying to lock mutex...\n");
    pthread_mutex_lock(&shared_mutex);
    printf("[Second Worker] Acquired mutex — success!\n");
    pthread_mutex_unlock(&shared_mutex);
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;

    /*
     * === BUGGY version ===
     * Uncomment to see the hang:
     *
     * printf("=== BUGGY version (orphaned mutex — will hang) ===\n");
     * pthread_create(&t1, NULL, worker_buggy, NULL);
     * usleep(200000);
     * pthread_cancel(t1);
     * pthread_join(t1, NULL);
     * printf("Buggy worker cancelled.\n");
     * pthread_create(&t2, NULL, second_worker, NULL);
     * pthread_join(t2, NULL);  // hangs — mutex is orphaned
     */

    printf("=== FIXED version (cleanup handler releases mutex) ===\n");

    /* Reset mutex for clean demo */
    pthread_mutex_init(&shared_mutex, NULL);

    pthread_create(&t1, NULL, worker_safe, NULL);
    usleep(200000);  /* let worker_safe acquire the mutex */

    printf("[Main] Cancelling safe worker...\n");
    pthread_cancel(t1);
    pthread_join(t1, NULL);
    printf("[Main] Safe worker cancelled.\n");

    /* Second worker should succeed because cleanup handler unlocked the mutex */
    pthread_create(&t2, NULL, second_worker, NULL);
    pthread_join(t2, NULL);

    printf("Done — no orphaned mutex!\n");
    return 0;
}

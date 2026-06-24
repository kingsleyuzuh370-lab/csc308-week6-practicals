/*
 * CSC 308 - Operating Systems | Week 6
 * Practical Session 3: Semaphore Implementation in C
 *
 * Objective: Compare mutex locks and semaphores for protecting shared
 *            resources, and demonstrate a COUNTING semaphore.
 *
 * Steps implemented:
 *   1. Create semaphores using sem_init()
 *   2. Protect a shared counter with sem_wait()/sem_post()
 *   3. Compare with pthread_mutex_lock/unlock approach (timed)
 *   4. Experiment with a counting semaphore: allow 3 threads to run a
 *      "resource section" simultaneously instead of one-at-a-time
 *   5. Measure and print elapsed time for each approach
 *
 * Key Takeaway: Semaphores are more flexible (can count > 1), but mutexes
 *               are simpler and slightly faster for plain binary exclusion.
 *
 * Discussion (answered in comments at bottom of file):
 *   When would you use a counting semaphore over a mutex?
 *
 * Compile: gcc -o semaphore_demo 3_semaphore_demo.c -lpthread
 * Run:     ./semaphore_demo
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 200000
#define CONCURRENT_RESOURCE_THREADS 6
#define MAX_CONCURRENT_USERS 3 /* counting semaphore allows this many at once */

/* ---- Part A: binary semaphore vs mutex, protecting a counter ---- */

long counter = 0;
pthread_mutex_t lock;
sem_t binary_sem;

void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void *increment_with_semaphore(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        sem_wait(&binary_sem);
        counter++;
        sem_post(&binary_sem);
    }
    return NULL;
}

double run_timed(void *(*fn)(void *)) {
    pthread_t threads[NUM_THREADS];
    struct timespec start, end;
    counter = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_create(&threads[i], NULL, fn, NULL);
    for (int i = 0; i < NUM_THREADS; i++)
        pthread_join(threads[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &end);

    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

/* ---- Part B: counting semaphore, allow up to N threads at once ---- */

sem_t counting_sem;

void *use_shared_resource(void *arg) {
    long id = (long)arg;

    printf("Thread %ld: waiting to enter resource section...\n", id);
    sem_wait(&counting_sem);

    printf("Thread %ld: ENTERED resource section (up to %d allowed at once)\n",
           id, MAX_CONCURRENT_USERS);
    usleep(500000); /* simulate using the resource, e.g. a DB connection */
    printf("Thread %ld: leaving resource section\n", id);

    sem_post(&counting_sem);
    return NULL;
}

int main(void) {
    printf("=== Practical Session 3: Semaphore Implementation in C ===\n\n");

    /* Part A: timed comparison */
    pthread_mutex_init(&lock, NULL);
    sem_init(&binary_sem, 0, 1);

    double mutex_time = run_timed(increment_with_mutex);
    long mutex_result = counter;

    double sem_time = run_timed(increment_with_semaphore);
    long sem_result = counter;

    printf("--- Part A: mutex vs binary semaphore ---\n");
    printf("Mutex:     result = %-9ld time = %.4f sec\n", mutex_result, mutex_time);
    printf("Semaphore: result = %-9ld time = %.4f sec\n", sem_result, sem_time);
    printf("(Both give the correct, identical result; mutex is usually a bit\n");
    printf(" faster because it has less bookkeeping than a general semaphore.)\n\n");

    pthread_mutex_destroy(&lock);
    sem_destroy(&binary_sem);

    /* Part B: counting semaphore demo */
    printf("--- Part B: counting semaphore (max %d concurrent) ---\n", MAX_CONCURRENT_USERS);
    sem_init(&counting_sem, 0, MAX_CONCURRENT_USERS);

    pthread_t threads[CONCURRENT_RESOURCE_THREADS];
    for (long i = 0; i < CONCURRENT_RESOURCE_THREADS; i++)
        pthread_create(&threads[i], NULL, use_shared_resource, (void *)i);
    for (int i = 0; i < CONCURRENT_RESOURCE_THREADS; i++)
        pthread_join(threads[i], NULL);

    sem_destroy(&counting_sem);

    printf("\nDiscussion - When to use a counting semaphore over a mutex:\n");
    printf("  Use a counting semaphore whenever more than ONE thread is allowed\n");
    printf("  to access a resource pool at the same time, e.g. a fixed number of\n");
    printf("  database connections, printer queue slots, or network sockets.\n");
    printf("  A mutex only ever allows exactly one thread in (binary exclusion),\n");
    printf("  so it is the right tool for simple critical sections, while a\n");
    printf("  semaphore generalizes this to N permitted threads.\n");

    return 0;
}

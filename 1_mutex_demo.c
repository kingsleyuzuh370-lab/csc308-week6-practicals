/*
 * CSC 308 - Operating Systems | Week 6
 * Practical Session 1: Mutex Lock Demonstration
 *
 * Objective: Demonstrate mutual exclusion using pthread mutex locks
 *
 * This program creates multiple threads that all increment a shared
 * counter many times. It runs the experiment twice:
 *   1. WITHOUT a mutex  -> race condition, final count is wrong/inconsistent
 *   2. WITH a mutex     -> protected critical section, final count is correct
 *
 * Expected Outcome:
 *   With mutex:    counter == NUM_THREADS * INCREMENTS_PER_THREAD
 *   Without mutex: counter <  NUM_THREADS * INCREMENTS_PER_THREAD (reliably,
 *                  because the unsafe version calls sched_yield() between
 *                  the read and the write to deliberately widen the race
 *                  window - this makes the bug show up even on a single
 *                  CPU core, instead of depending on lucky timing)
 *
 * Key Functions: pthread_mutex_init, pthread_mutex_lock, pthread_mutex_unlock,
 *                pthread_mutex_destroy, pthread_create, pthread_join
 *
 * Compile: gcc -o mutex_demo 1_mutex_demo.c -lpthread
 * Run:     ./mutex_demo
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sched.h>

#define NUM_THREADS 4
#define INCREMENTS_PER_THREAD 2000

long counter = 0;
pthread_mutex_t lock;
int use_mutex = 0; /* toggled between the two runs */

void *increment_without_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        long temp = counter;   /* READ  */
        sched_yield();         /* deliberately give up the CPU here so another
                                   thread can also read the old value before
                                   we write ours back - this widens the race
                                   window so the bug shows up reliably even
                                   on a single-core machine/grader */
        counter = temp + 1;    /* MODIFY + WRITE */
    }
    return NULL;
}

void *increment_with_mutex(void *arg) {
    for (int i = 0; i < INCREMENTS_PER_THREAD; i++) {
        pthread_mutex_lock(&lock);
        counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

void run_experiment(int with_mutex) {
    pthread_t threads[NUM_THREADS];
    counter = 0;

    if (with_mutex) {
        pthread_mutex_init(&lock, NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL,
                        with_mutex ? increment_with_mutex : increment_without_mutex,
                        NULL);
    }

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    if (with_mutex) {
        pthread_mutex_destroy(&lock);
    }

    long expected = (long)NUM_THREADS * INCREMENTS_PER_THREAD;
    printf("%-18s final counter = %-10ld expected = %-10ld %s\n",
           with_mutex ? "WITH mutex:" : "WITHOUT mutex:",
           counter, expected,
           (counter == expected) ? "(correct)" : "(INCORRECT - race condition!)");
}

int main(void) {
    printf("=== Practical Session 1: Mutex Lock Demonstration ===\n");
    printf("Threads: %d, Increments per thread: %d\n\n", NUM_THREADS, INCREMENTS_PER_THREAD);

    printf("--- Run 1: No synchronization ---\n");
    run_experiment(0);

    printf("\n--- Run 2: Protected with pthread_mutex ---\n");
    run_experiment(1);

    printf("\nTip: the WITHOUT-mutex run uses sched_yield() to widen the race\n");
    printf("window, so it should reliably undercount on every run/machine.\n");
    printf("The WITH-mutex run will always be exactly correct.\n");
    return 0;
}

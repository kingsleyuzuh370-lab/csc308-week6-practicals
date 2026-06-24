/*
 * CSC 308 - Operating Systems | Week 6
 * Practical Session 2: Producer-Consumer Simulation
 *
 * Objective: Implement the Producer-Consumer problem using POSIX semaphores
 *
 * Steps implemented:
 *   1. Circular buffer of fixed size (BUFFER_SIZE)
 *   2. Producer thread generates items and inserts them
 *   3. Consumer thread removes and "consumes" items
 *   4. Semaphores used: mutex (binary, protects buffer access),
 *                       empty (counts free slots, starts at N),
 *                       full  (counts filled slots, starts at 0)
 *   5. sleep() used to simulate producer/consumer running at different
 *      speeds so you can observe the buffer filling and emptying.
 *
 * Key Functions: sem_init, sem_wait, sem_post, sem_destroy
 *
 * Compile: gcc -o producer_consumer 2_producer_consumer.c -lpthread
 * Run:     ./producer_consumer
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS   15  /* total items the producer will create */

int buffer[BUFFER_SIZE];
int in = 0;   /* next slot producer will write to  */
int out = 0;  /* next slot consumer will read from */

sem_t mutex;  /* binary semaphore: protects buffer index updates   */
sem_t empty;  /* counts empty slots, initial value = BUFFER_SIZE   */
sem_t full;   /* counts full  slots, initial value = 0             */

int sem_value_approx(sem_t *s); /* forward declaration, defined below */

void *producer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        usleep(100000); /* simulate time to "produce" an item (0.1s) */

        sem_wait(&empty);      /* wait for a free slot   */
        sem_wait(&mutex);      /* lock the buffer        */

        buffer[in] = i;
        printf("[Producer] produced item %-3d -> slot %d   (buffer now has %d items)\n",
               i, in, /* approximate fill level for display */
               BUFFER_SIZE - sem_value_approx(&empty));
        in = (in + 1) % BUFFER_SIZE;

        sem_post(&mutex);      /* unlock the buffer      */
        sem_post(&full);       /* signal one more full slot */
    }
    return NULL;
}

void *consumer(void *arg) {
    for (int i = 1; i <= NUM_ITEMS; i++) {
        sem_wait(&full);       /* wait until there is an item */
        sem_wait(&mutex);      /* lock the buffer             */

        int item = buffer[out];
        printf("                                   [Consumer] consumed item %-3d <- slot %d\n",
               item, out);
        out = (out + 1) % BUFFER_SIZE;

        sem_post(&mutex);      /* unlock the buffer */
        sem_post(&empty);      /* signal one more empty slot */

        usleep(150000); /* simulate time to "consume" an item (0.15s), slower than producer */
    }
    return NULL;
}

/* Helper just for friendlier printing (sem_getvalue is the real POSIX call) */
int sem_value_approx(sem_t *s) {
    int val = 0;
    sem_getvalue(s, &val);
    return val;
}

int main(void) {
    pthread_t prod_thread, cons_thread;

    printf("=== Practical Session 2: Producer-Consumer Simulation ===\n");
    printf("Buffer size: %d, Items to produce/consume: %d\n\n", BUFFER_SIZE, NUM_ITEMS);

    sem_init(&mutex, 0, 1);
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full,  0, 0);

    pthread_create(&prod_thread, NULL, producer, NULL);
    pthread_create(&cons_thread, NULL, consumer, NULL);

    pthread_join(prod_thread, NULL);
    pthread_join(cons_thread, NULL);

    sem_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

    printf("\nAll items produced and consumed. No race conditions, deadlocks,\n");
    printf("or buffer overflows occurred because empty/full bound the buffer\n");
    printf("and mutex protects the shared index updates.\n");
    return 0;
}

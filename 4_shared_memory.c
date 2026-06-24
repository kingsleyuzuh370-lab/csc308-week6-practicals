/*
 * CSC 308 - Operating Systems | Week 6
 * Practical Session 4: Shared Memory Programming
 *
 * Objective: Implement inter-process communication (IPC) using shared
 *            memory between a parent and a child process.
 *
 * Steps implemented:
 *   1. shmget()  - create a shared memory segment
 *   2. shmat()   - attach the memory in both parent and child
 *   3. Write data from one process (child), read it from another (parent)
 *   4. A named POSIX semaphore is used to synchronize access so the
 *      parent doesn't read before the child has written
 *   5. shmdt() and shmctl(IPC_RMID) clean up the segment afterward
 *
 * Applications: Database servers, Web servers, Scientific computing,
 *               Real-time systems (anywhere fast, low-overhead IPC is needed)
 *
 * Compile: gcc -o shared_memory 4_shared_memory.c -lpthread
 * Run:     ./shared_memory
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>

#define SHM_SIZE 1024
#define SEM_NAME "/csc308_week6_shm_sem"

int main(void) {
    printf("=== Practical Session 4: Shared Memory Programming ===\n\n");

    /* 1. Create the shared memory segment */
    key_t key = ftok(".", 'S');
    if (key == -1) { perror("ftok"); exit(1); }

    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    if (shmid == -1) { perror("shmget"); exit(1); }

    /* Named semaphore so parent waits for child to finish writing */
    sem_unlink(SEM_NAME); /* clean any stale leftover from a previous crash */
    sem_t *sem = sem_open(SEM_NAME, O_CREAT, 0666, 0);
    if (sem == SEM_FAILED) { perror("sem_open"); exit(1); }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        exit(1);

    } else if (pid == 0) {
        /* ---------------- CHILD PROCESS: writer ---------------- */
        char *data = (char *) shmat(shmid, NULL, 0); /* 2. attach */
        if (data == (char *) -1) { perror("shmat (child)"); exit(1); }

        const char *message = "Hello from the CHILD process via shared memory!";
        strcpy(data, message); /* 3. write data */

        printf("[Child ] wrote to shared memory: \"%s\"\n", data);

        shmdt(data);     /* 5. detach when done */
        sem_post(sem);   /* signal parent: data is ready */
        exit(0);

    } else {
        /* ---------------- PARENT PROCESS: reader ---------------- */
        sem_wait(sem); /* wait until child has written */

        char *data = (char *) shmat(shmid, NULL, 0); /* 2. attach */
        if (data == (char *) -1) { perror("shmat (parent)"); exit(1); }

        printf("[Parent] read from shared memory:  \"%s\"\n", data);

        shmdt(data);            /* 5. detach */
        wait(NULL);             /* reap child */

        shmctl(shmid, IPC_RMID, NULL); /* 5. destroy the shared memory segment */
        sem_close(sem);
        sem_unlink(SEM_NAME);

        printf("\nShared memory segment removed and semaphore cleaned up.\n");
        printf("This pattern (shared memory + semaphore for sync) is the\n");
        printf("foundation of high-performance IPC on Linux.\n\n");
        printf("Applications: Database servers, Web servers, Scientific\n");
        printf("computing, Real-time systems.\n");
    }

    return 0;
}

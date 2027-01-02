/**
 * Raymond Rowland
 * CMSC 412
 * Spring 2027
 * Homework 2: Forking processes in C.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Wait for any one child to finish; report an error and exit on failure. */
void wait_for_child(void) {
    if (wait(NULL) == -1) {
        perror("wait");
        exit(EXIT_FAILURE);
    }
}

/* GrandChild: print, sleep 1-3 seconds, exit. */
void run_grandchild(int n) {
    printf("I am the process GrandChild%d and my pid is %d. "
           "My parent is process Child%d and it has the following pid: %d.\n",
           n, (int)getpid(), n, (int)getppid());
    fflush(stdout); /* show the message before sleeping */

    srand(getpid()); /* the pid gives each grandchild a different seed */
    sleep(rand() % 3 + 1);

    exit(EXIT_SUCCESS);
}

/* Child: create a grandchild, wait for it, print, exit. */
void run_child(int n) {
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork (GrandChild)");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        run_grandchild(n); /* never returns */
    }

    wait_for_child();
    printf("I am the process Child%d and my pid is %d.\n", n, (int)getpid());

    exit(EXIT_SUCCESS);
}

int main(void) {
    /* Create Child1. fork() returns 0 in the new process. */
    pid_t child1 = fork();
    if (child1 == -1) {
        perror("fork (Child1)");
        exit(EXIT_FAILURE);
    }
    if (child1 == 0) {
        run_child(1); /* never returns */
    }

    /* Only the parent gets here. Create Child2 without waiting for Child1. */
    pid_t child2 = fork();
    if (child2 == -1) {
        perror("fork (Child2)");
        wait_for_child(); /* Child1 is already running, so let it finish */
        exit(EXIT_FAILURE);
    }
    if (child2 == 0) {
        run_child(2); /* never returns */
    }

    /* One wait() per child; they can finish in either order. */
    wait_for_child();
    wait_for_child();

    printf("I am the Parent process and my pid is %d. "
           "Both my children finished their execution.\n", (int)getpid());

    return EXIT_SUCCESS;
}

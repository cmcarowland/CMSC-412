/*
 * Homework 2, visual version: the parent draws the process tree as it changes.
 *
 * The parent cannot see its grandchildren directly, so every process sends
 * small events through one shared pipe. Only the parent reads and prints.
 *
 * In a terminal the tree is redrawn in place. If the output is redirected to
 * a file or another program, every version of the tree is printed instead.
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Range of the random sleeps, in seconds (both ends included). */
#define SLEEP_MIN 1
#define SLEEP_MAX 6

enum role { PARENT, CHILD1, CHILD2, GRANDCHILD1, GRANDCHILD2, ROLE_COUNT };
enum state { NOT_CREATED, CREATED, SLEEPING, WAITING, EXITING, FINISHED };

struct event {
    enum role role;
    enum state state;
    pid_t pid;
    int seconds; /* only used by SLEEPING */
};

static const char *role_names[] = {
    "Parent", "Child1", "Child2", "GrandChild1", "GrandChild2"
};
static const char *state_names[] = {
    "not created", "created", "sleeping", "waiting", "exiting", "finished"
};

static int event_pipe[2];              /* [0] = read end, [1] = write end */
static struct event tree[ROLE_COUNT];  /* latest event for each process */
static struct timespec start_time;
static int lines_drawn = 0;            /* height of the tree now on screen */

static void fail(const char *what) {
    perror(what);
    exit(EXIT_FAILURE);
}

/* ---------- Used by the children and grandchildren ---------- */

/* Send one event. Writes this small are atomic, so events never mix. */
static void report(enum role role, pid_t pid, enum state state, int seconds) {
    struct event e = { role, state, pid, seconds };
    if (write(event_pipe[1], &e, sizeof e) != (ssize_t)sizeof e) {
        fail("write");
    }
}

/* Report, then sleep for a random time from SLEEP_MIN to SLEEP_MAX. */
static void random_sleep(enum role role) {
    srand(getpid()); /* a different seed in each process */
    int seconds = rand() % (SLEEP_MAX - SLEEP_MIN + 1) + SLEEP_MIN;
    report(role, getpid(), SLEEPING, seconds);
    sleep(seconds);
}

static void run_grandchild(enum role role) {
    random_sleep(role);
    report(role, getpid(), EXITING, 0);
    exit(EXIT_SUCCESS);
}

static void run_child(enum role role, enum role grandchild) {
    if (close(event_pipe[0]) == -1) { /* children only write */
        fail("close");
    }

    random_sleep(role); /* varies which grandchild is created first */

    pid_t pid = fork();
    if (pid == -1) {
        fail("fork (GrandChild)");
    }
    if (pid == 0) {
        run_grandchild(grandchild); /* never returns */
    }

    report(role, getpid(), WAITING, 0);
    if (wait(NULL) == -1) {
        fail("wait");
    }
    report(grandchild, pid, FINISHED, 0); /* wait() confirmed it is gone */

    report(role, getpid(), EXITING, 0);
    exit(EXIT_SUCCESS);
}

/* ---------- Used by the parent ---------- */

static void draw_node(const char *prefix, enum role role) {
    const struct event *e = &tree[role];
    if (e->state == NOT_CREATED) {
        return;
    }
    printf("  %s%s (%d) %s", prefix, role_names[role], (int)e->pid,
           state_names[e->state]);
    if (e->state == SLEEPING) {
        printf(" %ds", e->seconds);
    }
    printf("\n");
    lines_drawn++;
}

/* Record an event, then print what happened and the whole tree. */
static void update(struct event e) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        fail("clock_gettime");
    }
    double elapsed = (now.tv_sec - start_time.tv_sec)
                   + (now.tv_nsec - start_time.tv_nsec) / 1e9;

    tree[e.role] = e;

    int in_place = isatty(STDOUT_FILENO);
    if (in_place && lines_drawn > 0) {
        /* Move the cursor up over the old tree, then clear to the end. */
        printf("\033[%dA\033[J", lines_drawn);
    }

    printf("[%4.1fs] %s: %s\n", elapsed, role_names[e.role],
           state_names[e.state]);
    lines_drawn = 1;
    draw_node("", PARENT);
    draw_node("├── ", CHILD1);
    draw_node("│   └── ", GRANDCHILD1);
    draw_node("└── ", CHILD2);
    draw_node("    └── ", GRANDCHILD2);
    if (!in_place) {
        printf("\n"); /* blank line between printed trees */
    }
    fflush(stdout); /* also keeps forked copies from reprinting this */
}

/* Wait for one direct child, then mark it finished. */
static void reap(enum role role) {
    pid_t pid = tree[role].pid;
    if (waitpid(pid, NULL, 0) == -1) {
        fail("waitpid");
    }
    update((struct event){ role, FINISHED, pid, 0 });
}

/* Draw events until every writer has closed the pipe. */
static void watch_events(void) {
    struct event e;
    ssize_t n;

    while ((n = read(event_pipe[0], &e, sizeof e)) == (ssize_t)sizeof e) {
        update(e);
        if (e.state == EXITING && (e.role == CHILD1 || e.role == CHILD2)) {
            reap(e.role);
        }
    }
    if (n == -1) {
        fail("read");
    }

    /* Collect any child that stopped early because of an error. */
    for (enum role r = CHILD1; r <= CHILD2; r++) {
        if (tree[r].state != NOT_CREATED && tree[r].state != FINISHED) {
            reap(r);
        }
    }
}

int main(void) {
    if (clock_gettime(CLOCK_MONOTONIC, &start_time) == -1) {
        fail("clock_gettime");
    }
    if (pipe(event_pipe) == -1) {
        fail("pipe");
    }

    pid_t child1 = fork();
    if (child1 == -1) {
        fail("fork (Child1)");
    }
    if (child1 == 0) {
        run_child(CHILD1, GRANDCHILD1); /* never returns */
    }

    pid_t child2 = fork();
    if (child2 == 0) {
        run_child(CHILD2, GRANDCHILD2); /* never returns */
    }
    if (child2 == -1) {
        perror("fork (Child2)"); /* keep going: Child1 is already running */
    }

    /* The parent only reads. If it kept the write end open, read() would
     * never see the end of the pipe and the program would hang. */
    if (close(event_pipe[1]) == -1) {
        fail("close");
    }

    update((struct event){ PARENT, WAITING, getpid(), 0 });
    update((struct event){ CHILD1, CREATED, child1, 0 });
    if (child2 != -1) {
        update((struct event){ CHILD2, CREATED, child2, 0 });
    }

    watch_events();

    if (child2 == -1) {
        return EXIT_FAILURE;
    }
    printf("I am the Parent process and my pid is %d. "
           "Both my children finished their execution.\n", (int)getpid());
    return EXIT_SUCCESS;
}

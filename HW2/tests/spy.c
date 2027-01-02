/*
 * Test helper, loaded into hw2 with LD_PRELOAD. It replaces fork() and wait()
 * with versions that call the real ones, and it can:
 *
 *   - record each successful call in the file named by SPY_LOG
 *       fork <caller pid> <new pid>
 *       wait <caller pid> <finished pid>
 *   - force one call to fail, chosen by SPY_FAIL=<call>:<level>:<nth>
 *       level 0 is the parent, level 1 is a child
 *       "fork:0:2" fails the parent's second fork()
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int level = 0; /* goes up by one in each new generation */
static int fork_calls = 0;
static int wait_calls = 0;

static void record(const char *call, pid_t pid) {
    const char *path = getenv("SPY_LOG");
    if (path == NULL) {
        return;
    }
    char line[64];
    int length = snprintf(line, sizeof line, "%s %d %d\n", call, (int)getpid(), (int)pid);
    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (fd == -1 || write(fd, line, length) != length) {
        _exit(99); /* an incomplete log would make the tests misleading */
    }
    close(fd);
}

static int should_fail(const char *call, int nth) {
    const char *rule = getenv("SPY_FAIL");
    char current[32];
    snprintf(current, sizeof current, "%s:%d:%d", call, level, nth);
    return rule != NULL && strcmp(rule, current) == 0;
}

pid_t fork(void) {
    if (should_fail("fork", ++fork_calls)) {
        errno = EAGAIN;
        return -1;
    }
    pid_t (*real_fork)(void) = (pid_t (*)(void))dlsym(RTLD_NEXT, "fork");
    pid_t pid = real_fork();
    if (pid == 0) {
        level++;
        fork_calls = 0;
        wait_calls = 0;
    } else if (pid > 0) {
        record("fork", pid);
    }
    return pid;
}

pid_t wait(int *status) {
    if (should_fail("wait", ++wait_calls)) {
        errno = ECHILD;
        return -1;
    }
    pid_t (*real_wait)(int *) = (pid_t (*)(int *))dlsym(RTLD_NEXT, "wait");
    pid_t pid = real_wait(status);
    if (pid > 0) {
        record("wait", pid);
    }
    return pid;
}

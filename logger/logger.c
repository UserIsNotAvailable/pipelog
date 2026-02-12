#include <errno.h>
#include <fcntl.h>
#include <linux/limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "error_handler.h"
#include "pipelog.h"

static char log_path[LOGGER_PATH_LEN];

static const int NUM_LEVELS = LEVEL_COUNT;

static const char *rand_level(void) {
    return LEVELS[random() % NUM_LEVELS];
}

static const char *MESSAGES[] = {
    "System initialized successfully",
    "Database connection established",
    "Cache miss, fetching from storage",
    "Request processed",
    "Memory allocation failed",
    "Disk space running low",
    "Network timeout occurred",
    "Invalid user credentials",
    "Configuration loaded",
    "Service started on port 8080",
    "Authentication successful",
    "Task completed",
    "File not found",
    "Permission denied",
    "Connection refused",
    "Buffer overflow detected",
    "Deadlock detected",
    "Resource temporarily unavailable",
    "Operation timed out",
    "Segmentation fault"
};

#define NUM_MSGS (sizeof(MESSAGES) / sizeof(MESSAGES[0]))

static const char *rand_msg(void) {
    return MESSAGES[random() % NUM_MSGS];
}

static void signal_handler(int sig) {
    unlink(log_path);
    _exit(0);
}

static void exit_handler(void) {
    unlink(log_path);
}

int main(void) {
    srandom((unsigned int) (time(NULL) ^ (unsigned int) getpid()));

    CHK_EXP(signal(SIGPIPE, SIG_IGN), SIG_DFL);
    long pid = (long) getpid();

    snprintf(log_path, sizeof(log_path), LOGGER_PATH_TEMPLATE, pid);
    unlink(log_path);
    if (0 > mkfifo(log_path, S_IRUSR | S_IWUSR | S_IWGRP)
        && EEXIST != errno) {
        errExitEN(errno, "mkfifo");
    }

    CHK_EXP(signal(SIGINT, signal_handler), SIG_DFL);
    CHK_EXP(signal(SIGTERM, signal_handler), SIG_DFL);
    CHK(atexit(exit_handler));

    int aggregator_fd;
    CHK(aggregator_fd = open(AGGREGATOR_PATH, O_WRONLY, S_IRWXU));
    CHK(write(aggregator_fd, &pid, sizeof(pid)));
    CHK(close(aggregator_fd));

    int logger_fd;
    CHK(logger_fd = open(log_path, O_WRONLY, S_IRWXU));

    long count = 0;
    for (;;) {
        char buf[PIPE_BUF];
        int len = snprintf(buf, sizeof(buf), "[%ld] [%d] [%s] %s\n",
                           time(NULL), getpid(), rand_level(), rand_msg());

        ssize_t written = 0;
        while (written < len) {
            ssize_t n = write(logger_fd, buf + written, len - written);
            if (0 > n) {
                if (EPIPE == errno) {
                    fprintf(stderr, "[Logger %d] Aggregator closed\n", getpid());
                    goto done;
                }
                if (EINTR != errno)
                    errExitEN(errno, "write");
                continue;
            }
            written += n;
        }

        if (0 == ++count % 100)
            fprintf(stderr, "[Logger %d] Sent %ld logs\n", getpid(), count);

        usleep((random() % 10 + 1) * 1000);
    }

done:
    close(logger_fd);
    return 0;
}

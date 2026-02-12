#include <errno.h>
#include <fcntl.h>
#include <linux/limits.h>
#include <signal.h>
#include <sys/epoll.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "error_handler.h"
#include "pipelog.h"

#define MAX_EVENTS 1024

static void signal_handler(int sig) {
    unlink(AGGREGATOR_PATH);
    _exit(0);
}

static void exit_handler(void) {
    unlink(AGGREGATOR_PATH);
}

int main(void) {
    CHK_EXP(signal(SIGPIPE, SIG_IGN), SIG_DFL);

    if (0 > mkfifo(AGGREGATOR_PATH, S_IRUSR | S_IWUSR | S_IWGRP)
        && EEXIST != errno) {
        errExitEN(errno, "mkfifo");
    }

    int aggregator_fd;
    CHK(aggregator_fd = open(AGGREGATOR_PATH, O_RDONLY | O_NONBLOCK));

    CHK_EXP(signal(SIGINT, signal_handler), SIG_DFL);
    CHK_EXP(signal(SIGTERM, signal_handler), SIG_DFL);
    CHK(atexit(exit_handler));

    int epoll_fd;
    CHK(epoll_fd = epoll_create1(EPOLL_CLOEXEC));

    struct epoll_event ev, evs[MAX_EVENTS];
    ev.events = EPOLLIN | EPOLLET;
    ev.data.fd = aggregator_fd;

    CHK(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, aggregator_fd, &ev));

    for (;;) {
        int nfds;
        CHK(nfds = epoll_wait(epoll_fd, evs, MAX_EVENTS, -1));

        for (int i = 0; i < nfds; ++i) {
            if (evs[i].data.fd == aggregator_fd) {
                long logger_pid;
                ssize_t n;
                while (0 < (n = read(aggregator_fd, &logger_pid, sizeof(logger_pid)))) {
                    char log_path[LOGGER_PATH_LEN] = {0};
                    snprintf(log_path, sizeof(log_path), LOGGER_PATH_TEMPLATE, logger_pid);

                    int logger_fd;
                    CHK(logger_fd = open(log_path, O_RDONLY | O_NONBLOCK, S_IRWXU));

                    ev.events = EPOLLIN | EPOLLRDHUP | EPOLLET;
                    ev.data.fd = logger_fd;
                    CHK(epoll_ctl(epoll_fd, EPOLL_CTL_ADD, logger_fd, &ev));
                }

                if (0 == n)
                    continue;

                if (0 > n) {
                    if (EAGAIN == errno || EWOULDBLOCK == errno)
                        continue;

                    errExitEN(errno, "read");
                }
            } else {
                int logger_fd = evs[i].data.fd;

                if (EPOLLIN & evs[i].events) {
                    /* Forward logger data to stdout */
                    char buf[PIPE_BUF];
                    ssize_t r;
                    while (0 < (r = read(logger_fd, buf, sizeof(buf)))) {
                        ssize_t written = 0;
                        while (written < r) {
                            ssize_t w = write(STDOUT_FILENO, buf + written, r - written);
                            if (0 > w) {
                                if (EINTR == errno)
                                    continue;
                                if (EPIPE == errno)
                                    _exit(0);
                                errExitEN(errno, "write");
                            }
                            written += w;
                        }
                    }

                    if (0 > r && EAGAIN != errno && EWOULDBLOCK != errno)
                        errExitEN(errno, "read");
                }

                if (EPOLLRDHUP & evs[i].events) {
                    CHK(epoll_ctl(epoll_fd, EPOLL_CTL_DEL, logger_fd, NULL));
                    CHK(close(logger_fd));
                }
            }
        }
    }
}

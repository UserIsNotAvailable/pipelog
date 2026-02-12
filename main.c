#include <errno.h>
#include <unistd.h>

#include "error_handler.h"

int main(void) {
    int fd[2];
    CHK(pipe(fd));

    pid_t pid;
    CHK(pid = fork());
    if (0 > pid)
        errExitEN(errno, "fork");

    if (0 == pid) {
        CHK(close(fd[1]));
        CHK(dup2(fd[0], STDIN_FILENO));
        CHK(close(fd[0]));
        execv("./filter/filter", (char *[]){"filter", NULL});
        errExitEN(errno, "execv filter");
    }

    CHK(close(fd[0]));
    sleep(1);

    CHK(pid = fork());
    if (0 > pid)
        errExitEN(errno, "fork");

    if (0 == pid) {
        CHK(dup2(fd[1], STDOUT_FILENO));
        CHK(close(fd[1]));
        execv("./aggregator/aggregator", (char *[]){"aggregator", NULL});
        errExitEN(errno, "execv aggregator");
    }

    CHK(close(fd[1]));
    sleep(1);

    execv("./logger/logger", (char *[]){"logger", NULL});
    errExitEN(errno, "execv logger");
}

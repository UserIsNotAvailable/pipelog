#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "error_handler.h"
#include "pipelog.h"

#define BUF_SIZE 4096

static const char *TARGETS[] = {
    STR_ERROR,
    STR_FATAL
};

static const int NUM_TARGETS = sizeof(TARGETS) / sizeof(TARGETS[0]);

int main(void) {
    CHK_EXP(signal(SIGPIPE, SIG_IGN), SIG_DFL);

    char *line;
    int line_max;
    if (LINE_MAX >= BUF_SIZE) {
        line_max = BUF_SIZE;
    } else {
        long limit = sysconf(_SC_LINE_MAX);
        line_max = (limit < 0 || limit > BUF_SIZE) ? BUF_SIZE : (int) limit;
    }

    line = malloc(line_max + 1);
    if (NULL == line)
        errExitEN(errno, "malloc");

    while (fgets(line, line_max + 1, stdin)) {
        bool matched = false;
        for (int i = 0; i < NUM_TARGETS && !matched; ++i)
            matched = (NULL != strstr(line, TARGETS[i]));

        if (!matched)
            continue;

        size_t len = strlen(line);
        ssize_t written = 0;
        while (written < len) {
            ssize_t w = write(STDOUT_FILENO, line + written, len - written);
            if (0 > w) {
                if (EINTR == errno)
                    continue;
                if (EPIPE == errno)
                    break;
                errExitEN(errno, "write");
            }
            written += w;
        }
        if (written < len)
            break;
    }

    free(line);
    return 0;
}

#pragma once
/*===========================================================================
 * Error Handling Macros
 *===========================================================================*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define errExit(msg)                                 \
    do {                                             \
        fprintf(stderr, "[%s:%d] %s: %s\n",          \
            __FILE__, __LINE__, msg, strerror(errno)); \
        exit(EXIT_FAILURE);                          \
    } while (0)

#define errExitEN(err, msg)                          \
    do {                                             \
        fprintf(stderr, "[%s:%d] %s: %s\n",          \
            __FILE__, __LINE__, msg, strerror(err)); \
        exit(EXIT_FAILURE);                          \
    } while (0)

#define fatal(msg)                                   \
    do {                                             \
        fprintf(stderr, "[%s:%d] %s\n",              \
            __FILE__, __LINE__, msg);                \
        exit(EXIT_FAILURE);                          \
    } while (0)

/*---------------------------------------------------------------------------
 * 系统调用检查
 *---------------------------------------------------------------------------*/
#define CHK(call)                                    \
    do { if (0 > (call)) errExit(#call); } while (0)

#define CHK_EXP(call, expect)                        \
    do { if ((call) != (expect)) errExit(#call); } while (0)


/*---------------------------------------------------------------------------
 * pthread 检查
 *---------------------------------------------------------------------------*/
#define PTHCHK(call)                                 \
    do {                                             \
        int ret_ = (call);                           \
        if (ret_ != 0 && ret_ != PTHREAD_BARRIER_SERIAL_THREAD) \
            errExitEN(ret_, #call);                  \
    } while (0)

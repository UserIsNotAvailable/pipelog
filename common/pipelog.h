#pragma once

#define LOGGER_PATH_TEMPLATE "/tmp/log.%ld"
#define LOGGER_PATH_LEN (sizeof(LOGGER_PATH_TEMPLATE) + 20)

#define AGGREGATOR_PATH "/tmp/aggregator"

// 字符串宏定义
#define STR_DEBUG "DEBUG"
#define STR_INFO  "INFO"
#define STR_WARN  "WARN"
#define STR_ERROR "ERROR"
#define STR_FATAL "FATAL"

// enum + 宏组合
enum {
    LEVEL_DEBUG = 0,
#define LEVEL_DEBUG LEVEL_DEBUG
    LEVEL_INFO,
#define LEVEL_INFO LEVEL_INFO
    LEVEL_WARN,
#define LEVEL_WARN LEVEL_WARN
    LEVEL_ERROR,
#define LEVEL_ERROR LEVEL_ERROR
    LEVEL_FATAL,
#define LEVEL_FATAL LEVEL_FATAL
    LEVEL_COUNT
};

static const char *LEVELS[] = {
    [LEVEL_DEBUG] = STR_DEBUG,
    [LEVEL_INFO] = STR_INFO,
    [LEVEL_WARN] = STR_WARN,
    [LEVEL_ERROR] = STR_ERROR,
    [LEVEL_FATAL] = STR_FATAL
};

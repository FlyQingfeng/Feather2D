//
// Created by Administrator on 2026/2/19.
//

#ifndef FEATHER2D_LOGGER_H
#define FEATHER2D_LOGGER_H
#include "FeatherTypes.h"

namespace Feather2D {
    void setTraceLogLevel(int level);
    void logMessage(int level, const char *format, ...);
}

// ============ 日志封装 ============
#ifdef FEATHER2D_DEBUG
    #define FEATHER2D_LOG_DEBUG(msg, ...) ::Feather2D::logMessage(LOG_DEBUG, "[Feather2D] " msg, ##__VA_ARGS__)
    #define FEATHER2D_LOG_INFO(msg, ...)  ::Feather2D::logMessage(LOG_INFO, "[Feather2D] " msg, ##__VA_ARGS__)
#else
    #define FEATHER2D_LOG_DEBUG(msg, ...)  // Release 模式不输出调试日志
    #define FEATHER2D_LOG_INFO(msg, ...)  ::Feather2D::logMessage(LOG_INFO, "[Feather2D] " msg, ##__VA_ARGS__)
#endif

#define FEATHER2D_LOG_WARNING(msg, ...) ::Feather2D::logMessage(LOG_WARNING, "[Feather2D] " msg, ##__VA_ARGS__)
#define FEATHER2D_LOG_ERROR(msg, ...)   ::Feather2D::logMessage(LOG_ERROR, "[Feather2D] " msg, ##__VA_ARGS__)

#endif //FEATHER2D_LOGGER_H
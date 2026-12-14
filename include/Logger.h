//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_LOGGER_H
#define SUPERMARIOPROJECT_LOGGER_H
#include "raylib.h"
// ============ 日志封装 ============
#ifdef ENGINE_DEBUG
    #define ENGINE_LOG_DEBUG(msg, ...) TraceLog(LOG_DEBUG, "[Engine] " msg, ##__VA_ARGS__)
    #define ENGINE_LOG_INFO(msg, ...)  TraceLog(LOG_INFO, "[Engine] " msg, ##__VA_ARGS__)
#else
    #define ENGINE_LOG_DEBUG(msg, ...)  // Release 模式不输出调试日志
    #define ENGINE_LOG_INFO(msg, ...)  TraceLog(LOG_INFO, "[Engine] " msg, ##__VA_ARGS__)
#endif

#define ENGINE_LOG_WARNING(msg, ...) TraceLog(LOG_WARNING, "[Engine] " msg, ##__VA_ARGS__)
#define ENGINE_LOG_ERROR(msg, ...)   TraceLog(LOG_ERROR, "[Engine] " msg, ##__VA_ARGS__)

#endif //SUPERMARIOPROJECT_LOGGER_H
//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_DEFTYPE_H
#define SUPERMARIOPROJECT_DEFTYPE_H
#include <memory>


template<typename T>
using Ref = std::shared_ptr<T>;

template<typename T>
using Ptr = std::unique_ptr<T>;


// ============ 参数计数宏 ============
#define COUNT_ARGS_MAX_10(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, N, ...) N
#define COUNT_ARGS_IMPL(...) COUNT_ARGS_MAX_10(__VA_ARGS__, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1)
#define COUNT_ARGS(...) COUNT_ARGS_IMPL(__VA_ARGS__, unused_arg)

// ============ 宏拼接工具 ============
#define CONCAT_IMPL(x, y) x##y
#define CONCAT(x, y) CONCAT_IMPL(x, y)



#endif //SUPERMARIOPROJECT_DEFTYPE_H
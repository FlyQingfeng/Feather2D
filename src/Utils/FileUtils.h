#ifndef FEATHER2D_FILEUTILS_H
#define FEATHER2D_FILEUTILS_H

#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <vector>

#include "cJSON.h"

namespace Feather2D {

    class FileUtils {
    public:
        static std::string ApplicationDirectory();
        // 打开文件
        static std::ifstream OpenRead(const std::string& path);
        static std::ofstream OpenWrite(const std::string& path);

        // 检查文件
        static bool Exists(const std::string& path);
        static bool IsEmpty(const std::string& path);
        static std::uintmax_t GetSize(const std::string& path);

        // 读取内容
        static std::string ReadAllText(const std::string& path);
        static std::vector<std::string> ReadAllLines(const std::string& path);

        // 写入内容
        static bool WriteAllText(const std::string& path, const std::string& content);
        static bool AppendText(const std::string& path, const std::string& content);

        // JSON 支持
        static cJSON* LoadJSON(const std::string& path);
        static bool SaveJSON(const std::string& path, cJSON* root, bool formatted = true);

        // 路径工具
        // 将 UTF-8 字符串路径转换为 std::filesystem::path（替代已弃用的 u8path）
        static std::filesystem::path ToPath(const std::string& path);
        static std::string GetDirectoryName(const std::string& path);
        static std::string GetFileName(const std::string& path);
        static std::string GetExtension(const std::string& path);
        static std::string Combine(const std::string& path1, const std::string& path2);
    };

} // namespace Feather2D

#endif

#include "Utils/FileUtils.h"
#include "Feather2D.h"
#include <filesystem>

namespace Feather2D {

std::ifstream FileUtils::OpenRead(const std::string& path) {
    // 使用 filesystem 处理中文路径
    return std::ifstream(std::filesystem::u8path(path));
}

std::ofstream FileUtils::OpenWrite(const std::string& path) {
    return std::ofstream(std::filesystem::u8path(path));
}

bool FileUtils::Exists(const std::string& path) {
    return std::filesystem::exists(std::filesystem::u8path(path));
}

bool FileUtils::IsEmpty(const std::string& path) {
    if (!Exists(path)) return true;
    return std::filesystem::file_size(std::filesystem::u8path(path)) == 0;
}

std::uintmax_t FileUtils::GetSize(const std::string& path) {
    if (!Exists(path)) return 0;
    return std::filesystem::file_size(std::filesystem::u8path(path));
}

std::string FileUtils::ReadAllText(const std::string& path) {
    if (!Exists(path)) {
        FEATHER2D_LOG_ERROR("文件不存在：%s", path.c_str());
        return std::string();
    }
    
    std::ifstream file = OpenRead(path);
    if (!file.is_open()) {
        FEATHER2D_LOG_ERROR("无法打开文件：%s", path.c_str());
        return std::string();
    }
    
    // 高效读取全部内容
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string result = buffer.str();
    
    file.close();
    
    FEATHER2D_LOG_DEBUG("读取文件：%s (%zu 字节)", path.c_str(), result.size());
    return result;
}

std::vector<std::string> FileUtils::ReadAllLines(const std::string& path) {
    std::vector<std::string> lines;
    
    if (!Exists(path)) {
        FEATHER2D_LOG_ERROR("文件不存在：%s", path.c_str());
        return lines;
    }
    
    std::ifstream file = OpenRead(path);
    if (!file.is_open()) {
        FEATHER2D_LOG_ERROR("无法打开文件：%s", path.c_str());
        return lines;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    
    file.close();
    FEATHER2D_LOG_DEBUG("读取文件行数：%zu", lines.size());
    return lines;
}

bool FileUtils::WriteAllText(const std::string& path, const std::string& content) {
    // 确保目录存在
    std::filesystem::path fsPath = std::filesystem::u8path(path);
    if (fsPath.has_parent_path()) {
        std::filesystem::create_directories(fsPath.parent_path());
    }
    
    std::ofstream file = OpenWrite(path);
    if (!file.is_open()) {
        FEATHER2D_LOG_ERROR("无法创建文件：%s", path.c_str());
        return false;
    }
    
    file << content;
    file.close();
    
    FEATHER2D_LOG_INFO("写入文件：%s", path.c_str());
    return true;
}

bool FileUtils::AppendText(const std::string& path, const std::string& content) {
    std::ofstream file = OpenWrite(path);
    if (!file.is_open()) {
        return false;
    }
    
    file.seekp(0, std::ios::end);  // 移动到文件末尾
    file << content;
    file.close();
    
    return true;
}

cJSON* FileUtils::LoadJSON(const std::string& path) {
    std::string content = ReadAllText(path);
    if (content.empty()) {
        FEATHER2D_LOG_ERROR("JSON 文件为空或读取失败： %s", path.c_str());
        return nullptr;
    }
    
    cJSON* root = cJSON_Parse(content.c_str());
    if (!root) {
        FEATHER2D_LOG_ERROR("JSON 解析失败： %s", path.c_str());
        return nullptr;
    }
    
    FEATHER2D_LOG_DEBUG("JSON 加载成功： %s \n %s", path.c_str(),content.c_str());
    return root;
}

bool FileUtils::SaveJSON(const std::string& path, cJSON* root, bool formatted) {
    if (!root) {
        FEATHER2D_LOG_ERROR("JSON 根节点为空 ");
        return false;
    }
    
    char* jsonStr = formatted ? cJSON_Print(root) : cJSON_PrintUnformatted(root);
    if (!jsonStr) {
        FEATHER2D_LOG_ERROR("JSON 序列化失败 ");
        return false;
    }
    
    bool success = WriteAllText(path, std::string(jsonStr));
    cJSON_free(jsonStr);
    
    return success;
}

std::string FileUtils::GetDirectoryName(const std::string& path) {
    return std::filesystem::u8path(path).parent_path().string();
}

std::string FileUtils::GetFileName(const std::string& path) {
    return std::filesystem::u8path(path).filename().string();
}

std::string FileUtils::GetExtension(const std::string& path) {
    return std::filesystem::u8path(path).extension().string();
}

std::string FileUtils::Combine(const std::string& path1, const std::string& path2) {
    return (std::filesystem::u8path(path1) / path2).string();
}

} // namespace Feather2D
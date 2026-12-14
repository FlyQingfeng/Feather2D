#include "ResourceManager.h"

#include <filesystem>

#include "Logger.h"

namespace Feather2D {

ResourceManager &ResourceManager::Instance() {
    static ResourceManager instance;
    return instance;
}

std::string ResourceManager::NormalizePath(const std::string &path) {
    std::string normalized = path;
    for (char &c : normalized) {
        if (c == '\\')
            c = '/';
    }
    return std::filesystem::path(normalized).lexically_normal().generic_string();
}

namespace {
std::shared_ptr<Texture2D> wrapTexture(Texture2D texture) {
    return std::shared_ptr<Texture2D>(new Texture2D(texture), [](Texture2D *tex) {
        if (tex) {
            if (tex->id != 0)
                ::UnloadTexture(*tex);
            delete tex;
        }
    });
}

std::shared_ptr<Font> wrapFont(Font font) {
    return std::shared_ptr<Font>(new Font(font), [](Font *f) {
        if (f) {
            if (f->texture.id != 0)
                ::UnloadFont(*f);
            delete f;
        }
    });
}
} // namespace

std::shared_ptr<Texture2D> ResourceManager::LoadTexture(const std::string &path) {
    const std::string key = NormalizePath(path);
    return textures_.Get(key, [](const std::string &file) -> std::shared_ptr<Texture2D> {
        Texture2D texture = ::LoadTexture(file.c_str());
        if (texture.id == 0) {
            FEATHER2D_LOG_ERROR("无法加载纹理：%s", file.c_str());
            return nullptr;
        }
        return wrapTexture(texture);
    });
}

std::shared_ptr<Font> ResourceManager::LoadFont(const std::string &path, int fontSize) {
    const std::string key = NormalizePath(path) + "#" + std::to_string(fontSize);
    return fonts_.Get(key, [fontSize](const std::string &compositeKey) -> std::shared_ptr<Font> {
        const std::size_t split = compositeKey.rfind('#');
        const std::string file = compositeKey.substr(0, split);
        Font font = ::LoadFontEx(file.c_str(), fontSize, nullptr, 0);
        if (font.texture.id == 0) {
            FEATHER2D_LOG_ERROR("无法加载字体：%s", file.c_str());
            return nullptr;
        }
        return wrapFont(font);
    });
}

std::shared_ptr<Texture2D> ResourceManager::ReloadTexture(const std::string &path) {
    const std::string key = NormalizePath(path);
    auto existing = textures_.Find(key);
    if (!existing)
        return LoadTexture(path);
    Texture2D texture = ::LoadTexture(key.c_str());
    if (texture.id == 0) {
        FEATHER2D_LOG_ERROR("无法重新加载纹理：%s", key.c_str());
        return existing;
    }
    if (existing->id != 0)
        ::UnloadTexture(*existing);
    *existing = texture;
    return existing;
}

std::shared_ptr<Font> ResourceManager::ReloadFont(const std::string &path, int fontSize) {
    const std::string key = NormalizePath(path) + "#" + std::to_string(fontSize);
    auto existing = fonts_.Find(key);
    const std::size_t split = key.rfind('#');
    const std::string file = key.substr(0, split);
    if (!existing)
        return LoadFont(path, fontSize);
    Font font = ::LoadFontEx(file.c_str(), fontSize, nullptr, 0);
    if (font.texture.id == 0) {
        FEATHER2D_LOG_ERROR("无法重新加载字体：%s", file.c_str());
        return existing;
    }
    if (existing->texture.id != 0)
        ::UnloadFont(*existing);
    *existing = font;
    return existing;
}

void ResourceManager::Prune() {
    textures_.Prune();
    fonts_.Prune();
}

void ResourceManager::UnloadAll() {
    textures_.Clear();
    fonts_.Clear();
}

void ResourceManager::ResetStats() {
    textures_.ResetStats();
    fonts_.ResetStats();
}

} // namespace Feather2D

#include "ResourceManager.h"
#include "raylib.h"

#include <filesystem>
#include <functional>
#include <set>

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

int ResourceManager::ReadCodepoint(const char *utf8, int &bytes) {
    return ::GetCodepoint(utf8, &bytes);
}

bool ResourceManager::HasGlyph(const Font &font, int codepoint) {
    return font.glyphs && font.glyphCount > 0 &&
           font.glyphs[::GetGlyphIndex(font, codepoint)].value == codepoint;
}

std::vector<int> ResourceManager::CollectCodepoints(const std::string &utf8Text) {
    std::set<int> codepoints;
    for (int c = 32; c <= 126; ++c)
        codepoints.insert(c);
    for (std::size_t i = 0; i < utf8Text.size();) {
        const unsigned char c = static_cast<unsigned char>(utf8Text[i]);
        int codepoint = 0;
        std::size_t length = 1;
        if (c == '\n' || c == '\r' || c == '\t') {
            ++i;
            continue;
        } else if ((c & 0x80u) == 0) {
            codepoint = c;
            length = 1;
        } else if ((c & 0xE0u) == 0xC0u && i + 1 < utf8Text.size()) {
            codepoint = ((c & 0x1Fu) << 6) |
                        (static_cast<unsigned char>(utf8Text[i + 1]) & 0x3Fu);
            length = 2;
        } else if ((c & 0xF0u) == 0xE0u && i + 2 < utf8Text.size()) {
            codepoint = ((c & 0x0Fu) << 12) |
                        ((static_cast<unsigned char>(utf8Text[i + 1]) & 0x3Fu) << 6) |
                        (static_cast<unsigned char>(utf8Text[i + 2]) & 0x3Fu);
            length = 3;
        } else if ((c & 0xF8u) == 0xF0u && i + 3 < utf8Text.size()) {
            codepoint = ((c & 0x07u) << 18) |
                        ((static_cast<unsigned char>(utf8Text[i + 1]) & 0x3Fu) << 12) |
                        ((static_cast<unsigned char>(utf8Text[i + 2]) & 0x3Fu) << 6) |
                        (static_cast<unsigned char>(utf8Text[i + 3]) & 0x3Fu);
            length = 4;
        }
        if (codepoint > 0)
            codepoints.insert(codepoint);
        i += length;
    }
    return std::vector<int>(codepoints.begin(), codepoints.end());
}

std::shared_ptr<Font> ResourceManager::LoadFontForText(const std::string &path, int fontSize,
                                                       const std::string &glyphText) {
    const std::string normalized = NormalizePath(path);
    const std::vector<int> codepoints = CollectCodepoints(glyphText);
    const std::size_t hash = std::hash<std::string>{}(glyphText);
    const std::string key = normalized + "#" + std::to_string(fontSize) + "#glyphs:" +
                            std::to_string(codepoints.size()) + ":" + std::to_string(hash);
    return fonts_.Get(key, [normalized, fontSize,
                            codepoints](const std::string &) -> std::shared_ptr<Font> {
        std::vector<int> mutableCodepoints = codepoints;
        Font font{};
        // raylib 4.2 does not dispatch .ttc by extension. Its TTF loader
        // can read the first face from the same bytes.
        if (normalized.ends_with(".ttc") || normalized.ends_with(".TTC")) {
            unsigned bytes = 0;
            if (auto *data = ::LoadFileData(normalized.c_str(), &bytes)) {
                font = ::LoadFontFromMemory(".ttf", data, static_cast<int>(bytes), fontSize,
                                            mutableCodepoints.data(), static_cast<int>(mutableCodepoints.size()));
                ::UnloadFileData(data);
            }
        } else {
            font = ::LoadFontEx(normalized.c_str(), fontSize, mutableCodepoints.data(),
                                static_cast<int>(mutableCodepoints.size()));
        }
        if (font.texture.id == 0 || font.texture.id == ::GetFontDefault().texture.id) {
            FEATHER2D_LOG_ERROR("无法加载字体：%s", normalized.c_str());
            return nullptr;
        }
        return wrapFont(font);
    });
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

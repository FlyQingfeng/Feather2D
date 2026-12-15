//
// Central texture/font loader with path-based ref-counted caching.
//

#ifndef FEATHER2D_RESOURCEMANAGER_H
#define FEATHER2D_RESOURCEMANAGER_H

#include <memory>
#include <string>
#include <vector>

#include "FeatherTypes.h"
#include "Resource/ResourceCache.h"

namespace Feather2D {

    class ResourceManager {
    public:
        static ResourceManager &Instance();
        ResourceManager() = default;

        // Returns a cached resource while a caller still holds the shared_ptr.
        // The underlying raylib object is unloaded when the last handle is released.
        std::shared_ptr<Texture2D> LoadTexture(const std::string &path);
        std::shared_ptr<Font> LoadFont(const std::string &path, int fontSize = 32);
        // Loads a font containing ASCII plus every UTF-8 codepoint in glyphText.
        std::shared_ptr<Font> LoadFontForText(const std::string &path, int fontSize,
                                              const std::string &glyphText);
        // Extracts unique UTF-8 codepoints (always includes printable ASCII).
        static std::vector<int> CollectCodepoints(const std::string &utf8Text);
        static int ReadCodepoint(const char *utf8, int &bytes);
        static bool HasGlyph(const Font &font, int codepoint);

        // Hot reload: reloads from disk and updates the existing cached object
        // in place so all current shared_ptr holders see the new data. If the
        // resource is not cached yet this behaves like Load*(). On load failure
        // the previous resource is kept and returned.
        std::shared_ptr<Texture2D> ReloadTexture(const std::string &path);
        std::shared_ptr<Font> ReloadFont(const std::string &path, int fontSize = 32);

        // Removes expired cache entries so a later Load* re-reads from disk.
        void Prune();
        // Clears cache lookup tables. Live shared_ptr handles still own their
        // resources and unload them when released.
        void UnloadAll();
        void ResetStats();

        std::size_t TextureCacheSize() const { return textures_.EntryCount(); }
        std::size_t FontCacheSize() const { return fonts_.EntryCount(); }
        std::size_t HitCount() const { return textures_.HitCount() + fonts_.HitCount(); }
        std::size_t MissCount() const { return textures_.MissCount() + fonts_.MissCount(); }

        static std::string NormalizePath(const std::string &path);

    private:
        ResourceCache<Texture2D> textures_;
        ResourceCache<Font> fonts_;
    };

} // namespace Feather2D

#endif // FEATHER2D_RESOURCEMANAGER_H

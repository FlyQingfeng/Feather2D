//
// Generic 2D tile map with JSON loading, collision queries and tileset rendering.
//

#ifndef FEATHER2D_TILEMAP_H
#define FEATHER2D_TILEMAP_H

#include <string>
#include <unordered_set>
#include <vector>

#include "FeatherTypes.h"
#include "cJSON.h"

namespace Feather2D {

    constexpr int kEmptyTile = 0;

    struct TileLayer {
        std::string name;
        std::vector<int> tiles;
        bool visible = true;
        bool collide = true;
    };

    class TileMap {
    public:
        TileMap() = default;

        // JSON layout:
        // { "width": 10, "height": 6, "tileWidth": 32, "tileHeight": 32,
        //   "tileset": { "tileWidth": 16, "tileHeight": 16, "columns": 4 },
        //   "solidTiles": [1, 2],
        //   "layers": [ { "name": "ground", "visible": true, "collide": true,
        //                 "data": [1, 0, ...] } ] }
        // Tile ids are >= 0 (0 = empty); tileset source cells are 1-based row-major.
        bool loadFromJSONFile(const std::string &path);
        bool loadFromJSON(const cJSON *root);
        void clear();

        int getWidth() const { return width_; }
        int getHeight() const { return height_; }
        float getTileWidth() const { return tileWidth_; }
        float getTileHeight() const { return tileHeight_; }
        int getTilesetTileWidth() const { return tilesetTileWidth_; }
        int getTilesetTileHeight() const { return tilesetTileHeight_; }
        int getTilesetColumns() const { return tilesetColumns_; }

        int getLayerCount() const { return static_cast<int>(layers_.size()); }
        const TileLayer *getLayer(int index) const;
        TileLayer *getLayer(int index);
        const TileLayer *findLayer(const std::string &name) const;
        int getLayerIndex(const std::string &name) const;
        int addLayer(const std::string &name, bool visible = true, bool collide = true);

        bool isValidTile(int tileX, int tileY) const;
        int getTile(int layerIndex, int tileX, int tileY) const;
        bool setTile(int layerIndex, int tileX, int tileY, int tileId);

        void setSolidTile(int tileId, bool solid = true);
        bool isSolidTile(int tileId) const;
        bool isSolidAt(int tileX, int tileY) const;
        bool isSolidAtWorld(float worldX, float worldY) const;

        Vector2 tileToWorld(int tileX, int tileY) const;
        Rectangle tileRect(int tileX, int tileY) const;
        void worldToTile(float worldX, float worldY, int &outX, int &outY) const;
        bool rectangleCollides(Rectangle worldRect) const;

        // Draws visible layers. World tile size is tileWidth x tileHeight.
        void render(const Texture2D &tileset, Rectangle viewRect, Color tint = WHITE) const;
        void render(const Texture2D &tileset, Color tint = WHITE) const;

    private:
        Rectangle sourceForTile(int tileId) const;

        int width_ = 0;
        int height_ = 0;
        float tileWidth_ = 32.0f;
        float tileHeight_ = 32.0f;
        int tilesetTileWidth_ = 16;
        int tilesetTileHeight_ = 16;
        int tilesetColumns_ = 1;
        std::unordered_set<int> solidTiles_;
        std::vector<TileLayer> layers_;
    };

} // namespace Feather2D

#endif // FEATHER2D_TILEMAP_H

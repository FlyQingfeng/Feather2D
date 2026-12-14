#include "TileMap.h"

#include <algorithm>
#include <cmath>

#include "Graphics/Renderer.h"
#include "Utils/FileUtils.h"

namespace Feather2D {

namespace {
float numberField(const cJSON *object, const char *key, float fallback) {
    const cJSON *item = cJSON_GetObjectItem(object, key);
    return cJSON_IsNumber(item) ? static_cast<float>(item->valuedouble) : fallback;
}

bool boolField(const cJSON *object, const char *key, bool fallback) {
    const cJSON *item = cJSON_GetObjectItem(object, key);
    return cJSON_IsBool(item) ? cJSON_IsTrue(item) : fallback;
}
} // namespace

bool TileMap::loadFromJSONFile(const std::string &path) {
    cJSON *root = FileUtils::LoadJSON(path);
    if (!root)
        return false;
    const bool ok = loadFromJSON(root);
    cJSON_Delete(root);
    return ok;
}

bool TileMap::loadFromJSON(const cJSON *root) {
    if (!cJSON_IsObject(root))
        return false;

    const cJSON *widthJson = cJSON_GetObjectItem(root, "width");
    const cJSON *heightJson = cJSON_GetObjectItem(root, "height");
    if (!cJSON_IsNumber(widthJson) || !cJSON_IsNumber(heightJson))
        return false;
    const int width = static_cast<int>(widthJson->valuedouble);
    const int height = static_cast<int>(heightJson->valuedouble);
    const float tileWidth = numberField(root, "tileWidth", 0.0f);
    const float tileHeight = numberField(root, "tileHeight", 0.0f);
    if (width <= 0 || height <= 0 || !(tileWidth > 0.0f) || !(tileHeight > 0.0f))
        return false;

    int tilesetTileWidth = static_cast<int>(tileWidth);
    int tilesetTileHeight = static_cast<int>(tileHeight);
    int tilesetColumns = 1;
    const cJSON *tileset = cJSON_GetObjectItem(root, "tileset");
    if (cJSON_IsObject(tileset)) {
        tilesetTileWidth = static_cast<int>(numberField(tileset, "tileWidth", tileWidth));
        tilesetTileHeight = static_cast<int>(numberField(tileset, "tileHeight", tileHeight));
        tilesetColumns = static_cast<int>(numberField(tileset, "columns", 1));
        if (tilesetTileWidth <= 0 || tilesetTileHeight <= 0 || tilesetColumns <= 0)
            return false;
    } else if (tileset != nullptr) {
        return false;
    }

    std::unordered_set<int> solidTiles;
    const cJSON *solidJson = cJSON_GetObjectItem(root, "solidTiles");
    if (solidJson != nullptr) {
        if (!cJSON_IsArray(solidJson))
            return false;
        const cJSON *item = nullptr;
        cJSON_ArrayForEach(item, solidJson) {
            if (!cJSON_IsNumber(item) || item->valuedouble < 0)
                return false;
            solidTiles.insert(static_cast<int>(item->valuedouble));
        }
    }

    const cJSON *layersJson = cJSON_GetObjectItem(root, "layers");
    if (!cJSON_IsArray(layersJson))
        return false;
    std::vector<TileLayer> layers;
    int layerIndex = 0;
    const cJSON *layerJson = nullptr;
    cJSON_ArrayForEach(layerJson, layersJson) {
        if (!cJSON_IsObject(layerJson))
            return false;
        TileLayer layer;
        const cJSON *nameJson = cJSON_GetObjectItem(layerJson, "name");
        layer.name = (cJSON_IsString(nameJson) && nameJson->valuestring)
                         ? nameJson->valuestring
                         : ("layer_" + std::to_string(layerIndex));
        layer.visible = boolField(layerJson, "visible", true);
        layer.collide = boolField(layerJson, "collide", true);
        const cJSON *data = cJSON_GetObjectItem(layerJson, "data");
        if (!cJSON_IsArray(data) || cJSON_GetArraySize(data) != width * height)
            return false;
        layer.tiles.reserve(static_cast<std::size_t>(width * height));
        const cJSON *tile = nullptr;
        cJSON_ArrayForEach(tile, data) {
            if (!cJSON_IsNumber(tile) || tile->valuedouble < 0)
                return false;
            layer.tiles.push_back(static_cast<int>(tile->valuedouble));
        }
        layers.push_back(std::move(layer));
        ++layerIndex;
    }
    if (layers.empty())
        return false;

    width_ = width;
    height_ = height;
    tileWidth_ = tileWidth;
    tileHeight_ = tileHeight;
    tilesetTileWidth_ = tilesetTileWidth;
    tilesetTileHeight_ = tilesetTileHeight;
    tilesetColumns_ = tilesetColumns;
    solidTiles_ = std::move(solidTiles);
    layers_ = std::move(layers);
    return true;
}

void TileMap::clear() {
    width_ = 0;
    height_ = 0;
    layers_.clear();
    solidTiles_.clear();
}

const TileLayer *TileMap::getLayer(int index) const {
    if (index < 0 || index >= static_cast<int>(layers_.size()))
        return nullptr;
    return &layers_[static_cast<std::size_t>(index)];
}

TileLayer *TileMap::getLayer(int index) {
    if (index < 0 || index >= static_cast<int>(layers_.size()))
        return nullptr;
    return &layers_[static_cast<std::size_t>(index)];
}

const TileLayer *TileMap::findLayer(const std::string &name) const {
    for (const auto &layer : layers_) {
        if (layer.name == name)
            return &layer;
    }
    return nullptr;
}

int TileMap::getLayerIndex(const std::string &name) const {
    for (std::size_t i = 0; i < layers_.size(); ++i) {
        if (layers_[i].name == name)
            return static_cast<int>(i);
    }
    return -1;
}

int TileMap::addLayer(const std::string &name, bool visible, bool collide) {
    if (width_ <= 0 || height_ <= 0)
        return -1;
    TileLayer layer;
    layer.name = name;
    layer.visible = visible;
    layer.collide = collide;
    layer.tiles.assign(static_cast<std::size_t>(width_ * height_), kEmptyTile);
    layers_.push_back(std::move(layer));
    return static_cast<int>(layers_.size()) - 1;
}

bool TileMap::isValidTile(int tileX, int tileY) const {
    return tileX >= 0 && tileY >= 0 && tileX < width_ && tileY < height_;
}

int TileMap::getTile(int layerIndex, int tileX, int tileY) const {
    const TileLayer *layer = getLayer(layerIndex);
    if (!layer || !isValidTile(tileX, tileY))
        return kEmptyTile;
    return layer->tiles[static_cast<std::size_t>(tileY * width_ + tileX)];
}

bool TileMap::setTile(int layerIndex, int tileX, int tileY, int tileId) {
    TileLayer *layer = getLayer(layerIndex);
    if (!layer || !isValidTile(tileX, tileY) || tileId < 0)
        return false;
    layer->tiles[static_cast<std::size_t>(tileY * width_ + tileX)] = tileId;
    return true;
}

void TileMap::setSolidTile(int tileId, bool solid) {
    if (solid)
        solidTiles_.insert(tileId);
    else
        solidTiles_.erase(tileId);
}

bool TileMap::isSolidTile(int tileId) const {
    return solidTiles_.find(tileId) != solidTiles_.end();
}

bool TileMap::isSolidAt(int tileX, int tileY) const {
    if (!isValidTile(tileX, tileY))
        return false;
    const std::size_t index = static_cast<std::size_t>(tileY * width_ + tileX);
    for (const auto &layer : layers_) {
        if (!layer.collide)
            continue;
        if (isSolidTile(layer.tiles[index]))
            return true;
    }
    return false;
}

bool TileMap::isSolidAtWorld(float worldX, float worldY) const {
    if (!(tileWidth_ > 0.0f) || !(tileHeight_ > 0.0f))
        return false;
    int tx = 0;
    int ty = 0;
    worldToTile(worldX, worldY, tx, ty);
    return isSolidAt(tx, ty);
}

Vector2 TileMap::tileToWorld(int tileX, int tileY) const {
    return {static_cast<float>(tileX) * tileWidth_, static_cast<float>(tileY) * tileHeight_};
}

Rectangle TileMap::tileRect(int tileX, int tileY) const {
    const Vector2 pos = tileToWorld(tileX, tileY);
    return {pos.x, pos.y, tileWidth_, tileHeight_};
}

void TileMap::worldToTile(float worldX, float worldY, int &outX, int &outY) const {
    outX = tileWidth_ > 0.0f ? static_cast<int>(std::floor(worldX / tileWidth_)) : 0;
    outY = tileHeight_ > 0.0f ? static_cast<int>(std::floor(worldY / tileHeight_)) : 0;
}

bool TileMap::rectangleCollides(Rectangle worldRect) const {
    if (!(worldRect.width > 0.0f) || !(worldRect.height > 0.0f) ||
        !(tileWidth_ > 0.0f) || !(tileHeight_ > 0.0f))
        return false;
    const float eps = 1e-4f;
    const int minX = static_cast<int>(std::floor(worldRect.x / tileWidth_));
    const int minY = static_cast<int>(std::floor(worldRect.y / tileHeight_));
    const int maxX = static_cast<int>(
        std::floor((worldRect.x + worldRect.width - eps) / tileWidth_));
    const int maxY = static_cast<int>(
        std::floor((worldRect.y + worldRect.height - eps) / tileHeight_));
    const int clampedMinX = std::max(0, minX);
    const int clampedMinY = std::max(0, minY);
    const int clampedMaxX = std::min(width_ - 1, std::max(minX, maxX));
    const int clampedMaxY = std::min(height_ - 1, std::max(minY, maxY));
    for (int y = clampedMinY; y <= clampedMaxY; ++y) {
        for (int x = clampedMinX; x <= clampedMaxX; ++x) {
            if (isSolidAt(x, y))
                return true;
        }
    }
    return false;
}

Rectangle TileMap::sourceForTile(int tileId) const {
    if (tileId <= 0 || tilesetColumns_ <= 0)
        return {0, 0, 0, 0};
    const int index = tileId - 1;
    const int col = index % tilesetColumns_;
    const int row = index / tilesetColumns_;
    return {static_cast<float>(col * tilesetTileWidth_),
            static_cast<float>(row * tilesetTileHeight_),
            static_cast<float>(tilesetTileWidth_),
            static_cast<float>(tilesetTileHeight_)};
}

void TileMap::render(const Texture2D &tileset, Rectangle viewRect, Color tint) const {
    if (tileset.id == 0 || width_ <= 0 || height_ <= 0 || !(tileWidth_ > 0.0f) ||
        !(tileHeight_ > 0.0f) || !(viewRect.width > 0.0f) || !(viewRect.height > 0.0f))
        return;
    const int minX = std::clamp(
        static_cast<int>(std::floor(viewRect.x / tileWidth_)), 0, width_ - 1);
    const int minY = std::clamp(
        static_cast<int>(std::floor(viewRect.y / tileHeight_)), 0, height_ - 1);
    const int maxX = std::clamp(
        static_cast<int>(std::floor((viewRect.x + viewRect.width) / tileWidth_)), 0, width_ - 1);
    const int maxY = std::clamp(
        static_cast<int>(std::floor((viewRect.y + viewRect.height) / tileHeight_)), 0, height_ - 1);

    for (const auto &layer : layers_) {
        if (!layer.visible)
            continue;
        for (int y = minY; y <= maxY; ++y) {
            for (int x = minX; x <= maxX; ++x) {
                const int id = layer.tiles[static_cast<std::size_t>(y * width_ + x)];
                if (id <= 0)
                    continue;
                const Rectangle source = sourceForTile(id);
                if (source.width <= 0.0f || source.height <= 0.0f)
                    continue;
                Renderer::DrawTexturePro(tileset, source,
                                         {static_cast<float>(x) * tileWidth_,
                                          static_cast<float>(y) * tileHeight_, tileWidth_,
                                          tileHeight_},
                                         {0, 0}, 0.0f, tint);
            }
        }
    }
}

void TileMap::render(const Texture2D &tileset, Color tint) const {
    render(tileset,
           {0.0f, 0.0f, static_cast<float>(width_) * tileWidth_,
            static_cast<float>(height_) * tileHeight_},
           tint);
}

} // namespace Feather2D

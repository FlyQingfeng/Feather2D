#include "SpriteRenderer.h"

#include "Actor/GameObject.h"
#include "Animation/Animator.h"
#include "Graphics/Renderer.h"
#include "Resource/ResourceManager.h"

namespace Feather2D {

bool SpriteRenderer::setTexture(const std::string &path) {
    auto texture = ResourceManager::Instance().LoadTexture(path);
    if (!texture)
        return false;
    texture_ = std::move(texture);
    texturePath_ = path;
    return true;
}

bool SpriteRenderer::loadFromJSON(const cJSON *json) {
    if (!cJSON_IsObject(json))
        return false;
    bool ok = true;
    const cJSON *textureJson = cJSON_GetObjectItem(json, "texture");
    if (cJSON_IsString(textureJson) && textureJson->valuestring &&
        *textureJson->valuestring) {
        if (!setTexture(textureJson->valuestring))
            ok = false;
    }

    const cJSON *sourceJson = cJSON_GetObjectItem(json, "source");
    if (cJSON_IsArray(sourceJson) && cJSON_GetArraySize(sourceJson) >= 4) {
        float values[4] = {0, 0, 0, 0};
        for (int i = 0; i < 4; ++i) {
            const cJSON *item = cJSON_GetArrayItem(sourceJson, i);
            if (!cJSON_IsNumber(item))
                return false;
            values[i] = static_cast<float>(item->valuedouble);
        }
        sourceRect_ = {values[0], values[1], values[2], values[3]};
    }

    const cJSON *originJson = cJSON_GetObjectItem(json, "origin");
    if (cJSON_IsArray(originJson) && cJSON_GetArraySize(originJson) >= 2) {
        const cJSON *x = cJSON_GetArrayItem(originJson, 0);
        const cJSON *y = cJSON_GetArrayItem(originJson, 1);
        if (cJSON_IsNumber(x) && cJSON_IsNumber(y))
            origin_ = {static_cast<float>(x->valuedouble), static_cast<float>(y->valuedouble)};
    }

    const cJSON *tintJson = cJSON_GetObjectItem(json, "tint");
    if (cJSON_IsArray(tintJson) && cJSON_GetArraySize(tintJson) >= 3) {
        int channels[4] = {255, 255, 255, 255};
        const int count = cJSON_GetArraySize(tintJson) < 4 ? cJSON_GetArraySize(tintJson) : 4;
        for (int i = 0; i < count; ++i) {
            const cJSON *item = cJSON_GetArrayItem(tintJson, i);
            if (!cJSON_IsNumber(item))
                return false;
            const int value = static_cast<int>(item->valuedouble);
            channels[i] = value < 0 ? 0 : (value > 255 ? 255 : value);
        }
        tint_ = {static_cast<unsigned char>(channels[0]),
                 static_cast<unsigned char>(channels[1]),
                 static_cast<unsigned char>(channels[2]),
                 static_cast<unsigned char>(channels[3])};
    }

    const cJSON *flipXJson = cJSON_GetObjectItem(json, "flipX");
    if (cJSON_IsBool(flipXJson))
        flipX_ = cJSON_IsTrue(flipXJson);
    const cJSON *flipYJson = cJSON_GetObjectItem(json, "flipY");
    if (cJSON_IsBool(flipYJson))
        flipY_ = cJSON_IsTrue(flipYJson);
    return ok;
}

cJSON *SpriteRenderer::saveToJSON() const {
    cJSON *json = cJSON_CreateObject();
    if (!texturePath_.empty())
        cJSON_AddStringToObject(json, "texture", texturePath_.c_str());
    if (sourceRect_.width > 0.0f || sourceRect_.height > 0.0f ||
        sourceRect_.x != 0.0f || sourceRect_.y != 0.0f) {
        cJSON *source = cJSON_CreateArray();
        for (float value : {sourceRect_.x, sourceRect_.y, sourceRect_.width,
                            sourceRect_.height}) {
            cJSON_AddItemToArray(source, cJSON_CreateNumber(value));
        }
        cJSON_AddItemToObject(json, "source", source);
    }
    if (origin_.x != 0.0f || origin_.y != 0.0f) {
        cJSON *origin = cJSON_CreateArray();
        cJSON_AddItemToArray(origin, cJSON_CreateNumber(origin_.x));
        cJSON_AddItemToArray(origin, cJSON_CreateNumber(origin_.y));
        cJSON_AddItemToObject(json, "origin", origin);
    }
    cJSON *tint = cJSON_CreateArray();
    for (int channel : {static_cast<int>(tint_.r), static_cast<int>(tint_.g),
                        static_cast<int>(tint_.b), static_cast<int>(tint_.a)}) {
        cJSON_AddItemToArray(tint, cJSON_CreateNumber(channel));
    }
    cJSON_AddItemToObject(json, "tint", tint);
    cJSON_AddBoolToObject(json, "flipX", flipX_);
    cJSON_AddBoolToObject(json, "flipY", flipY_);
    return json;
}

Rectangle SpriteRenderer::getCurrentSourceRect() const {
    Rectangle source{0, 0, 0, 0};
    if (sourceRect_.width > 0.0f && sourceRect_.height > 0.0f) {
        source = sourceRect_;
    } else if (owner_) {
        if (auto *animator = owner_->getComponent<Animator>()) {
            const Rectangle frame = animator->getCurrentFrameRect();
            if (frame.width > 0.0f && frame.height > 0.0f)
                source = frame;
        }
    }
    if ((source.width <= 0.0f || source.height <= 0.0f) && texture_ &&
        texture_->width > 0 && texture_->height > 0) {
        source = {0.0f, 0.0f, static_cast<float>(texture_->width),
                  static_cast<float>(texture_->height)};
    }
    if (flipX_)
        source.width = -source.width;
    if (flipY_)
        source.height = -source.height;
    return source;
}

Rectangle SpriteRenderer::getDestinationRect() const {
    return owner_ ? owner_->getBounds() : Rectangle{0, 0, 0, 0};
}

void SpriteRenderer::render() {
    if (!owner_ || !texture_ || texture_->id == 0)
        return;
    const Rectangle source = getCurrentSourceRect();
    if (source.width == 0.0f || source.height == 0.0f)
        return;
    Renderer::DrawTexturePro(*texture_, source, getDestinationRect(), origin_,
                             owner_->getRotation(), tint_);
}

} // namespace Feather2D

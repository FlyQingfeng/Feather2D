//
// Sprite renderer component: draws a texture into the owner's bounds and can
// automatically use the current frame of an attached Animator.
//

#ifndef FEATHER2D_SPRITERENDERER_H
#define FEATHER2D_SPRITERENDERER_H

#include <memory>
#include <string>

#include "Component/Component.h"
#include "FeatherTypes.h"

namespace Feather2D {

    class SpriteRenderer : public Component {
        DECLARE_COMPONENT_CLASS(SpriteRenderer)
    public:
        void update(float) override {}
        bool loadFromJSON(const cJSON *json) override;
        cJSON *saveToJSON() const override;

        void setTexture(std::shared_ptr<Texture2D> texture) {
            texture_ = std::move(texture);
            texturePath_.clear();
        }
        bool setTexture(const std::string &path);
        const std::shared_ptr<Texture2D> &getTexture() const { return texture_; }
        const std::string &getTexturePath() const { return texturePath_; }

        // Manual source rectangle. If width/height are <= 0 the renderer falls
        // back to the attached Animator's current frame, then the full texture.
        void setSourceRect(Rectangle source) { sourceRect_ = source; }
        void clearSourceRect() { sourceRect_ = {0, 0, 0, 0}; }
        Rectangle getSourceRect() const { return sourceRect_; }

        void setOrigin(Vector2 origin) { origin_ = origin; }
        Vector2 getOrigin() const { return origin_; }
        void setTint(Color tint) { tint_ = tint; }
        Color getTint() const { return tint_; }
        void setFlipX(bool flip) { flipX_ = flip; }
        bool isFlipX() const { return flipX_; }
        void setFlipY(bool flip) { flipY_ = flip; }
        bool isFlipY() const { return flipY_; }

        // Source rectangle used for rendering, including flip flags.
        Rectangle getCurrentSourceRect() const;
        Rectangle getDestinationRect() const;

        void render() override;

    private:
        std::shared_ptr<Texture2D> texture_;
        std::string texturePath_;
        Rectangle sourceRect_{0, 0, 0, 0};
        Vector2 origin_{0, 0};
        Color tint_{255, 255, 255, 255};
        bool flipX_ = false;
        bool flipY_ = false;
    };

} // namespace Feather2D

#endif // FEATHER2D_SPRITERENDERER_H

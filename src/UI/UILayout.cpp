#include "UILayout.h"

#include <algorithm>

namespace Feather2D {

std::vector<Rectangle> UILayout::Row(Rectangle area, int count, float spacing) {
    std::vector<Rectangle> result;
    if (count <= 0)
        return result;
    const float totalSpacing = spacing * static_cast<float>(std::max(0, count - 1));
    const float cellWidth =
        std::max(0.0f, (area.width - totalSpacing) / static_cast<float>(count));
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const float x = area.x + static_cast<float>(i) * (cellWidth + spacing);
        result.push_back({x, area.y, cellWidth, area.height});
    }
    return result;
}

std::vector<Rectangle> UILayout::Column(Rectangle area, int count, float spacing) {
    std::vector<Rectangle> result;
    if (count <= 0)
        return result;
    const float totalSpacing = spacing * static_cast<float>(std::max(0, count - 1));
    const float cellHeight =
        std::max(0.0f, (area.height - totalSpacing) / static_cast<float>(count));
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const float y = area.y + static_cast<float>(i) * (cellHeight + spacing);
        result.push_back({area.x, y, area.width, cellHeight});
    }
    return result;
}

std::vector<Rectangle> UILayout::Grid(Rectangle area, int columns, int count,
                                      Vector2 spacing) {
    std::vector<Rectangle> result;
    if (columns <= 0 || count <= 0)
        return result;
    const int rows = (count + columns - 1) / columns;
    const float cellWidth =
        std::max(0.0f, (area.width - spacing.x * static_cast<float>(columns - 1)) /
                           static_cast<float>(columns));
    const float cellHeight =
        std::max(0.0f, (area.height - spacing.y * static_cast<float>(rows - 1)) /
                           static_cast<float>(rows));
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const int row = i / columns;
        const int col = i % columns;
        result.push_back({area.x + static_cast<float>(col) * (cellWidth + spacing.x),
                          area.y + static_cast<float>(row) * (cellHeight + spacing.y),
                          cellWidth, cellHeight});
    }
    return result;
}

std::vector<Rectangle> UILayout::CenteredRow(float centerX, float y, float itemWidth,
                                             float itemHeight, int count, float spacing) {
    std::vector<Rectangle> result;
    if (count <= 0)
        return result;
    const float totalWidth = static_cast<float>(count) * itemWidth +
                             static_cast<float>(std::max(0, count - 1)) * spacing;
    float x = centerX - totalWidth * 0.5f;
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        result.push_back({x, y, itemWidth, itemHeight});
        x += itemWidth + spacing;
    }
    return result;
}

Rectangle UILayout::CenterIn(Rectangle outer, float width, float height) {
    return {outer.x + (outer.width - width) * 0.5f,
            outer.y + (outer.height - height) * 0.5f, width, height};
}

} // namespace Feather2D

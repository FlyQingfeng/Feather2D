//
// Simple rectangle layout helpers for UI and card/grid arrangement.
//

#ifndef FEATHER2D_UILAYOUT_H
#define FEATHER2D_UILAYOUT_H

#include <vector>

#include "FeatherTypes.h"

namespace Feather2D {

    class UILayout {
    public:
        // Divides area.width evenly into count cells separated by spacing.
        static std::vector<Rectangle> Row(Rectangle area, int count, float spacing = 0.0f);
        // Divides area.height evenly into count cells separated by spacing.
        static std::vector<Rectangle> Column(Rectangle area, int count, float spacing = 0.0f);
        // Arranges count equal-sized cells in a grid with fixed column count.
        static std::vector<Rectangle> Grid(Rectangle area, int columns, int count,
                                           Vector2 spacing = {0, 0});
        // Fixed-size items laid out horizontally and centered around centerX.
        static std::vector<Rectangle> CenteredRow(float centerX, float y, float itemWidth,
                                                  float itemHeight, int count, float spacing);
        static Rectangle CenterIn(Rectangle outer, float width, float height);
    };

} // namespace Feather2D

#endif // FEATHER2D_UILAYOUT_H

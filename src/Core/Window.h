#pragma once

#include "FeatherTypes.h"
#include <optional>

namespace Feather2D {

struct MonitorInfo {
    int index;
    int x, y;
    int width, height;
};

// Size and center a window while preserving its requested aspect ratio.
// Margins are the total space reserved for borders and desktop UI.
struct MonitorFit {
    int minWidth, minHeight;
    int marginX = 0, marginY = 0;
};

struct WindowConfig {
    bool resizable = false;
    bool msaa4x = false;
    bool hidden = false;
    std::optional<KeyboardKey> exitKey = KEY_ESCAPE; // nullopt lets the game handle Escape.
    std::optional<MonitorFit> fit = std::nullopt;
};

namespace Window {
    MonitorInfo currentMonitor();
    bool isFocused();
    void *nativeHandle();
    void setCursor(int cursor);
    bool runsWhenMinimized();
    void setRunWhenMinimized(bool enabled);
}

double getTime();
int getFPS();

} // namespace Feather2D

#pragma once

// Share the backend's ABI for value types without exporting its global API.
#define FEATHER2D_RAYLIB_TYPES_ONLY
#include "include/raylib.h"
#undef FEATHER2D_RAYLIB_TYPES_ONLY

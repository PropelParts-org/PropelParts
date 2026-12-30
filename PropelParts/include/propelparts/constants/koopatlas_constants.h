#pragma once
#include <types.h>

/// @file

/// @addtogroup constants
/// @{

#define ALPHA_DOODAD_INC 3 ///< The amount to increment the alpha of doodad layers each frame.

#define ALPHA_DOODAD_LOCKED 0 ///< The alpha of locked doodad layers.

#define ALPHA_DOODAD_UNLOCKED 255 ///< The alpha of unlocked doodad layers.

#define ALPHA_TILE_INC 3 ///< The amount to increment the alpha of tile layers each frame.

#define ALPHA_TILE_LOCKED 0 ///< The alpha of locked tile layers.

#define ALPHA_TILE_UNLOCKED 255 ///< The alpha of unlocked tile layers.

// Controls which global lighting files will be loaded
// by the lighting engine across all maps
#define GLOBAL_LIGHT_ARC "Env_world"

#define GLOBAL_LIGHT_NAME "light/W8.blight"

#define GLOBAL_LTMAP_NAME "light/W8.blmap"

#define GLOBAL_RES_ANM_SCN "MainSelect"

/// @}

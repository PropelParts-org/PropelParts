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

// For camera zoom, higher values are further zoomed out.

#define CAMERA_ZOOM_DEFAULT 2.8f ///< The default zoom of the camera.

#define CAMERA_ZOOM_WARP_ZONE 3.4f ///< The zoom of the camera on the Warp Zone map.

#define CAMERA_PAN_ZOOM_MIN 2.0f ///< The minimum possible zoom when panning the camera.

#define CAMERA_PAN_ZOOM_MAX 4.5f ///< The maximum possible zoom when panning the camera.

#define CAMERA_POS_WARP_ZONE 2040.0f, -1460.0f ///< The locked position of the camera on the Warp Zone map.

// Controls which global lighting files will be loaded
// by the lighting engine across all maps
#define GLOBAL_LIGHT_ARC "Env_world"

#define GLOBAL_LIGHT_NAME "light/W8.blight"

#define GLOBAL_LTMAP_NAME "light/W8.blmap"

#define GLOBAL_RES_ANM_SCN "MainSelect"

#define WARP_ZONE_MAP_NAME "/Maps/WSEL.kpbin" ///< The name of the Warp Zone map. Enables specific behavior for the map.

/// @}

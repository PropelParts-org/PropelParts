#pragma once

// Defines for Koopatlas-specific features
// TODO: Sort into "groups", apply alphabetical order per-group

// Allows unlocked (red) course nodes to play their color
// animation from the retail World Maps
#define ANIMATE_LEVEL_NODES

// Rotates level nodes 90 degrees counter-clockwise
// This makes them consistent with the retail World Maps
#define ADJUST_LEVEL_NODE_ANGLE

// Toggles whether the select cursors will be visible
// in the Shop menu or not.
//#define DISPLAY_SHOP_CURSOR

// Enables the retail-styled shop layout
//#define RETAIL_STYLE_SHOP

// Enables various debugging features:
// * Press (-) to clear the current level node
// * Press (A) to clear ALL levels
// * Hold (-), (+), and (+) during map loading to be placed on path node 0
//#define ENABLE_DEBUG_MODE

// Hides the HUD stars for Newer's "Cutland" map
// (any world with a LevelInfo world ID of 15)
#define CUTLAND_STAR_OVERRIDE

// Enables the various changes made for Newer: Falling Leaf
// TODO: Fully implement this (some completion messages need to be added to BMG and stuff)
//#define ENABLE_FALLING_LEAF_CHANGES

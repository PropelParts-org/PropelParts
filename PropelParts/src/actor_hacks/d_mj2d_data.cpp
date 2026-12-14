#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <game/bases/d_mj2d_data.hpp>
#include <string.h>

// Set default Koopatlas world info
// This data will automatically be replaced with the proper info upon map load
kmBranchDefCpp(0x800CE100, NULL, void, dMj2dGame_c *this_) {    
    memset(this_->mWorldName, 0, 32);
    // TODO: Consider if this should be translatable?
    // It is just a dummy string the user should never see...
    memcpy(this_->mWorldName, "No World Info Set!", 32);

    GXColor white = {0xFF, 0xFF, 0xFF, 0xFF};
    this_->mFileTextColors[0] = white;
    this_->mFileTextColors[1] = white;

    GXColor fileBgColors[2] = {{0x77, 0x08, 0x08, 0xFF}, {0xEF, 0x28, 0x28, 0xFF}};
    this_->mFileBackColors[0] = fileBgColors[0];
    this_->mFileBackColors[1] = fileBgColors[1];

    this_->mHudTextColors[0] = white;
    this_->mHudTextColors[1] = white;

    this_->mHudHue = 0;
    this_->mHudSat = 76;
    this_->mHudLight = -10;

    this_->mTrackID = 0;
    this_->mWorldID = 0;

    // TODO: This would be used for the "New File"
    // titlescreen, find a way to dehardcode this
    this_->mTitleWorldNo = WORLD_1;
    this_->mTitleLevelNo = STAGE_TITLE;

    // ID 0 triggers an info update when the map loads
    this_->mWorldDefKeyID = 0;
}
#endif

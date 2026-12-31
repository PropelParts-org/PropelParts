#pragma once
#include <propelparts/game_config.h>
#include <types.h>

#ifdef KOOPATLAS_ENABLED

namespace dKpLib {
    // Returns the total number of collected Star Coins in every level
    int getTotalCollectionCoin();

    // Returns the number of Star Coins that haven't been spent at a shop
    int getUnspentCollectionCoin();

    // Outputs a combined 'X-X' course ID in `dest`
    void getNewerStyleCourseID(int world, int level, wchar_t *dest);

    // Returns a pressed direction based on the value passed
    int getPressedDir(int buttons);
    
    // Resets the current course data
    void resetCourseData();

    // Resets the unlocked path/node arrays
    void resetUnlockData();

    // Returns a sound ID for Player 1
    ulong getPlayerSe(char *suffix);

    // Applies shadow effect to all PictureFont icons in a given string
    void setShadowString(wchar_t *str);

    // Current course
    extern u8 mCurrWorld;
    extern u8 mCurrLevel;
    extern bool mIsCourse;

    // Enabled if a save prompt will occur after this level
    extern bool mDoSavePrompt;

    // Various checks for completion messages
    extern bool mIsFinishCoins;
    extern bool mIsFinishExits;
    extern bool mIsFinishWorld;

    extern bool mIsFinishAlmostAllCoins;

    extern bool mIsFinishAllCoins;
    extern bool mIsFinishAllExits;
    extern bool mIsFinishEverything;

    // Array representing all paths in the map,
    // storing data for each unlocked path
    extern u8 *mPathUnlockData;

    // Array representing all nodes in the map,
    // storing data for each unlocked node
    extern u8 *mNodeUnlockData;

    // Last level ID list for each world (non-zero indexed)
    // Index into this with the LevelInfo section ID
    extern int sc_lastCourse[];

    // Newer-styled level icon picture table
    extern const wchar_t *sc_coursePic[];
};
#endif

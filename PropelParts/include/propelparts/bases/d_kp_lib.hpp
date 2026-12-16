#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED

namespace dKpLib {
    // Returns the total number of collected Star Coins in every level
    int getTotalCollectionCoin();

    // Returns the number of Star Coins that haven't been spent at a shop
    int getUnspentCollectionCoin();

    // Outputs a combined 'X-X' course ID in `dest`
    void getNewerStyleCourseID(int world, int level, wchar_t *dest);

    // Last level ID list for each world (non-zero indexed)
    // Index into this with the LevelInfo section ID
    extern int sc_lastCourse[];

    // Newer-styled level icon picture table
    extern const wchar_t *sc_coursePic[];
};
#endif

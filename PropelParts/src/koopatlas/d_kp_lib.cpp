#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_lib.hpp>
#include <game/bases/d_save_mng.hpp>

namespace dKpLib {
    int getTotalCollectionCoin() {
        dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
        int coinNum = 0;

        for (int w = 0; w < WORLD_COUNT; w++) {
            for (int l = 0; l < STAGE_COUNT; l++) {
                u32 conds = save->getCourseDataFlag(w, l);

                if (conds & dMj2dGame_c::COIN1_COLLECTED) {
                    coinNum++;
                }

                if (conds & dMj2dGame_c::COIN2_COLLECTED) {
                    coinNum++;
                }

                if (conds & dMj2dGame_c::COIN3_COLLECTED) {
                    coinNum++;
                }
            }
        }

        return coinNum;
    }

    int getUnspentCollectionCoin() {
        dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);
        return getTotalCollectionCoin() - save->mSpentCollectionCoin;
    }

    void getNewerStyleCourseID(int world, int level, wchar_t *dest) {
        dest[0] = (world >= 10) ? (world - 10 + 'A') : (world + '0');
        dest[1] = '-';
        if (level >= 20) {
            wcscpy(&dest[2], sc_coursePic[level - 20]);
        } else if (level >= 10) {
            dest[2] = '1';
            dest[3] = ('0' - 10) + level;
            dest[4] = 0;
        } else {
            dest[2] = '0' + level;
            dest[3] = 0;
        }
    }

    int sc_lastCourse[] = {
        -1,
        27,
        27,
        27,
        27,
        27,
        27,
        27,
        25,
        10,
        24,
        24,
        21,
        24,
        3
    };

    const wchar_t *sc_coursePic[] = {
        // 0-19 are handled by code
        // To insert a PictureFont character:
        // \x0B\x0FYY\xZZZZ
        // F is the font ID, YY is the character code, ZZZZ is ignored
        L"A",                     // 20, Alt level
        L"\x0B\x0148\xBEEF",      // 21, Tower
        L"\x0B\x0148\xBEEF" L"2", // 22, Tower 2
        L"\x0B\x012E\xBEEF",      // 23, Castle
        L"\x0B\x012F\xBEEF",      // 24, Fortress
        L"\x0B\x013D\xBEEF",      // 25, Final Castle
        L"\x0B\x014D\xBEEF",      // 26, Train
        L"\x0B\x0132\xBEEF",      // 27, Airship
        L"Palace",                // 28, Palace [Unused]
        L"\x0B\x0147\xBEEF",      // 29, Yoshi's House
        L"\x0B\x014E\xBEEF" L"1", // 30, Key 1 [Unused]
        L"\x0B\x014E\xBEEF" L"2", // 31, Key 2 [Unused]
        L"\x0B\x014E\xBEEF" L"3", // 32, Key 3 [Unused]
        L"\x0B\x014E\xBEEF" L"4", // 33, Key 4 [Unused]
        L"\x0B\x014E\xBEEF" L"5", // 34, Key 5 [Unused]
        L"\x0B\x014E\xBEEF" L"6", // 35, Key 6 [Unused]
        L"\x0B\x0138\xBEEF",      // 36, Music House
        L"\x0B\x0133\xBEEF",      // 37, Shop
        L"\x0B\x0139\xBEEF",      // 38, Challenge House
        L"\x0B\x0151\xBEEF",      // 39, Red Switch Palace
        L"\x0B\x0152\xBEEF",      // 40, Blue Switch Palace
        L"\x0B\x0153\xBEEF",      // 41, Yellow Switch Palace
        L"\x0B\x0154\xBEEF",      // 42, Green Switch Palace
    };
};
#endif

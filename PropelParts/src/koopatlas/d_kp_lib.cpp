#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_kp_lib.hpp>
#include <game/bases/d_save_mng.hpp>
#include <game/mLib/m_pad.hpp>
#include <constants/sound_list.h>

#include <game/bases/d_a_player_manager.hpp>
#include <game/snd/snd_audio_mgr.hpp>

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

    int getPressedDir(int buttons) {
        if (buttons & WPAD_BUTTON_UP) {
            return 0;
        } else if (buttons & WPAD_BUTTON_DOWN) {
            return 1;
        } else if (buttons & WPAD_BUTTON_RIGHT) {
            return 2;
        } else if (buttons & WPAD_BUTTON_LEFT) {
            return 3;
        }

        return -1;
    }

    void resetCourseData() {
        mDoSavePrompt = false;
        mIsCourse = false;

        mIsFinishCoins = false;
        mIsFinishExits = false;
        mIsFinishWorld = false;

        mIsFinishAlmostAllCoins = false;

        mIsFinishAllCoins = false;
        mIsFinishAllExits = false;
        mIsFinishEverything = false;
    }

    void resetUnlockData() {
        if (dKpLib::mPathUnlockData) {
            delete[] dKpLib::mPathUnlockData;
            dKpLib::mPathUnlockData = nullptr;
        }

        if (dKpLib::mNodeUnlockData) {
            delete[] dKpLib::mNodeUnlockData;
            dKpLib::mNodeUnlockData = nullptr;
        }
    }

    ulong getPlayerSe(char *suffix) {
        static const char *sc_sndPlyGroup[] = {
            "MA", "LU", "KO", "KO2"
        };

        int playerType = daPyMng_c::mPlayerType[0];

        // CS_COURSE_IN is empty for other players
        if (!strcmp(suffix, "CS_COURSE_IN") && (playerType != PLAYER_MARIO)) {
            strcat(suffix, "_MULTI");
        }

        // Similarly, CS_COURSE_IN_HARD is empty for the other players too
        if (!strcmp(suffix, "CS_COURSE_IN_HARD") && (playerType != PLAYER_MARIO)) {
            suffix = "CS_COURSE_IN_MULTI";
        }

        // Assemble a string
        char soundLabel[64];
        sprintf(soundLabel, "SE_VOC_%s_%s", sc_sndPlyGroup[playerType], suffix);

        // Return the matching sound ID
        return SndAudioMgr::sInstance->mpSndArc->ConvertLabelStringToSoundId(soundLabel);
    }

    void setShadowString(wchar_t *str) {
        int idx = 0;

        while (str[idx] != L'\0') {
            // 0xB is PictureFont processing tag
            if (str[idx] == 0xB) {
                // 0x200 enables the shadow behavior
                str[idx + 1] = 0x200 | (str[idx + 1] & 0xFF);
                idx += 2;
            }

            idx++;
        }
    }

    u8 mCurrWorld = 0xFF;
    u8 mCurrLevel = 0xFF;
    bool mIsCourse = false;
    bool mDoSavePrompt = false;

    bool mIsFinishCoins = false;
    bool mIsFinishExits = false;
    bool mIsFinishWorld = false;

    bool mIsFinishAlmostAllCoins = false;

    bool mIsFinishAllCoins = false;
    bool mIsFinishAllExits = false;
    bool mIsFinishEverything = false;

    extern u8 *mPathUnlockData = nullptr;
    extern u8 *mNodeUnlockData = nullptr;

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

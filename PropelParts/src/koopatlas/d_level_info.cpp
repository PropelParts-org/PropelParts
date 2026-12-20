#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <game/bases/d_dvd.hpp>
#include <game/bases/d_s_world_map_static.hpp>
#include <game/bases/d_save_mng.hpp>
#include <propelparts/bases/d_level_info.hpp>

dDvd::loader_c s_levelInfoLoader;
bool s_levelInfoLoaded = false;

dLevelInfo_c dLevelInfo_c::s_info;

// Load the LevelInfo binary at boot
kmBranchDefCpp(0x8015BCD0, NULL, bool) {
    if (s_levelInfoLoaded) {
        return true;
    }

    void *data = s_levelInfoLoader.request("/LevelInfo.bin", 0, nullptr);
    if (data != nullptr) {
        dLevelInfo_c::s_info.load(data);
        s_levelInfoLoaded = true;
        return true;
    }

    return false;
}


void dLevelInfo_c::load(void *buffer) {
    mpData = (header_s*)buffer;

    for (int sect = 0; sect < sectionCount(); sect++) {
        section_s *thisSect = getSectionByIndex(sect);

        for (int lev = 0; lev < thisSect->mLevelNum; lev++) {
            entry_s *level = &thisSect->mLevels[lev];

            // Set course type flags
            if ((level->mWorldNo < 10) && (level->mLevelNo < 42)) {
                dScWMap_c::SetCourseTypeForce(level->mWorldNo, level->mLevelNo, (dScWMap_c::CourseType_e)level->mFlags);
            }

            // Decode the names
            char *name = (char*)getNameForLevel(level);
            for (int i = 0; i < level->mNameLength + 1; i++) {
                name[i] -= 0xD0;
            }
        }
    }
}

dLevelInfo_c::entry_s *dLevelInfo_c::searchBySlot(int world, int level) {
    for (int i = 0; i < sectionCount(); i++) {
        section_s *sect = getSectionByIndex(i);

        for (int j = 0; j < sect->mLevelNum; j++) {
            entry_s *entry = &sect->mLevels[j];
            if ((entry->mWorldNo == world) && (entry->mLevelNo == level)) {
                return entry;
            }
        }
    }

    return nullptr;
}

dLevelInfo_c::entry_s *dLevelInfo_c::searchByDisplayNum(int world, int level) {
    for (int i = 0; i < sectionCount(); i++) {
        section_s *sect = getSectionByIndex(i);

        for (int j = 0; j < sect->mLevelNum; j++) {
            entry_s *entry = &sect->mLevels[j];
            if ((entry->mDisplayWorld == world) && (entry->mDisplayLevel == level)) {
                return entry;
            }
        }
    }

    return nullptr;
}

dLevelInfo_c::section_s *dLevelInfo_c::getSectionForLevel(dLevelInfo_c::entry_s *level) {
    for (int i = 0; i < sectionCount(); i++) {
        section_s *sect = getSectionByIndex(i);

        for (int j = 0; j < sect->mLevelNum; j++) {
            entry_s *entry = &sect->mLevels[j];
            if (entry == level) {
                return sect;
            }
        }
    }

    return nullptr;
}

// Update game completion flags
kmBranchDefCpp(0x801028D0, NULL, void) {
    dLevelInfo_c *li = &dLevelInfo_c::s_info;
    dMj2dGame_c *save = dSaveMng_c::m_instance->getSaveGame(-1);

    bool coinsNormal = true, exitsNormal = true;
    bool coinsW9 = true, exitsW9 = true;

    for (int i = 0; i < li->sectionCount(); i++) {
        dLevelInfo_c::section_s *sect = li->getSectionByIndex(i);

        for (int j = 0; j < sect->mLevelNum; j++) {
            dLevelInfo_c::entry_s *entry = &sect->mLevels[j];

            // Levels only
            if (!(entry->mFlags & dLevelInfo_c::HAS_STAR_COINS)) {
                continue;
            }

            u32 conds = save->getCourseDataFlag(entry->mWorldNo, entry->mLevelNo);

            if (entry->mDisplayWorld == 9) {
                if ((conds & dMj2dGame_c::COIN_MASK) != dMj2dGame_c::COIN_MASK) {
                    coinsW9 = false;
                }

                if (entry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
                    if (!(conds & dMj2dGame_c::GOAL_NORMAL)) {
                        exitsW9 = false;
                    }
                }

                if (entry->mFlags & dLevelInfo_c::GOAL_SECRET) {
                    if (!(conds & dMj2dGame_c::GOAL_SECRET)) {
                        exitsW9 = false;
                    }
                }
            } else {
                if ((conds & dMj2dGame_c::COIN_MASK) != dMj2dGame_c::COIN_MASK) {
                    coinsNormal = false;
                }

                if (entry->mFlags & dLevelInfo_c::GOAL_NORMAL) {
                    if (!(conds & dMj2dGame_c::GOAL_NORMAL)) {
                        exitsNormal = false;
                    }
                }

                if (entry->mFlags & dLevelInfo_c::GOAL_SECRET) {
                    if (!(conds & dMj2dGame_c::GOAL_SECRET)) {
                        exitsNormal = false;
                    }
                }
            }
        }
    }

    bool beatGame = save->isCourseDataFlag(7, 23, dMj2dGame_c::GOAL_NORMAL);

    save->clearGameData(0x3C); // 0x3E if checking beatGame
    //save->onGameDataFlag((beatGame ? 2 : 0));
    save->onGameDataFlag((exitsNormal ? 4 : 0));
    save->onGameDataFlag((coinsNormal ? 8 : 0));
    save->onGameDataFlag((exitsW9 ? 0x10 : 0));
    save->onGameDataFlag((coinsW9 ? 0x20 : 0));

    OSReport("Stars updated: Game beaten: %d, exits: %d, coins: %d, W9 exits: %d, W9 coins: %d\n", beatGame, exitsNormal, coinsNormal, exitsW9, coinsW9);
}
#endif

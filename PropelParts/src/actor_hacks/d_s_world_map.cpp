#include <kamek.h>
#include <propelparts/game_config.h>
#include <propelparts/bases/d_cobra_script_loader.hpp>

// Add new "manager" actors to the worldmap creation function

extern "C" bool SetupWorldmapActors(dBase_c *);

bool SetupWorldmapActors_Ext(dBase_c *this_) {
    // Create original managers
    SetupWorldmapActors(this_);

    // New managers
    // Cobra Script loader
    dCobraScriptLoader_c::m_instance = (dCobraScriptLoader_c *)fBase_c::createChild(fProfile::COBRA_SCRIPT_LOADER, this_, 0, 0);
    return true;
}

kmWritePointer(0x8098e140, &SetupWorldmapActors_Ext);

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_level_info.hpp>
#include <game/bases/d_save_mng.hpp>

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

    bool beatGame = save->isCourseDataFlag(WORLD_8, STAGE_CASTLE, dMj2dGame_c::GOAL_NORMAL);

    save->clearGameData(0x3C); // 0x3E if checking beatGame
    //save->onGameDataFlag((beatGame ? 2 : 0));
    save->onGameDataFlag((exitsNormal ? 4 : 0));
    save->onGameDataFlag((coinsNormal ? 8 : 0));
    save->onGameDataFlag((exitsW9 ? 0x10 : 0));
    save->onGameDataFlag((coinsW9 ? 0x20 : 0));

    OSReport("Stars updated: Game beaten: %d, exits: %d, coins: %d, W9 exits: %d, W9 coins: %d\n", beatGame, exitsNormal, coinsNormal, exitsW9, coinsW9);
}
#endif

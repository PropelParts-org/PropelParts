#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_level_info.hpp>

#include <game/bases/d_dvd.hpp>
#include <game/bases/d_s_world_map_static.hpp>
#include <constants/game_constants.h>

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
            if ((level->mWorldNo < WORLD_COUNT) && (level->mLevelNo < STAGE_COUNT)) {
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

int dLevelInfo_c::getSectionIndex(section_s *section) {
    for (int i = 0; i < sectionCount(); i++) {
        if (section == getSectionByIndex(i)) {
            return i;
        }
    }

    return -1;
}
#endif

#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <types.h>

class dLevelInfo_c {
public:
    enum ENTRY_FLAG_e {
        HAS_STAR_COINS = BIT_FLAG(1),
        GOAL_NORMAL = BIT_FLAG(4),
        GOAL_SECRET = BIT_FLAG(5),
        GOAL_MASK = GOAL_SECRET | GOAL_NORMAL,
        IN_SUB_WORLD = BIT_FLAG(10)
    };

    struct header_s {
        u32 mMagic;
        u32 mSectionNum;
        u32 mSectionOffsets[1];
    };

    struct entry_s {
        u8 mWorldNo;
        u8 mLevelNo;
        u8 mDisplayWorld;
        u8 mDisplayLevel;
        u8 mNameLength;
        u8 mPad;
        u16 mFlags; // See ENTRY_FLAG_e
        u32 mNameOffset;
    };

    struct section_s {
        u32 mLevelNum;
        entry_s mLevels[1];
    };

    void load(void *buffer);

    entry_s *searchBySlot(int world, int level);
    entry_s *searchByDisplayNum(int world, int level);

    u32 sectionCount() {
        return mpData->mSectionNum;
    }

    section_s *getSectionByIndex(u32 index) {
        return (section_s*)(((char*)mpData) + mpData->mSectionOffsets[index]);
    }

    section_s *getSectionForLevel(entry_s *level);

    int getSectionIndex(section_s *section) {
        for (int i = 0; i < sectionCount(); i++) {
            if (section == getSectionByIndex(i)) {
                return i;
            }
        }

        return -1;
    }

    const char *getNameForLevel(entry_s *entry) {
        return (const char*)mpData + entry->mNameOffset;
    }

private:
    header_s *mpData;

public:
    static dLevelInfo_c s_info;
};
#endif

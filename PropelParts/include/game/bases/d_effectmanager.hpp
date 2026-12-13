#pragma once

#include <game/mLib/m_vec.hpp>
#include <lib/egg/core/eggHeap.h>

class EffectManager_c {
public:
    enum Kind_e {
        KIND_VS,
        KIND_MAP,
    };

    static void create(EGG::Heap *heap1, EGG::Heap *heap2);
    static void setResource(void *breff, void *breft);
    static void SetIceBallMissshitEffect(mVec3_c *);
    static void calcGroupForWm();
    static void calcGroup();

    static void courseOut();
    static void resetResource(EffectManager_c::Kind_e kind);
    static bool freeBreff(EffectManager_c::Kind_e kind);
    static bool freeBreft(EffectManager_c::Kind_e kind);

    static void draw(int, int);

    static bool m_firstCalc;
};

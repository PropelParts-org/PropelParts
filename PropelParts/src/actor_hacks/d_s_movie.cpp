#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
// Fix scene param for Koopatlas
kmBranchDefAsm(0x80922FA0, 0x80922FA8) {
    lis r4, 0x8000
}

#endif

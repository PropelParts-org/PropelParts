#include <kamek.h>
#include <propelparts/game_config.h>

#ifdef REMOVE_QUICK_SAVE
// Always perform a permanent save
kmWriteNop(0x8092FD08);

// Always show "Save" text on menu button
kmWriteNop(0x8077AA7C);
#endif

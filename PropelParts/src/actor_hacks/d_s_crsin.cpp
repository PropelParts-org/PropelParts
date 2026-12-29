#include <kamek.h>

// Fix VS effects loading for stages when the player count is 0
// (Bug in Newer, and it wastes memory that we need for Koopatlas)
kmWrite16(0x809204AA, 0x2);    // Compare against 0x2
kmWrite16(0x809204AC, 0x4180); // Change from beq to blt

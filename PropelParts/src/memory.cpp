#include <kamek.h>

// "Fix memory leaks"
kmWrite32(0x800E53E0, 0x4E800020);

// Expand mHeap::archiveHeap
kmWrite16(0x800E4A86, 0x140);

// Expand d2d::ResAccMultLoader_c heap
kmWrite16(0x800B64EE, 0x32);

#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
class dKPMusic {
public:
    static bool loadInfo();
    static void play(int id);
    static void execute();
    static void stop();
    static void playStarMusic();
    static void stopStarMusic();
};
#endif

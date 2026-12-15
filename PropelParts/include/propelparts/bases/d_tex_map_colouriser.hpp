#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <nw4r/lyt/lyt_texMap.h>

// Colorises an IA8 texture
class dTexMapColouriser_c {
public:
    dTexMapColouriser_c();
    ~dTexMapColouriser_c();

    void resetAndClear();
    void setTexMap(nw4r::lyt::TexMap *tm);
    void applyAlso(nw4r::lyt::TexMap *tm);
    void colourise(int h, int s, int l);

private:
    nw4r::lyt::TexMap *mpTexMap;
    u16 *mpSourceImage;
    u16 *mpNewImage;
};
#endif

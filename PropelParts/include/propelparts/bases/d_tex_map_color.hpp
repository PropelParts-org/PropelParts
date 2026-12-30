#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <nw4r/lyt/lyt_texMap.h>

class dTexMapColor_c {
public:
    dTexMapColor_c();
    ~dTexMapColor_c();

    void setTexMap(nw4r::lyt::TexMap *tm);
    void copyTexMap(nw4r::lyt::TexMap *tm);

    void setColorHSL(int h, int s, int l);

private:
    void freeTexture();

    static float convertRGB(float n1, float n2, float hue);

    nw4r::lyt::TexMap *mpTexMap;
    u16 *mpSourceTexture;
    u16 *mpNewTexture;
};
#endif

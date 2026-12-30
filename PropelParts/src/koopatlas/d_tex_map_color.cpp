#pragma once
#include <propelparts/game_config.h>

#ifdef KOOPATLAS_ENABLED
#include <propelparts/bases/d_tex_map_color.hpp>
#include <game/mLib/m_heap.hpp>

dTexMapColor_c::dTexMapColor_c() {
    mpTexMap = nullptr;
    mpSourceTexture = nullptr;
    mpNewTexture = nullptr;
}

dTexMapColor_c::~dTexMapColor_c() {
    freeTexture();
}

void dTexMapColor_c::setTexMap(nw4r::lyt::TexMap *tm) {
    if (mpTexMap != nullptr) {
        freeTexture();
    }

    if (tm->GetTexelFormat() != GX_TF_IA8) {
        OSReport("Warning: TexMap format is %d, not GX_TF_IA8\n", tm->GetTexelFormat());
    }

    mpTexMap = tm;
    mpSourceTexture = (u16*)tm->GetImage();

    size_t allocSize = tm->GetWidth() * tm->GetHeight() * 4;
    mpNewTexture = (u16*)EGG::Heap::alloc(allocSize, 0x20, mHeap::g_gameHeaps[2]);
    tm->SetImage(mpNewTexture);
    tm->SetTexelFormat(GX_TF_RGBA8);
}

void dTexMapColor_c::copyTexMap(nw4r::lyt::TexMap *tm) {
    if (mpTexMap == nullptr) {
        setTexMap(tm);
    } else {
        tm->SetImage(mpNewTexture);
        tm->SetTexelFormat(GX_TF_RGBA8);
    }
}

void dTexMapColor_c::setColorHSL(int h, int s, int l) {
    if (!mpNewTexture) {
        return;
    }

    int width = mpTexMap->GetWidth();
    int height =  mpTexMap->GetHeight();
    int texelW = width / 4;
    int texelH = height / 4;

    u16 *source = mpSourceTexture;
    u16 *dest = mpNewTexture;

    float hueParam = h / 360.0f;
    float satParam = s / 100.0f;
    float lumParam = l / 100.0f;

    for (int texelY = 0; texelY < texelH; texelY++) {
        for (int texelX = 0; texelX < texelW; texelX++) {
            for (int y = 0; y < 4; y++) {
                for (int x = 0; x < 4; x++) {
                    u8 intensity = *source & 0xFF;
                    u8 alpha = *source >> 8;

                    u8 r = 0;
                    u8 g = 0;
                    u8 b = 0;

                    if (alpha < 250) {
                        r = g = b = intensity;
                    } else {
                        // Converting from GIMP's colourise code...
                        // H and S are always the same
                        // L is the only thing we need to touch:
                        // We get the luminance from the source pixel
                        // (which, conveniently, is the intensity)
                        // manipulate it using the passed L and then
                        // convert the whole thing to RGB

                        float lum = intensity / 255.0f;

                        // Manipulate it
                        if (l > 0) {
                            lum = lum * (1.0f - lumParam);
                            lum += (1.0f - (1.0f - lumParam));
                        } else if (l < 0) {
                            lum = lum * (lumParam + 1.0f);
                        }

                        // Convert into RGB
                        if (s == 0) {
                            r = g = b = lum * 255.0f;
                        } else {
                            float m1 = 0.0f;
                            float m2 = 0.0f;

                            if (lum <= 0.5f) {
                                m2 = lum * (1.0f + satParam);
                            } else {
                                m2 = lum + satParam - lum * satParam;
                            }

                            m1 = 2.0f * lum - m2;

                            r = convertRGB(m1, m2, hueParam * 6.0f + 2.0) * 255.0f;
                            g = convertRGB(m1, m2, hueParam * 6.0f) * 255.0f;
                            b = convertRGB(m1, m2, hueParam * 6.0f - 2.0) * 255.0f;
                        }
                    }

                    // Now write it
                    dest[0] = (alpha << 8) | r;
                    dest[16] = (g << 8) | b;

                    source++;
                    dest++;
                }
            }

            dest += 16;
        }
    }
}

void dTexMapColor_c::freeTexture() {
    mpTexMap = nullptr;
    if (mpNewTexture != nullptr) {
        EGG::Heap::free(mpNewTexture, nullptr);
        mpNewTexture = nullptr;
    }
}

float dTexMapColor_c::convertRGB(float n1, float n2, float hue) {
    if (hue > 6.0f) {
        hue -= 6.0f;
    } else if (hue < 0.0f) {
        hue += 6.0f;
    }

    if (hue < 1.0f) {
        return n1 + (n2 - n1) * hue;
    } else if (hue < 3.0f) {
        return n2;
    } else if (hue < 4.0f) {
        return n1 + (n2 - n1) * (4.0f - hue);
    } else {
        return n1;
    }
}
#endif

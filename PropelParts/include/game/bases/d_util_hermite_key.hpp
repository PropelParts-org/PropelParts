#pragma once
#include <game/mLib/m_vec.hpp>

namespace Util {

template <typename T> struct HermiteKey_s {
    HermiteKey_s();

    T mFrame;
    T mSlope;
    T mValue;
};

HermiteKey_s<float>;
HermiteKey_s<long>;
HermiteKey_s<mVec3_c>;

} // namespace Util

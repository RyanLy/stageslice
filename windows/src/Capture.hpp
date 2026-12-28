#pragma once
#include "Layout.hpp"
#include <windows.h>

namespace stageslice {
// Crop before scaling. No full-screen intermediate buffer is needed.
inline bool copyRegion(HDC desktop, HDC output, Rect crop) {
    return crop.w>0 && crop.h>0 &&
        BitBlt(output,0,0,crop.w,crop.h,desktop,crop.x,crop.y,SRCCOPY | CAPTUREBLT) != FALSE;
}
}

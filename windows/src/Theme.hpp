#pragma once
#include "Layout.hpp"
#include <windows.h>
#include <string>

namespace stageslice {
constexpr COLORREF bg = RGB(24,27,33), card = RGB(45,50,60), mint = RGB(96,241,201),
    ink = RGB(237,241,248), muted = RGB(176,185,200);
void fill(HDC, RECT, COLORREF);
void label(HDC, RECT, const std::wstring&, HFONT, COLORREF, UINT flags = DT_CENTER|DT_VCENTER|DT_SINGLELINE);
void button(const DRAWITEMSTRUCT&, bool selected, HFONT font);
void diagram(HDC, RECT, Rect screen, const Region&);
}

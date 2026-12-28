#pragma once
#include "Layout.hpp"
#include <windows.h>
#include <string>
#include <vector>

namespace stageslice {
inline Rect rect(RECT r) { return {int(r.left),int(r.top),int(r.right-r.left),int(r.bottom-r.top)}; }
struct Screen {
    std::wstring device, name;
    Rect bounds, work;
};
std::vector<Screen> screens();
}

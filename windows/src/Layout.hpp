#pragma once
#include <algorithm>

namespace stageslice {
constexpr int panelWidth = 488, panelHeight = 516;
inline unsigned panelDpi(unsigned requested, int width, int height) {
    if (width<=0 || height<=0) return requested;
    int limit = std::min(width*96/panelWidth,height*96/panelHeight);
    return std::min(requested,unsigned(std::max(1,limit)));
}

struct Rect {
    int x, y, w, h;
    int right() const { return x + w; }
    int bottom() const { return y + h; }
    bool contains(int a, int b) const { return x <= a && a < right() && y <= b && b < bottom(); }
    bool overlaps(Rect b) const {
        return x < b.right() && b.x < right() && y < b.bottom() && b.y < bottom();
    }
    bool operator==(const Rect&) const = default;
};

enum class Layout { halves, thirds, wide, custom };
struct Region {
    Layout layout = Layout::halves;
    int index = 0;
    int width = 50, offset = 0;

    Rect crop(Rect screen) const {
        auto [x,y,w,h] = screen;
        if (layout == Layout::wide) {
            const int unit = std::min(w/16,h/9);
            return {x + (w-unit*16)*index/2,y + (h-unit*9)/2,16*unit,9*unit};
        }
        const bool custom = layout == Layout::custom;
        const int n = custom ? 100 : layout == Layout::halves ? 2 : 3;
        const int a = custom ? std::clamp(offset,0,90) : index;
        const int b = custom ? std::min(100,a + std::clamp(width,10,95)) : a+1;
        return {x + w*a/n,y,w*b/n - w*a/n,h};
    }
};

inline Rect fit(Rect source, Rect target) {
    if (target.w <= 0 || target.h <= 0 || source.w <= 0 || source.h <= 0) return {};
    double ratio = std::min(double(target.w)/source.w, double(target.h)/source.h);
    int w = int(ratio*source.w), h = int(ratio*source.h);
    return {target.x+(target.w-w)/2,target.y+(target.h-h)/2,w,h};
}

// The output must stay capturable by meeting apps. Keep it outside the crop.
inline Rect spare(Rect work, Rect crop) {
    Rect left{work.x,work.y,crop.x-work.x,work.h};
    Rect right{crop.right(),work.y,work.right()-crop.right(),work.h};
    return left.w > right.w ? left : right;
}
}

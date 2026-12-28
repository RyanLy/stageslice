#include "Theme.hpp"
#include <array>

namespace stageslice {
void fill(HDC dc, RECT bounds, COLORREF color) {
    SetDCBrushColor(dc,color);
    FillRect(dc,&bounds,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void label(HDC dc, RECT bounds, const std::wstring& text, HFONT font, COLORREF color, UINT flags) {
    auto old = SelectObject(dc,font);
    SetTextColor(dc,color);
    SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,text.c_str(),-1,&bounds,flags | DT_NOPREFIX);
    SelectObject(dc,old);
}

void button(const DRAWITEMSTRUCT& item, bool selected, HFONT font) {
    HDC dc = item.hDC;
    RECT r = item.rcItem;
    fill(dc,r,bg);
    int save = SaveDC(dc);
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(NULL_PEN));
    SetDCBrushColor(dc,selected ? mint : (item.itemState & ODS_SELECTED) ? RGB(66,76,90) : card);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,12,12);
    wchar_t text[128]{};
    GetWindowTextW(item.hwndItem,text,128);
    label(dc,r,text,font,selected ? bg : (item.itemState & ODS_DISABLED) ? muted : ink);
    if (item.itemState & ODS_FOCUS) { InflateRect(&r,-4,-4); DrawFocusRect(dc,&r); }
    RestoreDC(dc,save);
}

static void coast(HDC dc, RECT r, bool lit) {
    int save = SaveDC(dc);
    int w = r.right-r.left, h = r.bottom-r.top;
    IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
    SetViewportOrgEx(dc,r.left,r.top,nullptr);
    auto shade = [lit](int a) { return lit ? a : a*38/100; };
    for (int y=0; y<h; y++) {
        int a = y*100/h;
        int b = a < 58 ? a : 116-a;
        fill(dc,{0,y,w,y+1},RGB(shade(55+3*b),shade(75+2*b),shade(162+b/3)));
    }
    SelectObject(dc,GetStockObject(NULL_PEN));
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,RGB(shade(255),shade(242),shade(204)));
    int sun = h/8;
    Ellipse(dc,w*36/100-sun,h*42/100-sun,w*36/100+sun,h*42/100+sun);
    auto mountain = [&](std::array<POINT,9> points,int red,int green,int blue) {
        for (auto& p:points) { p.x=p.x*w/100; p.y=p.y*h/100; }
        SetDCBrushColor(dc,RGB(shade(red),shade(green),shade(blue)));
        Polygon(dc,points.data(),int(points.size()));
    };
    mountain({{{0,45},{18,58},{26,52},{40,63},{58,54},{68,57},{100,30},{100,69},{0,69}}},92,86,146);
    mountain({{{0,35},{12,57},{30,72},{13,74},{34,88},{15,90},{30,100},{0,100},{0,35}}},27,45,81);
    mountain({{{100,36},{82,62},{60,75},{85,78},{72,86},{58,92},{49,100},{100,100},{100,36}}},22,38,70);
    RestoreDC(dc,save);
}

void diagram(HDC dc, RECT frame, Rect screen, const Region& region) {
    coast(dc,frame,false);
    Rect area = region.crop(screen);
    auto x = [&](int p) { return frame.left + (p-screen.x)*(frame.right-frame.left)/screen.w; };
    auto y = [&](int p) { return frame.top + (p-screen.y)*(frame.bottom-frame.top)/screen.h; };
    RECT crop{x(area.x),y(area.y),x(area.right()),y(area.bottom())};
    int save = SaveDC(dc);
    IntersectClipRect(dc,crop.left,crop.top,crop.right,crop.bottom);
    coast(dc,frame,true);
    RestoreDC(dc,save);
    SetDCBrushColor(dc,mint);
    for (int i=0;i<3;i++) {
        FrameRect(dc,&crop,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        InflateRect(&crop,-1,-1);
    }
}
}

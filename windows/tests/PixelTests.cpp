#include "Capture.hpp"
#include <iostream>

using namespace stageslice;
int main() {
    // Two memory surfaces only. No live desktop data is read by this test.
    HDC source=CreateCompatibleDC(nullptr), output=CreateCompatibleDC(nullptr);
    HBITMAP input=CreateBitmap(640,240,1,32,nullptr), result=CreateBitmap(320,240,1,32,nullptr);
    if (!source || !output || !input || !result) return 1;
    auto prevSource=SelectObject(source,input), prevOutput=SelectObject(output,result);
    const COLORREF colors[] = {RGB(218,32,64),RGB(40,60,204)};
    for (int i=0;i<2;i++) {
        RECT half{i*320,0,(i+1)*320,240};
        SetDCBrushColor(source, colors[i]);
        FillRect(source,&half,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }
    for (int i=0;i<2;i++) {
        Rect crop = Region{Layout::halves,i}.crop({0,0,640,240});
        if (!copyRegion(source,output,crop)) return 2;
        for (int x : {0,159,319}) {
            for (int y : {0,120,239}) {
                if (GetPixel(output,x,y)!=colors[i]) {
                    std::cerr << "Unexpected pixel on side " << i << " at " << x << ", " << y << "\n";
                    return 3;
                }
            }
        }
    }
    SelectObject(source,prevSource);
    SelectObject(output,prevOutput);
    DeleteObject(input);
    DeleteObject(result);
    DeleteDC(source);
    DeleteDC(output);
    return 0;
}

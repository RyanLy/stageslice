// Render just the control window in-process, without opening a live capture.
#include "App.hpp"
#include <fstream>

static bool preview(stageslice::App& app, HWND window, int dpi, const char* mode) {
    RECT r{};
    app.resize(dpi,0,0,{0,0,4096,4096});
    const int width = MulDiv(stageslice::panelWidth,dpi,96), height = MulDiv(stageslice::panelHeight,dpi,96);
    // Simulated DPI doesn't change the host desktop's actual nonclient metrics.
    RECT client{}, outer{};
    GetClientRect(window,&client);
    GetWindowRect(window,&outer);
    SetWindowPos(window,nullptr,0,0,width+outer.right-outer.left-client.right,
                 height+outer.bottom-outer.top-client.bottom,SWP_NOACTIVATE | SWP_NOZORDER);
    GetClientRect(window,&client);
    if (client.right!=width || client.bottom!=height) return false;
    HDC dc = CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    auto& header = info.bmiHeader;
    header.biSize = sizeof(header);
    header.biWidth = width;
    header.biHeight = -height;
    header.biPlanes = 1;
    header.biBitCount = 32;
    void* pixels{};
    auto bitmap = CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    auto old = SelectObject(dc,bitmap);
    SendMessage(window,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
    for (HWND w=GetWindow(window,GW_CHILD);w;w=GetWindow(w,GW_HWNDNEXT)) {
        if (!IsWindowVisible(w)) continue;
        GetWindowRect(w,&r);
        MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&r),2);
        if (r.left<0 || r.top<0 || r.right>width || r.bottom>height) return false;
        int state = SaveDC(dc);
        SetViewportOrgEx(dc,r.left,r.top,nullptr);
        SendMessage(w,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
        RestoreDC(dc,state);
    }
    GdiFlush();
    BITMAPFILEHEADER file{};
    file.bfType = 0x4d42;
    file.bfOffBits = sizeof(file)+sizeof(header);
    file.bfSize = file.bfOffBits+width*height*4;
    std::ofstream out(std::string(mode)+"-"+std::to_string(dpi)+".bmp",std::ios::binary);
    out.write(reinterpret_cast<char*>(&file),sizeof(file));
    out.write(reinterpret_cast<char*>(&header),sizeof(header));
    out.write(static_cast<char*>(pixels),width*height*4);
    SelectObject(dc,old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return out.good();
}

// Allow offscreen rendering at 200% even on the runner's 1024 x 768 desktop.
static LRESULT CALLBACK allowLargeWindow(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg==WM_GETMINMAXINFO) {
        reinterpret_cast<MINMAXINFO*>(lp)->ptMaxTrackSize={4096,4096};
        return 0;
    }
    return DefSubclassProc(w,msg,wp,lp);
}

int main() {
    stageslice::App app;
    HWND window=app.open(GetModuleHandle(nullptr));
    if (!window) return 2;
    SetWindowSubclass(window,allowLargeWindow,1,0);
    ShowWindow(window,SW_SHOWNOACTIVATE);
    for (int dpi : {96,120,144,192}) {
        SendDlgItemMessage(window,stageslice::halves,BM_CLICK,0,0);
        if (!preview(app,window,dpi,"halves")) return 3;
        SendDlgItemMessage(window,stageslice::thirds,BM_CLICK,0,0);
        SendDlgItemMessage(window,stageslice::middle,BM_CLICK,0,0);
        if (!preview(app,window,dpi,"thirds")) return 4;
        SendDlgItemMessage(window,stageslice::custom,BM_CLICK,0,0);
        if (!preview(app,window,dpi,"custom")) return 5;
    }
    DestroyWindow(window);
}

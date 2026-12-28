// Render just the control window in-process, without opening a live capture.
#include "../src/App.cpp"
#include <fstream>
#include <iostream>

static bool preview(HWND window, int dpi, const char* mode) {
    RECT r{};
    SendMessage(window,WM_DPICHANGED,MAKELONG(dpi,dpi),reinterpret_cast<LPARAM>(&r));
    const int width = MulDiv(488,dpi,96), height = MulDiv(516,dpi,96);
    // Simulated DPI doesn't change the host desktop's actual nonclient metrics.
    RECT client{}, outer{};
    GetClientRect(window,&client);
    GetWindowRect(window,&outer);
    SetWindowPos(window,nullptr,0,0,width+outer.right-outer.left-client.right,
                 height+outer.bottom-outer.top-client.bottom,SWP_NOACTIVATE | SWP_NOZORDER);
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

int main() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX common{sizeof(common),ICC_BAR_CLASSES};
    InitCommonControlsEx(&common);
    WNDCLASSW type{};
    type.lpfnWndProc=stageslice::App::procedure;
    type.hInstance=GetModuleHandle(nullptr);
    type.lpszClassName=L"Preview";
    if (!RegisterClassW(&type)) return 1;
    stageslice::App app;
    HWND window=CreateWindowW(type.lpszClassName,L"Preview",WS_OVERLAPPED | WS_CAPTION |
        WS_MINIMIZEBOX | WS_SYSMENU | WS_CLIPCHILDREN,0,0,488,516,nullptr,nullptr,type.hInstance,&app);
    if (!window) return 2;
    ShowWindow(window,SW_SHOWNOACTIVATE);
    for (int dpi : {96,120,144,192}) {
        SendDlgItemMessage(window,stageslice::halves,BM_CLICK,0,0);
        if (!preview(window,dpi,"halves")) return 3;
        SendDlgItemMessage(window,stageslice::thirds,BM_CLICK,0,0);
        SendDlgItemMessage(window,stageslice::middle,BM_CLICK,0,0);
        if (!preview(window,dpi,"thirds")) return 4;
        SendDlgItemMessage(window,stageslice::custom,BM_CLICK,0,0);
        if (!preview(window,dpi,"custom")) return 5;
    }
    DestroyWindow(window);
}

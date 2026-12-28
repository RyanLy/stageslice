#include "View.hpp"
#include "Capture.hpp"
#include "Theme.hpp"

namespace stageslice {
bool View::open(HWND parent, Rect crop, Rect target, bool cursor) {
    controls = parent;
    pointer = cursor;
    source = crop;
    if (target.w < 110 || target.h < 100 || crop.w <= 0 || crop.h <= 0) return false;
    HDC dc = GetDC(nullptr);
    buffer = CreateCompatibleDC(dc);
    bitmap = CreateCompatibleBitmap(dc,crop.w,crop.h);
    ReleaseDC(nullptr,dc);
    if (!buffer || !bitmap) return false;
    original = static_cast<HBITMAP>(SelectObject(buffer,bitmap));
    if (!original) return false;

    WNDCLASSW type{};
    type.lpfnWndProc = procedure;
    type.hInstance = GetModuleHandleW(nullptr);
    type.lpszClassName = L"StageSliceOutput";
    type.hCursor = LoadCursor(nullptr,IDC_ARROW);
    type.hIcon = LoadIcon(type.hInstance,MAKEINTRESOURCE(1));
    RegisterClassW(&type);
    const DWORD style = WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX;
    Rect inner = fit(crop,{target.x+10,target.y+30,target.w-20,target.h-60});
    window = CreateWindowExW(0,type.lpszClassName,L"StageSlice — Share this window",style,inner.x,inner.y-20,inner.w+10,
                             inner.h+40,nullptr,nullptr,type.hInstance,this);
    if (!window) return false;
    ShowWindow(window,SW_SHOWNOACTIVATE);
    SetTimer(window,1,33,nullptr);
    return true;
}

View::~View() {
    if (window) DestroyWindow(window);
    if (original) SelectObject(buffer,original);
    if (bitmap) DeleteObject(bitmap);
    if (buffer) DeleteDC(buffer);
}

void View::pause(bool value) {
    paused = value;
    ready = false;
    PatBlt(buffer,0,0,source.w,source.h,BLACKNESS);
    RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE | RDW_UPDATENOW);
}

bool View::snapshot() {
    RECT bounds{};
    if (paused || !GetWindowRect(window,&bounds)) return false;
    overlapping = source.overlaps(rect(bounds));
    if (overlapping) return false;
    HDC dc = GetDC(nullptr);
    if (!dc) return false;
    bool ok = copyRegion(dc,buffer,source);
    ReleaseDC(nullptr,dc);
    CURSORINFO info{};
    info.cbSize = sizeof(info);
    if (ok && pointer && GetCursorInfo(&info) && (info.flags & CURSOR_SHOWING) &&
        source.contains(info.ptScreenPos.x,info.ptScreenPos.y)) {
        ICONINFO icon{};
        if (GetIconInfo(info.hCursor,&icon)) {
            DrawIconEx(buffer,info.ptScreenPos.x-source.x-int(icon.xHotspot),
                       info.ptScreenPos.y-source.y-int(icon.yHotspot),info.hCursor,0,0,0,nullptr,DI_NORMAL);
            if (icon.hbmMask) DeleteObject(icon.hbmMask);
            if (icon.hbmColor) DeleteObject(icon.hbmColor);
        }
    }
    return ok;
}

void View::paint() {
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(window,&paint);
    RECT client{};
    GetClientRect(window,&client);
    const auto image = fit(source,rect(client));
    if (ready && image.w && image.h) {
        int state = SaveDC(dc);
        ExcludeClipRect(dc,image.x,image.y,image.right(),image.bottom());
        FillRect(dc,&client,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        RestoreDC(dc,state);
        SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,nullptr);
        StretchBlt(dc,image.x,image.y,image.w,image.h,buffer,0,0,source.w,source.h,SRCCOPY);
    } else {
        FillRect(dc,&client,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        UINT dpi = GetDpiForWindow(window);
        if (theme.begin(dc,client,dpi,0)) {
            auto status = paused ? L"Paused" : overlapping ? L"Move this window outside the captured area"
                                                            : L"Waiting for screen capture…";
            int w = MulDiv(client.right,96,dpi), h = MulDiv(client.bottom,96,dpi);
            theme.text({8,0,w-16,h},status,Type::action,ink,DWRITE_TEXT_ALIGNMENT_CENTER,true);
            theme.end(window);
        }
    }
    EndPaint(window,&paint);
}

LRESULT CALLBACK View::procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto self = static_cast<View*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
        self->window = hwnd;
        SetWindowLongPtr(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
    }
    auto self = reinterpret_cast<View*>(GetWindowLongPtr(hwnd,GWLP_USERDATA));
    if (!self) return DefWindowProc(hwnd,msg,wp,lp);
    switch (msg) {
    case WM_TIMER:
        if (!self->paused && !IsIconic(hwnd)) {
            self->ready = self->snapshot();
            InvalidateRect(hwnd,nullptr,FALSE);
        }
        return 0;
    case WM_DPICHANGED: {
        auto r = reinterpret_cast<RECT*>(lp);
        SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    }
    case WM_PAINT: self->paint(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: PostMessage(self->controls,endSession,0,0); return 0;
    case WM_DISPLAYCHANGE:
        if (self->buffer) self->pause(true);
        return 0;
    case WM_NCDESTROY: self->window = nullptr; break;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}
}

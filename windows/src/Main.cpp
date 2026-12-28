#include "App.hpp"

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    stageslice::App app;
    HWND main = app.open(instance);
    if (!main) return 1;
    ShowWindow(main,show);
    MSG msg{};
    while (GetMessage(&msg,nullptr,0,0)>0) {
        if (!IsDialogMessage(main,&msg)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    }
    return int(msg.wParam);
}

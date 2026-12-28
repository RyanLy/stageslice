#include "Theme.hpp"
#include "View.hpp"
#include <commctrl.h>
#include <dwmapi.h>
#include <wtsapi32.h>
#include <windowsx.h>
#include <memory>

namespace stageslice {
enum Id {
    display=100, halves, thirds, wide, custom, left, middle, right,
    widthSlider, offsetSlider, cursor, start, pause, stop
};

static std::wstring dimensions(Rect area) {
    return std::to_wstring(area.w)+L" × "+std::to_wstring(area.h);
}

class App {
    HWND hwnd{};
    HFONT font{}, bold{}, title{};
    UINT dpi = 96;
    bool paused = false, withCursor = true;
    Region region;
    std::vector<Screen> available;
    Screen host{};
    std::unique_ptr<View> output;
    std::wstring message;

    bool active() const { return output != nullptr; }
    int px(int n) const { return MulDiv(n,int(dpi),96); }
    RECT box(int x,int y,int w,int h) const { return {px(x),px(y),px(x+w),px(y+h)}; }
    HWND child(int id) const { return GetDlgItem(hwnd,id); }
    LRESULT send(int id,UINT msg,WPARAM wp=0,LPARAM lp=0) const { return SendMessageW(child(id),msg,wp,lp); }

    void create(int id, PCWSTR text, PCWSTR type=L"BUTTON", DWORD style=BS_OWNERDRAW) {
        CreateWindowExW(0,type,text,WS_CHILD | WS_TABSTOP | style,0,0,1,1,hwnd,
                        reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandle(nullptr),nullptr);
    }

    void buildControls() {
        create(display,L"",L"COMBOBOX",CBS_DROPDOWNLIST | WS_VSCROLL);
        create(halves,L"Halves"); create(thirds,L"Thirds"); create(wide,L"16:9"); create(custom,L"Custom");
        create(left,L"Left"); create(middle,L"Center"); create(right,L"Right");
        create(widthSlider,L"Width",TRACKBAR_CLASSW,TBS_NOTICKS);
        create(offsetSlider,L"Offset",TRACKBAR_CLASSW,TBS_NOTICKS);
        send(widthSlider,TBM_SETRANGE,FALSE,MAKELPARAM(10,95));
        send(widthSlider,TBM_SETPOS,TRUE,50);
        send(offsetSlider,TBM_SETRANGE,FALSE,MAKELPARAM(0,50));
        create(cursor,L"Pointer on");
        create(start,L"Open share window"); create(pause,L"Pause"); create(stop,L"Stop");
        SetWindowDisplayAffinity(hwnd,WDA_EXCLUDEFROMCAPTURE);
        WTSRegisterSessionNotification(hwnd,NOTIFY_FOR_THIS_SESSION);
        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        refresh();
    }

    void refresh() {
        available = screens();
        send(display,CB_RESETCONTENT);
        int selected = 0;
        for (int i=0;i<int(available.size());i++) {
            auto& s = available[i];
            if (s.device == host.device || (host.device.empty() && s.bounds.w > available[selected].bounds.w)) selected=i;
            auto name = s.name+L"     "+dimensions(s.bounds);
            send(display,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));
        }
        if (!available.empty()) {
            host = available[selected];
            send(display,CB_SETCURSEL,selected);
        } else host = {};
        layout();
    }

    void resize(UINT newDpi, int x, int y) {
        dpi = newDpi;
        auto makeFont = [this](int size, int weight) {
            return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        };
        auto oldFont = font;
        if (bold) DeleteObject(bold);
        if (title) DeleteObject(title);
        font = makeFont(14,400); bold = makeFont(15,600); title = makeFont(22,650);
        for (int id=display;id<=stop;id++) send(id,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        if (oldFont) DeleteObject(oldFont);
        RECT r = box(0,0,490,502);
        AdjustWindowRectExForDpi(&r,DWORD(GetWindowLongPtr(hwnd,GWL_STYLE)),FALSE,0,dpi);
        SetWindowPos(hwnd,nullptr,x,y,r.right-r.left,r.bottom-r.top,SWP_NOZORDER | SWP_NOACTIVATE);
        layout();
    }

    void layout() {
        bool running = active(), customMode = region.layout == Layout::custom;
        auto place = [&](int id,int x,int y,int w,int h,bool show=true) {
            MoveWindow(child(id),px(x),px(y),px(w),px(h),TRUE);
            EnableWindow(child(id),id>=pause || (!running && (id!=start || !available.empty())));
            ShowWindow(child(id),show ? SW_SHOWNA : SW_HIDE);
        };
        place(display,24,62,442,230);
        for (int i=0;i<4;i++) place(halves+i,24+i*112,103,106,33);
        bool halvesMode = region.layout == Layout::halves;
        int step = halvesMode ? 224 : 150;
        place(left,24,286,step-7,34,!customMode);
        place(middle,174,286,143,34,!customMode && !halvesMode);
        place(right,halvesMode ? 248 : 324,286,step-7,34,!customMode);
        place(widthSlider,105,280,360,24,customMode);
        place(offsetSlider,105,309,360,24,customMode);
        place(cursor,340,341,126,32);
        SetWindowTextW(child(pause),paused ? L"Resume" : L"Pause");
        SetWindowTextW(child(cursor),withCursor ? L"Pointer on" : L"Pointer off");
        place(start,24,436,442,44,!running);
        place(pause,24,436,218,44,running);
        place(stop,248,436,218,44,running);
        InvalidateRect(hwnd,nullptr,TRUE);
    }

    bool selected(int id) const {
        if (id >= halves && id <= custom) return id-halves == int(region.layout);
        if (id >= left && id <= right) return region.layout==Layout::halves ?
            (region.index ? id==right : id==left) : id-left == region.index;
        return id==start || id==pause || (id==cursor && withCursor);
    }

    void paint() {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd,&ps);
        fill(dc,ps.rcPaint,bg);
        auto icon = LoadIcon(GetModuleHandle(nullptr),MAKEINTRESOURCE(1));
        DrawIconEx(dc,px(19),px(10),icon,px(42),px(42),0,nullptr,DI_NORMAL);
        constexpr auto align = DT_LEFT | DT_VCENTER | DT_SINGLELINE;
        label(dc,box(68,11,260,38),L"StageSlice",title,ink,align);
        label(dc,box(284,14,182,32),active() ? (paused ? L"Paused" : L"Live")
             : L"Windows preview",font,active()?mint:muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        if (host.bounds.w) diagram(dc,box(24,151,442,120),host.bounds,region);
        if (region.layout==Layout::custom) {
            label(dc,box(24,280,81,24),L"Width "+std::to_wstring(region.width)+L"%",font,muted,align);
            label(dc,box(24,309,81,24),L"Start "+std::to_wstring(region.offset)+L"%",font,muted,align);
        }
        label(dc,box(24,340,305,32),dimensions(region.crop(host.bounds))+L" px",bold,ink,align);
        auto note = message;
        if (note.empty()) note = L"In your call, choose Window → StageSlice — Share this window. Keep the window outside the selected area.";
        label(dc,box(24,381,442,51),note,font,muted,DT_LEFT | DT_WORDBREAK);
        EndPaint(hwnd,&ps);
    }

    void finish(std::wstring note = {}) {
        paused = false;
        output.reset();
        message = note;
        refresh();
    }

    void begin() {
        if (active() || !host.bounds.w) return;
        message.clear();
        auto crop = region.crop(host.bounds);
        auto room = spare(host.work,crop);
        for (const auto& screen: available) {
            if (screen.device!=host.device && screen.work.w > room.w && !screen.work.overlaps(crop)) room = screen.work;
        }
        output = std::make_unique<View>();
        if (!output->open(hwnd,crop,room,withCursor)) {
            finish(L"Cannot open the share window. Try a smaller area or another display.");
            return;
        }
        layout();
    }

    void command(int id, int code) {
        if (id == stop) { finish(); return; }
        if (id == pause && active()) {
            paused = !paused;
            output->pause(paused);
            layout();
            return;
        }
        if (active()) return;
        if (id == display && code == CBN_SELCHANGE) {
            auto i = size_t(send(display,CB_GETCURSEL));
            if (i<available.size()) host=available[i];
        } else if (id==start) { begin(); return; }
        else if (id>=halves && id<=custom) { region.layout=Layout(id-halves); region.index=id==wide?1:0; }
        else if (id>=left && id<=right) region.index = region.layout==Layout::halves ? int(id==right) : id-left;
        else if (id==cursor) withCursor=!withCursor;
        else return;
        message.clear();
        layout();
    }
public:
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_CREATE: {
            buildControls();
            RECT initial{};
            GetWindowRect(hwnd,&initial);
            resize(GetDpiForWindow(hwnd),initial.left,initial.top);
            return 0;
        }
        case WM_DPICHANGED: {
            auto r = reinterpret_cast<RECT*>(lp);
            resize(HIWORD(wp),r->left,r->top);
            return 0;
        }
        case WM_COMMAND: command(LOWORD(wp),HIWORD(wp)); return 0;
        case WM_DRAWITEM: button(*reinterpret_cast<DRAWITEMSTRUCT*>(lp),selected(int(wp)),bold); return TRUE;
        case WM_HSCROLL:
            if (!active()) {
                region.width=int(send(widthSlider,TBM_GETPOS));
                send(offsetSlider,TBM_SETRANGEMAX,TRUE,100-region.width);
                region.offset=int(send(offsetSlider,TBM_GETPOS));
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lp)-px(24), y = GET_Y_LPARAM(lp)-px(151);
            if (!active() && x>=0 && x<px(442) && y>=0 && y<px(120) && region.layout!=Layout::custom) {
                region.index=x*(region.layout==Layout::halves?2:3)/px(442);
                layout();
            }
            return 0;
        }
        case WM_PAINT: paint(); return 0;
        case WM_ERASEBKGND: return TRUE;
        case WM_DISPLAYCHANGE:
            if (active()) PostMessage(hwnd,endSession,1,0);
            else refresh();
            return 0;
        case WM_POWERBROADCAST:
            if (wp==PBT_APMSUSPEND) finish();
            return TRUE;
        case WM_WTSSESSION_CHANGE:
            if (wp==WTS_SESSION_LOCK) finish();
            return 0;
        case endSession: finish(wp ? L"Display settings changed. Check your selection before restarting." : L""); return 0;
        case WM_DESTROY:
            output.reset();
            WTSUnRegisterSessionNotification(hwnd);
            DeleteObject(font); DeleteObject(bold); DeleteObject(title);
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }

    static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        if (msg==WM_NCCREATE) {
            auto app = static_cast<App*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
            app->hwnd=w;
            SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        auto app = reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        return app ? app->handle(msg,wp,lp) : DefWindowProcW(w,msg,wp,lp);
    }
};
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX common{sizeof(common),ICC_BAR_CLASSES};
    InitCommonControlsEx(&common);
    WNDCLASSW type{};
    type.lpfnWndProc=stageslice::App::procedure;
    type.hInstance=instance;
    type.lpszClassName=L"StageSlice";
    type.hCursor=LoadCursor(nullptr,IDC_ARROW);
    type.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));
    if (!RegisterClassW(&type)) return 1;
    stageslice::App app;
    HWND main=CreateWindowExW(0,type.lpszClassName,L"StageSlice",WS_OVERLAPPED | WS_CAPTION | WS_MINIMIZEBOX |
        WS_SYSMENU | WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,490,502,nullptr,nullptr,instance,&app);
    if (!main) return 1;
    ShowWindow(main,show);
    MSG msg{};
    while (GetMessage(&msg,nullptr,0,0)>0) {
        if (!IsDialogMessage(main,&msg)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    }
    return int(msg.wParam);
}

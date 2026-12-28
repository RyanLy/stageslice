#pragma once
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
    Theme theme;
    HFONT listFont{};
    HWND hot{};
    static constexpr Rect preview{24,162,440,128};
    UINT dpi = 96;
    bool paused = false, withCursor = true;
    Region region;
    std::vector<Screen> available;
    Screen host{};
    std::unique_ptr<View> output;
    std::wstring message;

    bool active() const { return output != nullptr; }
    int px(int n) const { return MulDiv(n,int(dpi),96); }
    int dip(int n) const { return MulDiv(n,96,int(dpi)); }
    Rect logical(RECT r) const { return {0,0,dip(r.right-r.left),dip(r.bottom-r.top)}; }
    HWND child(int id) const { return GetDlgItem(hwnd,id); }
    LRESULT send(int id,UINT msg,WPARAM wp=0,LPARAM lp=0) const { return SendMessageW(child(id),msg,wp,lp); }

    // Leave input, accessibility and keyboard navigation to the native controls.
    static LRESULT CALLBACK controlProc(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
        auto& app = *reinterpret_cast<App*>(data);
        if (msg==WM_MOUSEMOVE && app.hot!=w) {
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,w,0};
            TrackMouseEvent(&track);
            app.hot=w;
            InvalidateRect(w,nullptr,FALSE);
        } else if (msg==WM_MOUSELEAVE && app.hot==w) {
            app.hot=nullptr;
            InvalidateRect(w,nullptr,FALSE);
        }
        if (id==display || id==widthSlider || id==offsetSlider) {
            if (msg==WM_ERASEBKGND) return TRUE;
            if (msg==WM_PAINT || msg==WM_PRINTCLIENT) {
                PAINTSTRUCT ps{};
                HDC dc = msg==WM_PAINT ? BeginPaint(w,&ps) : reinterpret_cast<HDC>(wp);
                app.paintControl(w,int(id),dc);
                if (msg==WM_PAINT) EndPaint(w,&ps);
                return 0;
            }
            if (msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==WM_ENABLE || msg==WM_UPDATEUISTATE)
                InvalidateRect(w,nullptr,FALSE);
        }
        return DefSubclassProc(w,msg,wp,lp);
    }

    void paintControl(HWND w, int id, HDC dc) {
        RECT r{};
        GetClientRect(w,&r);
        bool enabled = IsWindowEnabled(w)!=FALSE;
        bool focus = GetFocus()==w && !(send(id,WM_QUERYUISTATE)&UISF_HIDEFOCUS);
        if (!theme.begin(dc,r,dpi)) return;
        if (id==display) {
            theme.display(logical(r),host.name,host.bounds.w ? dimensions(host.bounds) : L"",
                          enabled,hot==w && enabled,focus);
        } else {
            RECT thumb{}, channel{};
            send(id,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
            send(id,TBM_GETCHANNELRECT,0,reinterpret_cast<LPARAM>(&channel));
            theme.slider(logical(r),dip((thumb.left+thumb.right)/2),dip(channel.left),dip(channel.right),
                         enabled,hot==w && enabled,focus);
        }
        theme.end(w);
    }

    void drawButton(const DRAWITEMSTRUCT& item) {
        wchar_t text[128]{};
        GetWindowTextW(item.hwndItem,text,128);
        int id = int(item.CtlID);
        auto kind = id==start || id==pause ? Button::primary : id==stop ? Button::stop :
                    id==cursor ? Button::pointer : id>=left && id<=right ? Button::position : Button::option;
        if (!theme.begin(item.hDC,item.rcItem,dpi)) return;
        theme.button(logical(item.rcItem),kind,text,selected(id),item.itemState,hot==item.hwndItem);
        theme.end(item.hwndItem);
    }

    void create(int id, PCWSTR text, PCWSTR type=L"BUTTON", DWORD style=BS_OWNERDRAW) {
        auto w = CreateWindowExW(0,type,text,WS_CHILD | WS_TABSTOP | style,0,0,1,1,hwnd,
                        reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandle(nullptr),nullptr);
        SetWindowSubclass(w,controlProc,id,reinterpret_cast<DWORD_PTR>(this));
    }

    void buildControls() {
        create(display,L"",L"COMBOBOX",CBS_DROPDOWNLIST | WS_VSCROLL);
        create(halves,L"Halves"); create(thirds,L"Thirds"); create(wide,L"16:9"); create(custom,L"Custom");
        create(left,L"Left"); create(middle,L"Center"); create(right,L"Right");
        create(widthSlider,L"Width",TRACKBAR_CLASSW,TBS_NOTICKS | TBS_BOTH);
        create(offsetSlider,L"Offset",TRACKBAR_CLASSW,TBS_NOTICKS | TBS_BOTH);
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

    void resizeForMonitor(UINT newDpi, int x, int y) {
        MONITORINFO info{};
        info.cbSize=sizeof(info);
        GetMonitorInfo(MonitorFromPoint({x+px(24),y+px(24)},MONITOR_DEFAULTTONEAREST),&info);
        resize(newDpi,x,y,rect(info.rcWork));
    }

public:
    void resize(UINT newDpi, int x, int y, Rect work) {
        RECT border{};
        AdjustWindowRectExForDpi(&border,DWORD(GetWindowLongPtr(hwnd,GWL_STYLE)),FALSE,0,newDpi);
        int frameW=border.right-border.left, frameH=border.bottom-border.top;
        dpi = panelDpi(newDpi,work.w-frameW,work.h-frameH);
        auto oldFont = listFont;
        listFont = CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        send(display,WM_SETFONT,reinterpret_cast<WPARAM>(listFont),FALSE);
        send(display,CB_SETITEMHEIGHT,0,px(30));
        send(display,CB_SETITEMHEIGHT,WPARAM(-1),px(32));
        if (oldFont) DeleteObject(oldFont);
        int w=px(panelWidth)+frameW, h=px(panelHeight)+frameH;
        if (work.w>0 && work.h>0) {
            x=std::clamp(x,work.x,std::max(work.x,work.right()-w));
            y=std::clamp(y,work.y,std::max(work.y,work.bottom()-h));
        }
        SetWindowPos(hwnd,nullptr,x,y,w,h,SWP_NOZORDER | SWP_NOACTIVATE);
        layout();
    }

private:
    void layout() {
        bool running = active(), customMode = region.layout == Layout::custom;
        auto place = [&](int id,int x,int y,int w,int h,bool show=true) {
            MoveWindow(child(id),px(x),px(y),px(x+w)-px(x),px(y+h)-px(y),FALSE);
            EnableWindow(child(id),id>=pause || (!running && (id!=start || !available.empty())));
            ShowWindow(child(id),show ? SW_SHOWNA : SW_HIDE);
        };
        place(display,24,66,440,230);
        for (int i=0;i<4;i++) place(halves+i,24+i*112,114,104,34);
        bool halvesMode = region.layout == Layout::halves;
        place(left,24,304,halvesMode ? 216 : 142,34,!customMode);
        place(middle,174,304,140,34,!customMode && !halvesMode);
        place(right,halvesMode ? 248 : 322,304,halvesMode ? 216 : 142,34,!customMode);
        place(widthSlider,118,296,346,26,customMode);
        place(offsetSlider,118,324,346,26,customMode);
        place(cursor,328,354,136,34);
        SetWindowTextW(child(pause),paused ? L"Resume" : L"Pause");
        SetWindowTextW(child(cursor),withCursor ? L"Pointer on" : L"Pointer off");
        place(start,24,450,440,44,!running);
        place(pause,24,450,216,44,running);
        place(stop,248,450,216,44,running);
        RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE | RDW_ALLCHILDREN);
    }

    bool selected(int id) const {
        if (id >= halves && id <= custom) return id-halves == int(region.layout);
        if (id >= left && id <= right) return region.layout==Layout::halves ?
            (region.index ? id==right : id==left) : id-left == region.index;
        return id==start || id==pause || (id==cursor && withCursor);
    }

    void paint(HDC dc) {
        RECT r{};
        GetClientRect(hwnd,&r);
        if (!theme.begin(dc,r,dpi)) return;
        theme.header(active(),paused,!available.empty());
        if (host.bounds.w) theme.diagram(preview,host.bounds,region);
        constexpr auto align = DWRITE_TEXT_ALIGNMENT_LEADING;
        if (region.layout==Layout::custom) {
            theme.text({24,296,94,26},L"Width "+std::to_wstring(region.width)+L"%",Type::body,muted,align);
            theme.text({24,324,94,26},L"Start "+std::to_wstring(region.offset)+L"%",Type::body,muted,align);
        }
        theme.text({24,354,296,34},dimensions(region.crop(host.bounds))+L" px",Type::action,ink,align);
        if (!message.empty()) theme.text({24,395,440,48},message,Type::body,amber,align,true);
        else {
            theme.text({24,397,440,21},L"In your call, choose Window → StageSlice — Share this window.",
                       Type::body,muted,align);
            theme.text({24,418,440,21},L"Keep the window outside the selected area.",Type::body,muted,align);
        }
        theme.end(hwnd);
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
        output = std::make_unique<View>(theme);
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
            if (!theme.init()) return -1;
            buildControls();
            RECT initial{};
            GetWindowRect(hwnd,&initial);
            resizeForMonitor(GetDpiForWindow(hwnd),initial.left,initial.top);
            return 0;
        }
        case WM_DPICHANGED: {
            auto r = reinterpret_cast<RECT*>(lp);
            resizeForMonitor(HIWORD(wp),r->left,r->top);
            return 0;
        }
        case WM_COMMAND: command(LOWORD(wp),HIWORD(wp)); return 0;
        case WM_DRAWITEM: drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lp)); return TRUE;
        case WM_HSCROLL:
            if (!active()) {
                region.width=int(send(widthSlider,TBM_GETPOS));
                send(offsetSlider,TBM_SETRANGEMAX,TRUE,100-region.width);
                region.offset=int(send(offsetSlider,TBM_GETPOS));
                RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE | RDW_ALLCHILDREN);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            int x = GET_X_LPARAM(lp)-px(preview.x), y = GET_Y_LPARAM(lp)-px(preview.y);
            if (!active() && x>=0 && x<px(preview.w) && y>=0 && y<px(preview.h) && region.layout!=Layout::custom) {
                region.index=x*(region.layout==Layout::halves?2:3)/px(preview.w);
                layout();
            }
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            paint(BeginPaint(hwnd,&ps));
            EndPaint(hwnd,&ps);
            return 0;
        }
        case WM_PRINTCLIENT: paint(reinterpret_cast<HDC>(wp)); return 0;
        case WM_ERASEBKGND: return TRUE;
        case WM_DISPLAYCHANGE: {
            RECT current{};
            GetWindowRect(hwnd,&current);
            resizeForMonitor(GetDpiForWindow(hwnd),current.left,current.top);
            if (active()) PostMessage(hwnd,endSession,1,0);
            else refresh();
            return 0;
        }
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
            DeleteObject(listFont);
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

    HWND open(HINSTANCE instance) {
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        INITCOMMONCONTROLSEX common{sizeof(common),ICC_BAR_CLASSES};
        InitCommonControlsEx(&common);
        WNDCLASSW type{};
        type.lpfnWndProc=procedure;
        type.hInstance=instance;
        type.lpszClassName=L"StageSlice";
        type.hCursor=LoadCursor(nullptr,IDC_ARROW);
        type.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));
        if (!RegisterClassW(&type)) return nullptr;
        return CreateWindowExW(0,type.lpszClassName,L"StageSlice",WS_OVERLAPPED | WS_CAPTION | WS_MINIMIZEBOX |
            WS_SYSMENU | WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,panelWidth,panelHeight,nullptr,nullptr,instance,this);
    }
};
}

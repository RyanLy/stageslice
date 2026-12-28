#pragma once
#include "Displays.hpp"

namespace stageslice {
constexpr UINT endSession = WM_APP + 1;
class Theme;
class View {
    Theme& theme;
    HWND controls{}, window{};
    HDC buffer{};
    HBITMAP bitmap{}, original{};
    Rect source{};
    bool paused{}, pointer{}, ready{}, overlapping{};

    static LRESULT CALLBACK procedure(HWND, UINT, WPARAM, LPARAM);
    void paint();
    bool snapshot();
public:
    explicit View(Theme& style) : theme(style) {}
    bool open(HWND parent, Rect crop, Rect target, bool cursor);
    ~View();
    void pause(bool value);
};
}

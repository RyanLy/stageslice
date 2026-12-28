#pragma once
#include "Layout.hpp"
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <string_view>

namespace stageslice {
constexpr UINT32 bg = 0x181b22, card = 0x2b303a, hover = 0x373e4a, mint = 0x60efca,
    ink = 0xf2f5fa, muted = 0xbdc6d5, dim = 0x99a5b7, amber = 0xffca81;
enum class Type { body, control, action, heading, count };
enum class Button { option, position, pointer, primary, stop };

class Theme {
    template<typename T> using ComPtr = Microsoft::WRL::ComPtr<T>;
    ComPtr<ID2D1Factory> drawing;
    ComPtr<IDWriteFactory> writing;
    ComPtr<IDWriteTextFormat> fonts[int(Type::count)];
    ComPtr<ID2D1DCRenderTarget> canvas;
    ComPtr<ID2D1SolidColorBrush> brush;
    ID2D1Brush* color(UINT32 rgb, float alpha=1.f);
public:
    bool init();
    bool begin(HDC, RECT, UINT dpi, UINT32 background=bg);
    void end(HWND);
    void text(Rect, std::wstring_view, Type, UINT32,
              DWRITE_TEXT_ALIGNMENT align=DWRITE_TEXT_ALIGNMENT_CENTER, bool wrap=false);
    void header(bool running, bool paused, bool available);
    void button(Rect, Button, std::wstring_view, bool selected, UINT state, bool hot);
    void display(Rect, std::wstring_view, std::wstring_view, bool enabled, bool hot, bool focus);
    void slider(Rect, int thumb, int start, int end, bool enabled, bool hot, bool focus);
    void diagram(Rect, Rect screen, const Region&);
};
}

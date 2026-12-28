#include "Theme.hpp"
#include <array>

namespace stageslice {
namespace {
using namespace D2D1;
D2D1_RECT_F bounds(Rect r, float pad=0) {
    return RectF(r.x+pad,r.y+pad,r.right()-pad,r.bottom()-pad);
}
}

bool Theme::init() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,drawing.GetAddressOf())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(writing.GetAddressOf())))) return false;
    const float sizes[] = {14,15,16,21};
    for (int i=0;i<int(Type::count);++i) {
        auto weight = i==int(Type::body) ? DWRITE_FONT_WEIGHT_NORMAL : DWRITE_FONT_WEIGHT_SEMI_BOLD;
        if (FAILED(writing->CreateTextFormat(L"Segoe UI",nullptr,weight,DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,sizes[i],L"en-us",&fonts[i]))) return false;
        fonts[i]->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
    return true;
}

// Bind to the actual pixel surface for each paint. All drawing and type sizes are in DIPs.
bool Theme::begin(HDC dc, RECT r, UINT dpi, UINT32 background) {
    if (IsRectEmpty(&r)) return false;
    if (!canvas) {
        const auto props = RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE));
        if (FAILED(drawing->CreateDCRenderTarget(&props,&canvas))) return false;
        if (FAILED(canvas->CreateSolidColorBrush(ColorF(bg),&brush))) {
            canvas.Reset();
            return false;
        }
    }
    if (FAILED(canvas->BindDC(dc,&r))) return false;
    canvas->SetDpi(float(dpi),float(dpi));
    // Avoid RGB subpixel fringes on OLED panels and in re-scaled screenshots.
    canvas->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    canvas->BeginDraw();
    canvas->Clear(ColorF(background));
    return true;
}

void Theme::end(HWND window) {
    if (canvas->EndDraw()==D2DERR_RECREATE_TARGET) {
        brush.Reset();
        canvas.Reset();
        InvalidateRect(window,nullptr,FALSE);
    }
}

ID2D1Brush* Theme::color(UINT32 rgb, float alpha) {
    brush->SetColor(ColorF(rgb,alpha));
    return brush.Get();
}

void Theme::text(Rect r, std::wstring_view value, Type type, UINT32 rgb,
                 DWRITE_TEXT_ALIGNMENT align, bool wrap) {
    auto format = fonts[int(type)].Get();
    format->SetTextAlignment(align);
    format->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    canvas->DrawText(value.data(),UINT32(value.size()),format,bounds(r),color(rgb),D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

void Theme::header(bool running, bool paused, bool available) {
    canvas->FillRoundedRectangle(RoundedRect(RectF(24,22,48,42),4,4),color(mint));
    canvas->FillRectangle(RectF(35,22,37,42),color(bg));
    text({58,12,220,38},L"StageSlice",Type::heading,ink,DWRITE_TEXT_ALIGNMENT_LEADING);
    text({282,14,182,36},running ? (paused ? L"Paused" : L"Live") : available ? L"Ready" : L"No display",
         Type::control,running ? (paused ? amber : mint) : muted,DWRITE_TEXT_ALIGNMENT_TRAILING);
}

void Theme::button(Rect r, Button kind, std::wstring_view value, bool selected, UINT state, bool hot) {
    bool disabled = state & ODS_DISABLED, pressed = state & ODS_SELECTED;
    bool primary = kind==Button::primary;
    bool toggle = kind==Button::pointer;
    bool checked = selected && kind==Button::position;
    UINT32 face = disabled ? 0x242933 : pressed ? 0x444e5e : hot ? hover : card;
    UINT32 fg = disabled ? dim : ink;
    if (primary && !disabled) {
        face = pressed ? 0x42caa9 : hot ? 0x89f6da : mint;
        fg = bg;
    } else if (selected && !toggle) {
        face = disabled ? 0x243936 : pressed ? 0x21443f : hot ? 0x28564e : 0x203e3b;
        fg = disabled ? 0xa3c9c0 : mint;
    }
    canvas->FillRoundedRectangle(RoundedRect(bounds(r),8,8),color(face));
    if (selected && !toggle && !primary)
        canvas->DrawRoundedRectangle(RoundedRect(bounds(r,0.75f),7,7),color(fg,disabled?.4f:.75f),1.5f);
    if ((state & ODS_FOCUS) && !(state & ODS_NOFOCUSRECT))
        canvas->DrawRoundedRectangle(RoundedRect(bounds(r,3),5,5),color(primary ? bg : ink),1.5f);
    float cy = r.h*.5f;
    if (toggle) {
        float x = float(r.w-44);
        canvas->FillRoundedRectangle(RoundedRect(RectF(x,cy-9,x+34,cy+9),9,9),
                                     color(selected ? mint : dim,disabled?.55f:1.f));
        canvas->FillEllipse(Ellipse(Point2F(x+(selected?25:9),cy),6,6),color(bg));
        r.w -= 40;
    } else if (checked) {
        canvas->DrawLine(Point2F(14,cy),Point2F(18,cy+4),color(fg),2);
        canvas->DrawLine(Point2F(18,cy+4),Point2F(25,cy-5),color(fg),2);
    }
    text(r,value,primary || kind==Button::stop ? Type::action : Type::control,fg);
}

void Theme::display(Rect r, std::wstring_view name, std::wstring_view resolution,
                    bool enabled, bool hot, bool focus) {
    canvas->FillRoundedRectangle(RoundedRect(bounds(r),9,9),color(!enabled ? 0x242933 : hot ? hover : card));
    if (focus) canvas->DrawRoundedRectangle(RoundedRect(bounds(r,1),8,8),color(ink),1.5f);
    float y = r.h*.5f, x = float(r.w-20);
    auto pen = color(enabled ? ink : dim);
    canvas->DrawRoundedRectangle(RoundedRect(RectF(14,y-7,32,y+5),2,2),pen,1.5f);
    canvas->DrawLine(Point2F(23,y+5),Point2F(23,y+8),pen,1.5f);
    canvas->DrawLine(Point2F(18,y+8),Point2F(28,y+8),pen,1.5f);
    canvas->DrawLine(Point2F(x-5,y-2),Point2F(x,y+3),pen,1.6f);
    canvas->DrawLine(Point2F(x,y+3),Point2F(x+5,y-2),pen,1.6f);
    text({44,0,r.w-230,r.h},name,Type::control,enabled ? ink : muted,DWRITE_TEXT_ALIGNMENT_LEADING);
    text({r.w-180,0,140,r.h},resolution,Type::body,enabled ? muted : dim,DWRITE_TEXT_ALIGNMENT_TRAILING);
}

void Theme::slider(Rect r, int thumb, int start, int end, bool enabled, bool hot, bool focus) {
    float y = r.h*.5f;
    thumb = std::clamp(thumb,8,std::max(8,r.w-8));
    canvas->DrawLine(Point2F(float(start),y),Point2F(float(end),y),color(0x545e70),4);
    auto pen = color(enabled ? mint : dim);
    canvas->DrawLine(Point2F(float(start),y),Point2F(float(thumb),y),pen,4);
    float radius = hot ? 8.f : 7.f;
    canvas->FillEllipse(Ellipse(Point2F(float(thumb),y),radius,radius),pen);
    if (focus) canvas->DrawRoundedRectangle(RoundedRect(bounds(r,1),5,5),color(ink),1.5f);
}

void Theme::diagram(Rect frame, Rect screen, const Region& region) {
    const auto f = bounds(frame);
    const D2D1_GRADIENT_STOP stops[] = {
        {0,ColorF(0x494c9b)}, {.32f,ColorF(0xad92de)}, {.58f,ColorF(0xffb494)},
        {.66f,ColorF(0xffcfad)}, {1,ColorF(0x4c5497)}
    };
    ComPtr<ID2D1GradientStopCollection> palette;
    ComPtr<ID2D1LinearGradientBrush> sky;
    if (SUCCEEDED(canvas->CreateGradientStopCollection(stops,UINT32(std::size(stops)),&palette)) &&
        SUCCEEDED(canvas->CreateLinearGradientBrush(
            LinearGradientBrushProperties(Point2F(0,f.top),Point2F(0,f.bottom)),palette.Get(),&sky)))
        canvas->FillRectangle(f,sky.Get());
    else canvas->FillRectangle(f,color(card));

    auto point = [&](float x,float y) { return Point2F(f.left+x*frame.w,f.top+y*frame.h); };
    canvas->FillEllipse(Ellipse(point(.36f,.43f),16,16),color(0xfff7cd));
    auto ridge = [&](UINT32 rgb, std::initializer_list<D2D1_POINT_2F> points) {
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(drawing->CreatePathGeometry(&path)) || FAILED(path->Open(&sink))) return;
        sink->BeginFigure(*points.begin(),D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(points.begin()+1,UINT32(points.size()-1));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if (SUCCEEDED(sink->Close())) canvas->FillGeometry(path.Get(),color(rgb));
    };
    ridge(0x976e9a,{point(0,.42f),point(.13f,.55f),point(.22f,.49f),point(.36f,.62f),
        point(.48f,.55f),point(.55f,.6f),point(.74f,.45f),point(.9f,.55f),point(1,.47f),point(1,.66f),point(0,.66f)});
    ridge(0x514d84,{point(0,.35f),point(.24f,.6f),point(.46f,.65f),point(.56f,.68f),
        point(.87f,.32f),point(1,.44f),point(1,.69f),point(0,.69f)});
    for (int i=0;i<10;i++) {
        float x = .36f + (i%3-1)*.016f, y = .71f+i*.03f, w = .052f-i*.003f;
        canvas->DrawLine(point(x-w,y),point(x+w,y),color(0xffebc5,.75f),1.2f);
    }
    ridge(0x19294e,{point(0,.48f),point(.16f,.68f),point(.3f,.74f),point(.16f,.77f),
        point(.25f,.89f),point(.1f,.88f),point(.23f,1),point(0,1)});
    ridge(0x19294e,{point(1,.35f),point(.83f,.59f),point(.53f,.76f),point(.78f,.75f),
        point(.58f,1),point(1,1)});

    auto area = region.crop(screen);
    auto a = point(float(area.x-screen.x)/screen.w,float(area.y-screen.y)/screen.h);
    auto b = point(float(area.right()-screen.x)/screen.w,float(area.bottom()-screen.y)/screen.h);
    auto shade = color(0x080d20,.56f);
    canvas->FillRectangle(RectF(f.left,f.top,a.x,f.bottom),shade);
    canvas->FillRectangle(RectF(b.x,f.top,f.right,f.bottom),shade);
    canvas->FillRectangle(RectF(a.x,f.top,b.x,a.y),shade);
    canvas->FillRectangle(RectF(a.x,b.y,b.x,f.bottom),shade);
    canvas->DrawRoundedRectangle(RoundedRect(bounds(frame,-5),16,16),color(bg),10);
    // Mask the corners outside the rounded selection with the same shadow.
    canvas->PushAxisAlignedClip(RectF(a.x,a.y,b.x,b.y),D2D1_ANTIALIAS_MODE_ALIASED);
    canvas->DrawRoundedRectangle(RoundedRect(RectF(a.x-3,a.y-3,b.x+3,b.y+3),13,13),color(0x080d20,.56f),6);
    canvas->PopAxisAlignedClip();
    canvas->DrawRoundedRectangle(RoundedRect(RectF(a.x+1.5f,a.y+1.5f,b.x-1.5f,b.y-1.5f),9,9),color(mint),3);
}
}

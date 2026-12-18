#include "tooltip_window.hpp"
#include "window_proc.hpp"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
namespace hengam {
using Microsoft::WRL::ComPtr;
using D2D1::ColorF;
namespace {
// The card has a fixed size (logical pixels at 100% DPI). Neither the text size setting nor the
// content changes it; only the occasions switch picks between the two heights.
constexpr float kCardWidth=420;
constexpr float kCardHeight=300;       // occasions shown
constexpr float kCardHeightShort=206;  // occasions hidden
constexpr float kLineFactor=1.35f;     // text box height as a multiple of the font size
constexpr float kNumeralLeft=8;        // column of the large day numeral
constexpr float kNumeralRight=104;
}
LRESULT CALLBACK TooltipWindow::WindowProc(HWND w,UINT m,WPARAM a,LPARAM b){
    return WindowProcDispatch(w,m,a,b,&TooltipWindow::HandleMessage);
}
bool TooltipWindow::Create(GraphicsDevice& d,HINSTANCE h){
    instance_=h;device_=&d;
    WNDCLASSW cls{};
    cls.hInstance=h;cls.lpszClassName=kClassName;cls.lpfnWndProc=WindowProc;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    window_=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOREDIRECTIONBITMAP|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
        kClassName,L"هنگام",WS_POPUP,-32000,-32000,1,1,nullptr,nullptr,h,this);
    if(!window_||!SetLayeredWindowAttributes(window_,0,255,LWA_ALPHA)||!paint_.Initialize(d,h)||
       !surface_.Initialize(d)||!surface_.BindWindow(window_)) return false;
    motion_.Attach(d.CompositionDevice(),surface_.Visual(),surface_.EffectGroup());
    return true;
}
void TooltipWindow::Destroy(){
    motion_.Attach(nullptr,nullptr,nullptr);
    surface_.Shutdown();paint_.Shutdown();
    if(window_) DestroyWindow(window_);
    window_=nullptr;visible_=animatingOut_=false;
}
void TooltipWindow::EnsureTopMost(){
    if(visible_) SetWindowPos(window_,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
}
LRESULT TooltipWindow::HandleMessage(HWND w,UINT m,WPARAM a,LPARAM b){
    switch(m){
    case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
    case WM_NCHITTEST:return HTCLIENT;
    case WM_ERASEBKGND:return 1;
    case WM_TIMER:
        if(motion_.Tick()){
            KillTimer(w,1);
            if(!motion_.IsVisible()){ShowWindow(w,SW_HIDE);visible_=false;}
        }
        return 0;
    case WM_LBUTTONUP:
        if(GET_X_LPARAM(b)>=surface_.Width()-Px(126)&&
           GET_Y_LPARAM(b)>=surface_.Height()-Px(44)&&aboutHandler_) aboutHandler_();
        return 0;
    case WM_RBUTTONUP:
        if(contextMenuHandler_) contextMenuHandler_();
        return 0;
    case WM_SETCURSOR:{
        POINT p{};GetCursorPos(&p);ScreenToClient(w,&p);
        if(p.x>=surface_.Width()-Px(126)&&p.y>=surface_.Height()-Px(44)){
            SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;
        }
        break;
    }
    }
    return DefWindowProcW(w,m,a,b);
}
namespace {
RECT Position(RECT anchor,RECT monitor,int width,int height,int gap){
    MONITORINFO info{sizeof(info)};
    if(GetMonitorInfoW(MonitorFromRect(&anchor,MONITOR_DEFAULTTONEAREST),&info)) monitor=info.rcWork;
    LONG x=std::max(monitor.left+gap,std::min(anchor.right,monitor.right-gap)-width);
    LONG y=anchor.top-height-gap;
    if(y<monitor.top) y=anchor.bottom+gap;
    y=std::max(monitor.top,std::min(y,monitor.bottom-height));
    return {x,y,x+width,y+height};
}
}

bool TooltipWindow::Show(const PopoverContent& c,RECT a,RECT m,UINT dpi){
    if(!Update(c,a,m,dpi)) return false;
    animatingOut_=false;visible_=true;
    RECT r{};GetWindowRect(window_,&r);
    motion_.BeginShow(6,r.top<a.top?1:-1,125);
    ShowWindow(window_,SW_SHOWNOACTIVATE);SetTimer(window_,1,16,nullptr);
    return true;
}
bool TooltipWindow::Update(const PopoverContent& c,RECT a,RECT m,UINT dpi){
    dpi_=dpi;anchor_=a;monitor_=m;content_=c;
    int w=Px(kCardWidth),h=Px(showOccasions_?kCardHeight:kCardHeightShort);
    RECT r=Position(a,m,w,h,MulDiv(8,dpi,96));
    if(!surface_.EnsureSurface(w,h)) return false;
    auto ctx=surface_.Context();
    ctx->BeginDraw();Render(c,w,h);
    if(FAILED(ctx->EndDraw())||!surface_.Present()) return false;
    int arc=Px(24);
    HRGN bounds=CreateRoundRectRgn(0,0,w+1,h+1,arc,arc);
    if(bounds&&!SetWindowRgn(window_,bounds,FALSE)) DeleteObject(bounds);
    return SetWindowPos(window_,HWND_TOPMOST,r.left,r.top,w,h,SWP_NOACTIVATE)!=FALSE;
}
void TooltipWindow::Hide(){
    if(!visible_||animatingOut_) return;
    animatingOut_=true;
    RECT r{};GetWindowRect(window_,&r);
    motion_.BeginHide(motion_.alpha(),6,r.top<anchor_.top?1:-1,85);
    SetTimer(window_,1,16,nullptr);
}
void TooltipWindow::HideNow(){
    if(!window_) return;
    KillTimer(window_,1);motion_.HideNow();ShowWindow(window_,SW_HIDE);visible_=animatingOut_=false;
}
bool TooltipWindow::IsVisible() const{return visible_&&!animatingOut_;}
bool TooltipWindow::ContainsPoint(POINT p,int margin) const{
    RECT r{};
    if(!IsVisible()||!GetWindowRect(window_,&r)) return false;
    InflateRect(&r,margin,margin);return PtInRect(&r,p)!=FALSE;
}
// DPI scale only. The text size setting never changes the card geometry.
float TooltipWindow::LayoutScale() const{return dpi_/96.f;}
int TooltipWindow::Px(float logical) const{return int(std::lround(logical*LayoutScale()));}
void TooltipWindow::Render(const PopoverContent& c,int width,int height){
    auto ctx=surface_.Context();
    const float pixelWidth=static_cast<float>(width),pixelHeight=static_cast<float>(height);
    const float s=LayoutScale();       // pixels per logical unit
    const float k=paint_.TextScale();  // text size factor: fonts only
    const float w=pixelWidth/s,h=pixelHeight/s;
    const Palette& pal=paint_.Colors();
    ctx->Clear(ColorF(0u,0.f));
    auto rect=D2D1::RectF(s,s,pixelWidth-s,pixelHeight-s);
    paint_.FillRoundedRect(ctx,rect,12*s,ColorF(pal.background));
    paint_.DrawRoundedRect(ctx,rect,12*s,ColorF(pal.border),s);
    const UINT ink=pal.ink,gray=pal.label,red=pal.holiday,gold=pal.link;
    auto lineH=[&](float size){return size*k*kLineFactor;};
    auto make=[&](float size,DWRITE_FONT_WEIGHT weight,DWRITE_TEXT_ALIGNMENT align,DWRITE_PARAGRAPH_ALIGNMENT para){
        ComPtr<IDWriteTextFormat> f;
        f.Attach(paint_.CreateFormat(size*k*s,weight,align,para));
        return f;
    };
    // One line of text, vertically centred in a box of lineH(size). Leading is the right edge in RTL.
    auto text=[&](const std::wstring& str,float size,UINT color,float left,float right,float y,
                  DWRITE_FONT_WEIGHT weight=DWRITE_FONT_WEIGHT_NORMAL){
        auto f=make(size,weight,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        paint_.DrawText(ctx,str,f.Get(),{left*s,y*s,right*s,(y+lineH(size))*s},ColorF(color));
    };

    // Header: weekday on the right; a holiday badge sits right next to it.
    const float contentLeft=kNumeralRight+8,contentRight=w-22;
    const float weekdayH=lineH(22);
    text(c.weekday,22,c.holiday?red:ink,contentLeft,contentRight,10,DWRITE_FONT_WEIGHT_SEMI_BOLD);
    if(c.holiday){
        auto wf=make(22,DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        auto bf=make(13,DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        const float weekdayWidth=paint_.MeasureText(ctx,c.weekday,wf.Get(),(contentRight-contentLeft)*s).width/s;
        const float badgeText=paint_.MeasureText(ctx,L"تعطیل",bf.Get(),200*s).width/s;
        const float pillRight=contentRight-weekdayWidth-10,pillW=badgeText+18,pillH=lineH(13)+2;
        const float centre=10+weekdayH/2;
        auto pill=D2D1::RectF((pillRight-pillW)*s,(centre-pillH/2)*s,pillRight*s,(centre+pillH/2)*s);
        paint_.FillRoundedRect(ctx,pill,pillH/2*s,ColorF(red,0.16f));
        paint_.DrawText(ctx,L"تعطیل",bf.Get(),pill,ColorF(red));
    }

    // The three date rows; columns are sized for the largest text (140%).
    const float y0=10+weekdayH+4,rowH=lineH(15),step=rowH+3;
    auto row=[&](float y,const wchar_t* label,Date d,const std::wstring& month){
        text(label,12,gray,w-92,w-22,y+(rowH-lineH(12))/2);
        const std::wstring value=d.year>0?L"\u2066"+ToPersianDigits(FormatDate(d))+L"\u2069":std::wstring(L"—");
        text(value,15,ink,w-216,w-96,y);
        text(month,15,ink,contentLeft,w-220,y);
    };
    row(y0,L"خورشیدی",c.jalali,c.jalaliMonthName);
    row(y0+step,L"میلادی",c.gregorian,c.gregorianMonthName);
    row(y0+2*step,L"قمری",c.hijri,c.hijriMonthName);
    const float rowsEnd=y0+3*step-3;

    // Large Jalali day numeral (3x the date value size), centred on the three rows.
    if(c.jalali.year>0&&c.jalali.day>0){
        const float nh=lineH(45),centre=y0+(rowsEnd-y0)/2;
        auto nf=make(45,DWRITE_FONT_WEIGHT_BOLD,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        paint_.DrawText(ctx,ToPersianDigits(std::to_wstring(c.jalali.day)),nf.Get(),
            {kNumeralLeft*s,(centre-nh/2)*s,kNumeralRight*s,(centre+nh/2)*s},ColorF(gold));
    }

    if(showOccasions_){
        const float separatorY=rowsEnd+9;
        paint_.DrawLine(ctx,{22*s,separatorY*s},{(w-22)*s,separatorY*s},ColorF(pal.separator),s);
        float y=separatorY+9;
        const float limit=h-48;  // above the About link
        if(c.occasions.empty()){
            text(c.fromApi?L"مناسبت خاصی نیست":L"مناسبت‌ها در دسترس نیست",13,gray,22,w-22,y);
        }else{
            auto of=make(13,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_TEXT_ALIGNMENT_LEADING,DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            if(of) of->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
            const float textWidth=(w-58)*s;
            const float oneLine=paint_.MeasureText(ctx,L"مناسبت",of.Get(),textWidth).height/s;
            for(auto& o:c.occasions){
                // Only whole lines are drawn: whatever does not fit above the link is cut at a line
                // boundary. The card never grows and nothing scrolls.
                const int fit=int(std::floor((limit-y)/oneLine+0.01f));
                if(fit<1) break;
                const float full=paint_.MeasureText(ctx,o.text,of.Get(),textWidth).height/s;
                const float boxH=std::min(full,fit*oneLine);
                text(L"•",16,o.holiday?red:gold,w-34,w-22,y+(oneLine-lineH(16))/2);
                paint_.DrawText(ctx,o.text,of.Get(),{20*s,y*s,(w-38)*s,(y+boxH)*s},ColorF(o.holiday?red:ink));
                y+=boxH+4;
            }
        }
    }
    text(L"درباره هنگام",13,gold,w-126,w-22,h-44+(40-lineH(13))/2);
}
}

#include "about_window.hpp"
#include "window_proc.hpp"
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
namespace hengam {
using Microsoft::WRL::ComPtr;
using D2D1::ColorF;
LRESULT CALLBACK AboutWindow::WindowProc(HWND w,UINT m,WPARAM a,LPARAM b){
    return WindowProcDispatch(w,m,a,b,&AboutWindow::HandleMessage);
}
bool AboutWindow::Create(GraphicsDevice& d,HINSTANCE h){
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
void AboutWindow::Destroy(){
    motion_.Attach(nullptr,nullptr,nullptr);
    surface_.Shutdown();paint_.Shutdown();
    if(window_) DestroyWindow(window_);
    window_=nullptr;visible_=false;
}
void AboutWindow::EnsureTopMost(){
    if(visible_) SetWindowPos(window_,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
}
LRESULT AboutWindow::HandleMessage(HWND w,UINT m,WPARAM a,LPARAM b){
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
    case WM_LBUTTONUP:{
        POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};
        if(PtInRect(&telegramRect_,p)) ShellExecuteW(nullptr,L"open",L"https://t.me/AmirAlDev",nullptr,nullptr,SW_SHOWNORMAL);
        return 0;
    }
    case WM_SETCURSOR:{
        POINT p{};GetCursorPos(&p);ScreenToClient(w,&p);
        if(PtInRect(&telegramRect_,p)){SetCursor(LoadCursorW(nullptr,IDC_HAND));return TRUE;}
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
void AboutWindow::Show(HWND,RECT a,RECT m,UINT dpi){
    const float k=dpi/96.f;  // DPI only: the card size does not follow the text size
    int w=int(std::lround(320*k)),h=int(std::lround(240*k));
    RECT r=Position(a,m,w,h,MulDiv(8,dpi,96));
    if(!surface_.EnsureSurface(w,h)) return;
    auto ctx=surface_.Context();
    ctx->BeginDraw();Render();
    if(FAILED(ctx->EndDraw())||!surface_.Present()) return;
    int arc=int(std::lround(24*k));
    HRGN bounds=CreateRoundRectRgn(0,0,w+1,h+1,arc,arc);
    if(bounds&&!SetWindowRgn(window_,bounds,FALSE)) DeleteObject(bounds);
    SetWindowPos(window_,HWND_TOPMOST,r.left,r.top,w,h,SWP_NOACTIVATE);
    visible_=true;motion_.BeginShow(6,r.top<a.top?1:-1);
    ShowWindow(window_,SW_SHOWNOACTIVATE);SetTimer(window_,1,16,nullptr);
}
void AboutWindow::Hide(){
    if(!visible_) return;
    KillTimer(window_,1);motion_.HideNow();ShowWindow(window_,SW_HIDE);visible_=false;
}
bool AboutWindow::ScreenRect(RECT& out) const{return visible_&&GetWindowRect(window_,&out);}
void AboutWindow::Render(){
    auto ctx=surface_.Context();
    const float s=surface_.Width()/320.f;  // DPI only
    const float k=paint_.TextScale();      // text size only
    const Palette& pal=paint_.Colors();
    ctx->Clear(ColorF(0u,0.f));
    auto box=D2D1::RectF(s,s,319*s,239*s);
    paint_.FillRoundedRect(ctx,box,12*s,ColorF(pal.background));
    paint_.DrawRoundedRect(ctx,box,12*s,ColorF(pal.border),s);
    auto line=[&](const std::wstring& str,float y,float size,UINT color,float half=20,bool wrap=false){
        ComPtr<IDWriteTextFormat> f;
        f.Attach(paint_.CreateFormat(size*k*s,size>20?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
        if(f&&wrap) f->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        paint_.DrawText(ctx,str,f.Get(),{14*s,(y-half)*s,306*s,(y+half)*s},ColorF(color));
    };
    line(L"هنگام",38,24,pal.ink,26);
    line(L"نسخه ۱.۰.۰",70,12,pal.subtle);
    line(L"تقویم سبک برای نوار وظیفه ویندوز ۱۱",106,13,pal.ink,26,true);
    paint_.DrawLine(ctx,{54*s,136*s},{266*s,136*s},ColorF(pal.separator),s);
    line(L"ساخته‌شده توسط AmirAl",158,12,pal.subtle);
    // Clickable Telegram line; the hit area follows the measured text.
    const std::wstring telegram=L"\u2066Telegram · @AmirAlDev\u2069";
    {
        ComPtr<IDWriteTextFormat> f;
        f.Attach(paint_.CreateFormat(12*k*s,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_TEXT_ALIGNMENT_CENTER,DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
        const float half=paint_.MeasureText(ctx,telegram,f.Get(),300*s).width/2+8*s;
        telegramRect_={LONG(160*s-half),LONG(167*s),LONG(160*s+half),LONG(195*s)};
    }
    line(telegram,181,12,pal.subtle);
    line(L"داده‌ها از time.ir",205,12,pal.subtle);
}
}

#include "splash.hpp"
#include "setup_resources.hpp"
namespace hengam {
namespace {
// Icon creation accepts PNG data, so no image library is needed.
HICON LoadSplashImage(HINSTANCE h,int size){
    HRSRC resource=FindResourceW(h,MAKEINTRESOURCEW(IDR_SPLASH_ICON),RT_RCDATA);
    if(!resource) return nullptr;
    HGLOBAL memory=LoadResource(h,resource);
    auto bytes=memory?static_cast<BYTE*>(LockResource(memory)):nullptr;
    if(!bytes) return nullptr;
    return CreateIconFromResourceEx(bytes,SizeofResource(h,resource),TRUE,0x00030000,size,size,LR_DEFAULTCOLOR);
}
}
bool SplashWindow::Create(HINSTANCE h){
    instance_=h;
    WNDCLASSW cls{};cls.hInstance=h;cls.lpfnWndProc=WindowProc;
    cls.lpszClassName=L"HengamSetup";cls.hCursor=LoadCursorW(nullptr,IDC_WAIT);
    cls.hIcon=LoadIconW(h,MAKEINTRESOURCEW(IDI_SETUP_ICON));
    if(!RegisterClassW(&cls)) return false;
    const int dpi=static_cast<int>(GetDpiForSystem());
    const int width=MulDiv(420,dpi,96),height=MulDiv(260,dpi,96),arc=MulDiv(32,dpi,96);
    int x=(GetSystemMetrics(SM_CXSCREEN)-width)/2,y=(GetSystemMetrics(SM_CYSCREEN)-height)/2;
    window_=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW,cls.lpszClassName,
        L"",WS_POPUP,x,y,width,height,nullptr,nullptr,h,nullptr);
    if(!window_) return false;
    HRGN region=CreateRoundRectRgn(0,0,width+1,height+1,arc,arc);
    if(!SetWindowRgn(window_,region,FALSE)) DeleteObject(region);
    return SetLayeredWindowAttributes(window_,0,255,LWA_ALPHA)!=FALSE;
}
void SplashWindow::Show(const wchar_t* msg){
    if(!window_) return;
    SetWindowTextW(window_,msg);ShowWindow(window_,SW_SHOWNORMAL);UpdateWindow(window_);
}
void SplashWindow::PumpMessages(){
    MSG m{};
    while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
}
void SplashWindow::Close(){if(window_) DestroyWindow(window_);window_=nullptr;}
LRESULT CALLBACK SplashWindow::WindowProc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_PAINT){
        PAINTSTRUCT ps{};auto dc=BeginPaint(w,&ps);
        RECT client{};GetClientRect(w,&client);FillRect(dc,&client,GetSysColorBrush(COLOR_WINDOW));
        SetBkMode(dc,TRANSPARENT);
        const int dpi=static_cast<int>(GetDpiForWindow(w));
        auto px=[dpi](int value){return MulDiv(value,dpi,96);};
        HINSTANCE module=GetModuleHandleW(nullptr);
        HICON image=LoadSplashImage(module,px(56));
        DrawIconEx(dc,px(182),px(32),image?image:LoadIconW(module,MAKEINTRESOURCEW(IDI_SETUP_ICON)),
            px(56),px(56),0,nullptr,DI_NORMAL);
        if(image) DestroyIcon(image);
        auto line=[&](const wchar_t* s,int y,int size,COLORREF color){
            auto f=CreateFontW(-px(size),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
            auto prev=SelectObject(dc,f);SetTextColor(dc,color);
            RECT r{0,px(y),client.right,px(y+56)};DrawTextW(dc,s,-1,&r,DT_CENTER|DT_RTLREADING|DT_VCENTER|DT_SINGLELINE);
            SelectObject(dc,prev);DeleteObject(f);
        };
        wchar_t message[256]{};GetWindowTextW(w,message,256);
        line(L"هنگام",96,32,RGB(43,43,43));line(message,157,17,RGB(96,96,96));
        EndPaint(w,&ps);return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
}

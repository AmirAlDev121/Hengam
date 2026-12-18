#include "taskbar_clock_locator.hpp"
#include <algorithm>
#include <cstdlib>
#include <cwchar>
namespace hengam {
namespace {
struct Search {RECT bar,clock;UINT dpi;};
BOOL CALLBACK Child(HWND w,LPARAM data){
    auto& s=*reinterpret_cast<Search*>(data);
    wchar_t name[128]{};GetClassNameW(w,name,128);
    RECT r{};
    if(!IsWindowVisible(w)||!GetWindowRect(w,&r)||IsRectEmpty(&r)) return TRUE;
    if(!wcscmp(name,L"TrayClockWClass")||!wcscmp(name,L"ClockButton")){
        s.clock=r;return FALSE;
    }
    if(!wcscmp(name,L"Windows.UI.Composition.DesktopWindowContentBridge")&&
       r.right-r.left<=MulDiv(152,s.dpi,96)&&r.right-r.left>=MulDiv(50,s.dpi,96)&&
       abs(s.bar.right-r.right)<MulDiv(40,s.dpi,96)) s.clock=r;
    return TRUE;
}
void Locate(HWND w,std::vector<ClockPlacement>& result){
    RECT bar{};
    MONITORINFO m{sizeof(m)};
    if(!w||!GetWindowRect(w,&bar)||IsRectEmpty(&bar)||
       !GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&m)) return;
    UINT dpi=GetDpiForWindow(w);
    if(!dpi) dpi=96;
    Search s{bar,bar,dpi};
    // A right-to-left (e.g. Persian display language) taskbar has its clock on the left.
    if(GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_LAYOUTRTL) s.clock.right=std::min(bar.right,bar.left+MulDiv(120,dpi,96));
    else s.clock.left=std::max(bar.left,bar.right-MulDiv(120,dpi,96));
    EnumChildWindows(w,Child,reinterpret_cast<LPARAM>(&s));
    result.push_back({w,s.clock,m.rcMonitor,dpi,true,IsWindowVisible(w)&&!IsIconic(w)});
}
BOOL CALLBACK Secondary(HWND w,LPARAM data){
    wchar_t name[128]{};GetClassNameW(w,name,128);
    if(!wcscmp(name,L"Shell_SecondaryTrayWnd")) Locate(w,*reinterpret_cast<std::vector<ClockPlacement>*>(data));
    return TRUE;
}
}
void TaskbarClockLocator::Start(){Placements();}
void TaskbarClockLocator::Stop(){cache_.clear();refresh_=0;}
std::vector<ClockPlacement> TaskbarClockLocator::Placements(){
    auto now=GetTickCount64();
    if(now>=refresh_){
        refresh_=now+500;cache_.clear();
        Locate(FindWindowW(L"Shell_TrayWnd",nullptr),cache_);
        EnumWindows(Secondary,reinterpret_cast<LPARAM>(&cache_));
    }
    return cache_;
}
}

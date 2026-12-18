#include "tray_icon.hpp"
#include "app_messages.hpp"
namespace hengam {
bool TrayIcon::Add(HWND w,HICON icon,const std::wstring& tip){
    data_={};data_.cbSize=sizeof(data_);data_.hWnd=w;data_.uID=1;
    data_.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
    data_.hIcon=icon;data_.uCallbackMessage=kTrayCallbackMessage;
    wcsncpy_s(data_.szTip,tip.c_str(),_TRUNCATE);
    added_=Shell_NotifyIconW(NIM_ADD,&data_)!=FALSE;
    return added_;
}
void TrayIcon::Remove(){
    if(added_) Shell_NotifyIconW(NIM_DELETE,&data_);
    added_=false;
}
}

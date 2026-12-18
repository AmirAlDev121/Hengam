#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <wrl/client.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cstring>
#include "install.hpp"
namespace hengam {
namespace {
using Path=std::filesystem::path;
Path Known(REFKNOWNFOLDERID id){
    PWSTR dir=nullptr;
    if(FAILED(SHGetKnownFolderPath(id,KF_FLAG_CREATE,nullptr,&dir))) return {};
    Path p(dir);CoTaskMemFree(dir);return p;
}
bool ReadPayload(std::vector<char>& data){
    wchar_t file[32768]{};
    if(!GetModuleFileNameW(nullptr,file,32768)) return false;
    std::ifstream in(Path(file),std::ios::binary|std::ios::ate);
    constexpr char magic[]="HENGAMPG1";
    constexpr std::streamoff trailer=sizeof(magic)-1+sizeof(uint64_t);
    std::streamoff length=in.tellg();
    if(length<=trailer) return false;
    in.seekg(length-trailer);
    char tag[sizeof(magic)-1]{};
    uint64_t size=0;
    if(!in.read(tag,sizeof(tag))||std::memcmp(magic,tag,sizeof(tag))!=0||
       !in.read(reinterpret_cast<char*>(&size),sizeof(size))||size<64||size>256ull*1024*1024||
       size>=uint64_t(length-trailer)) return false;
    in.seekg(length-trailer-std::streamoff(size));
    data.resize(size_t(size));
    return in.read(data.data(),std::streamsize(size))&&data[0]=='M'&&data[1]=='Z';
}
bool WriteProgram(const Path& path,const std::vector<char>& bytes){
    Path temp=path;temp+=L".new";
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return false;
    DWORD count=0;
    bool ok=WriteFile(file,bytes.data(),DWORD(bytes.size()),&count,nullptr)&&count==bytes.size()&&FlushFileBuffers(file);
    CloseHandle(file);
    if(ok&&MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temp.c_str());return false;
}
bool Shortcut(const Path& path,const Path& dest){
    Microsoft::WRL::ComPtr<IShellLinkW> link;
    Microsoft::WRL::ComPtr<IPersistFile> persist;
    return SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))&&
        SUCCEEDED(link->SetPath(path.c_str()))&&SUCCEEDED(link->SetDescription(L"Hengam"))&&
        SUCCEEDED(link->SetWorkingDirectory(path.parent_path().c_str()))&&SUCCEEDED(link.As(&persist))&&
        SUCCEEDED(persist->Save(dest.c_str(),TRUE));
}
}
InstallResult InstallHengam() try {
    std::vector<char> data;
    if(!ReadPayload(data)) return {false,L"فایل نصب ناقص است."};
    auto base=Known(FOLDERID_LocalAppData),menu=Known(FOLDERID_Programs);
    if(base.empty()||menu.empty()) return {false,L"پوشه نصب پیدا نشد."};
    auto dir=base/L"Programs"/L"Hengam";
    std::filesystem::create_directories(dir);
    auto path=dir/L"hengam.exe";
    if(!WriteProgram(path,data)) return {false,L"هنگام را ببندید و نصب را دوباره اجرا کنید."};
    if(!Shortcut(path,menu/L"Hengam.lnk")) return {false,L"میانبر ساخته نشد."};
    auto cmd=L"\""+path.wstring()+L"\"";
    if(RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",L"Hengam",
        REG_SZ,cmd.c_str(),DWORD((cmd.size()+1)*sizeof(wchar_t)))!=ERROR_SUCCESS)
        return {false,L"ثبت اجرای خودکار ممکن نشد."};
    if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",path.c_str(),L"--after-install",dir.c_str(),SW_SHOWNORMAL))<=32)
        return {false,L"راه‌اندازی هنگام ممکن نشد."};
    return {true,{}};
}catch(...){return {false,L"نصب هنگام ممکن نشد."};}
}

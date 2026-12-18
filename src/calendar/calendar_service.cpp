#include <windows.h>
#include <winhttp.h>
#include <shlobj.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include "calendar_service.hpp"
namespace hengam {
namespace {
using W=std::wstring;
using V=std::wstring_view;

W DecodeUtf8(const std::string& str){
    int n=static_cast<int>(str.size());
    W out(MultiByteToWideChar(CP_UTF8,0,str.data(),n,nullptr,0),0);
    if(!out.empty()) MultiByteToWideChar(CP_UTF8,0,str.data(),n,out.data(),int(out.size()));
    return out;
}
W Utf8ToWide(const std::string& str){return DecodeUtf8(str);}
std::string WideToUtf8(const W& str){
    int n=int(str.size());
    std::string out(WideCharToMultiByte(CP_UTF8,0,str.data(),n,nullptr,0,nullptr,nullptr),0);
    WideCharToMultiByte(CP_UTF8,0,str.data(),n,out.data(),int(out.size()),nullptr,nullptr);
    return out;
}
void AppendCodePoint(W& s,unsigned long v){
    if(v>0x10ffff||(v>=0xd800&&v<=0xdfff)||!v) return;
    if(v>0xffff){v-=0x10000;s+=wchar_t(0xd800+(v>>10));v=0xdc00+(v&1023);}
    s+=wchar_t(v);
}
int DigitValue(wchar_t c){
    for(int z:{48,0x6f0,0x660}) if(c>=z&&c<z+10) return c-z;
    return -1;
}
bool IsAsciiLetter(wchar_t c){return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');}
bool IsBidiMark(wchar_t c){return c==0x200e||c==0x200f||(c>=0x202a&&c<=0x202e)||(c>=0x2066&&c<=0x2069);}
bool IsHtmlSpace(wchar_t c){return iswspace(c)||c==0xa0||IsBidiMark(c);}
W Trim(V v){
    W s;
    bool gap=false;
    for(auto c:v){
        if(IsBidiMark(c)) continue;
        if(IsHtmlSpace(c)){gap=!s.empty();continue;}
        if(gap) s+=L' ';
        gap=false;s+=c;
    }
    return s;
}
W DecodeEntities(V v){
    W out;
    for(size_t i=0;i<v.size();++i){
        if(v[i]!=L'&'){out+=v[i];continue;}
        auto e=v.substr(i,16).find(L';');
        if(e==V::npos){out+=L'&';continue;}
        W name(v.substr(i+1,e-1));
        if(name==L"amp") out+=L'&';
        else if(name==L"nbsp") out+=L' ';
        else if(name==L"zwnj") out+=L'\u200c';
        else if(name==L"lt") out+=L'<';
        else if(name==L"gt") out+=L'>';
        else if(name==L"quot") out+=L'"';
        else if(name==L"apos") out+=L'\'';
        else if(name[0]==L'#'){
            bool hex=name.size()>1&&(name[1]==L'x'||name[1]==L'X');
            AppendCodePoint(out,wcstoul(name.c_str()+(hex?2:1),nullptr,hex?16:10));
        }else if(name!=L"rlm"&&name!=L"lrm") out.append(v.substr(i,e+1));
        i+=e;
    }
    return out;
}
// Position of the '>' that ends a tag; a '>' inside a quoted attribute does not count.
size_t TagClose(V h,size_t p){
    wchar_t quote=0;
    for(;p<h.size();++p){
        const wchar_t c=h[p];
        if(quote){if(c==quote) quote=0;}
        else if(c==L'"'||c==L'\'') quote=c;
        else if(c==L'>') return p;
    }
    return V::npos;
}
W TextOf(V html){
    W s;
    for(size_t i=0;i<html.size();++i){
        if(html[i]!=L'<'){s+=html[i];continue;}
        if(html.substr(i,4)==L"<!--"){
            i=html.find(L"-->",i+4);
            if(i==V::npos) break;
            i+=2;continue;
        }
        const wchar_t next=i+1<html.size()?html[i+1]:L'\0';
        if(!IsAsciiLetter(next)&&next!=L'/'&&next!=L'!'){s+=L'<';continue;}
        i=TagClose(html,i+1);
        if(i==V::npos) break;
        s+=L' ';
    }
    return Trim(DecodeEntities(s));
}
W ComparisonKey(V text){
    W out;
    for(auto c:text) if(!IsHtmlSpace(c)&&c!=0x200c&&c!=L':') out+=c==L'ي'?L'ی':c==L'ك'?L'ک':c;
    return out;
}
struct TagInfo {V name,raw;size_t end=0;bool close=false;};
struct ElementRange {TagInfo tag;V body;size_t end=0;};
bool ReadTagAt(V h,size_t i,TagInfo& t){
    if(i>=h.size()||h[i]!=L'<') return false;
    size_t b=i+1;
    t.close=b<h.size()&&h[b]==L'/';
    if(t.close) ++b;
    auto e=h.find_first_of(L" \t\r\n/>",b);
    if(e==V::npos) return false;
    t.name=h.substr(b,e-b);
    e=TagClose(h,e);
    if(e==V::npos) return false;
    t.end=e+1;t.raw=h.substr(i,t.end-i);
    return true;
}
// Next '<' that opens a real tag: comments and a literal '<' in text are skipped.
size_t FindTag(V h,size_t p){
    while((p=h.find(L'<',p))!=V::npos){
        if(h.substr(p,4)==L"<!--"){
            p=h.find(L"-->",p+4);
            if(p==V::npos) break;
            p+=3;continue;
        }
        size_t b=p+1;
        if(b<h.size()&&h[b]==L'/') ++b;
        if(b<h.size()&&IsAsciiLetter(h[b])) return p;
        ++p;
    }
    return V::npos;
}
// Void and self-closing elements have no end tag.
bool IsEmptyElement(const TagInfo& t){
    if(t.raw.size()>=2&&t.raw[t.raw.size()-2]==L'/') return true;
    for(V name:{V(L"area"),V(L"base"),V(L"br"),V(L"col"),V(L"embed"),V(L"hr"),V(L"img"),
                V(L"input"),V(L"link"),V(L"meta"),V(L"source"),V(L"track"),V(L"wbr")})
        if(t.name==name) return true;
    return false;
}
// Script and style contents are not markup: move p to their end tag.
bool SkipRawText(V h,const TagInfo& t,size_t& p){
    if(t.close||(t.name!=L"script"&&t.name!=L"style")) return true;
    p=h.find(L"</"+W(t.name),p);
    return p!=V::npos;
}
bool FindElementEnd(V h,TagInfo t,ElementRange& r){
    if(IsEmptyElement(t)){r={t,V{},t.end};return true;}
    int depth=1;
    for(size_t p=t.end;(p=FindTag(h,p))!=V::npos;){
        TagInfo sub;
        if(!ReadTagAt(h,p,sub)) return false;
        if(sub.name==t.name&&(sub.close||!IsEmptyElement(sub))){
            depth+=sub.close?-1:1;
            if(!depth){r={t,h.substr(t.end,p-t.end),sub.end};return true;}
        }
        p=sub.end;
        if(sub.name!=t.name&&!SkipRawText(h,sub,p)) return false;
    }
    return false;
}
bool NextSiblingElement(V h,size_t p,ElementRange& r){
    TagInfo t;
    p=FindTag(h,p);
    return p!=V::npos&&ReadTagAt(h,p,t)&&!t.close&&FindElementEnd(h,t,r);
}
bool FindElementWithText(V h,V name,V label,ElementRange& r){
    const W key=ComparisonKey(label);
    for(size_t p=0;(p=FindTag(h,p))!=V::npos;){
        TagInfo t;
        if(!ReadTagAt(h,p,t)){++p;continue;}
        p=t.end;
        if(t.name==name&&!t.close&&FindElementEnd(h,t,r)&&ComparisonKey(TextOf(r.body))==key) return true;
        if(!SkipRawText(h,t,p)) break;
    }
    return false;
}
bool PlausibleDate(Date d){return d.year>=900&&d.year<=9999&&d.month>=1&&d.month<=12&&d.day>=1&&d.day<=31;}
bool ParseThreeNumbers(V v,Date& d){
    int a[3]{},n=0;
    bool in=false;
    for(auto c:v){
        int k=DigitValue(c);
        if(k<0){in=false;continue;}
        if(!in&&++n>3) return false;
        in=true;
        if((a[n-1]=a[n-1]*10+k)>9999) return false;
    }
    if(n!=3) return false;
    if(a[2]>100) std::swap(a[0],a[2]);
    d={a[0],a[1],a[2]};
    return PlausibleDate(d);
}
W MonthNameFromLine(V v){
    size_t i=0;
    while(i<v.size()&&DigitValue(v[i])<0) ++i;
    if(i==v.size()) return Trim(v);
    while(i<v.size()&&DigitValue(v[i])>=0) ++i;
    size_t start=i;
    while(i<v.size()&&DigitValue(v[i])<0) ++i;
    return Trim(v.substr(start,i-start));
}
W StripTrailingBracket(W s){
    if(!s.empty()&&s.back()==L']'){
        auto p=s.rfind(L'[');
        if(p!=W::npos) s.resize(p);
    }
    return Trim(s);
}
W Attribute(V raw,V key){
    auto p=raw.find(L" "+W(key)+L"=");
    if(p==V::npos) return {};
    p+=key.size()+2;
    if(p>=raw.size()) return {};
    auto q=raw[p++];
    auto end=raw.find(q,p);
    return end==V::npos?W{}:DecodeEntities(raw.substr(p,end-p));
}
W HrefOf(V v){return Attribute(v,L"href");}
W TitleOf(V v){return Attribute(v,L"title");}
bool ParseOccasions(V h,CalendarSnapshot& s){
    ElementRange title,list,item;
    if(!FindElementWithText(h,L"h2",L"مناسبت‌های امروز",title)) return false;
    size_t after=title.end;
    do{
        if(!NextSiblingElement(h,after,list)) return false;
        after=list.end;
    }while(list.tag.name!=L"div");
    size_t p=0;
    while(NextSiblingElement(list.body,p,item)){
        p=item.end;
        if(item.tag.name!=L"a"&&item.tag.name!=L"div") continue;
        Occasion o;
        o.text=StripTrailingBracket(TextOf(item.body));
        if(o.text.empty()) o.text=TitleOf(item.tag.raw);
        o.url=HrefOf(item.tag.raw);
        o.holiday=Attribute(item.tag.raw,L"class").find(L"__holiday")!=W::npos;
        s.holiday|=o.holiday;
        if(!o.text.empty()) s.occasions.push_back(o);
    }
    return FindTag(list.body,p)==V::npos;
}
bool ParseThreeDates(V h,CalendarSnapshot& s){
    auto read=[&](V label,Date& d,W& name){
        ElementRange a,b,c;
        if(!FindElementWithText(h,L"p",label,a)||!NextSiblingElement(h,a.end,b)||b.tag.name!=L"p"||
           !ParseThreeNumbers(TextOf(b.body),d)||!NextSiblingElement(h,b.end,c)||c.tag.name!=L"p") return false;
        name=MonthNameFromLine(TextOf(c.body));
        return true;
    };
    W month;
    return read(L"تاریخ خورشیدی",s.jalali,s.jalaliMonthName)&&read(L"تاریخ میلادی",s.gregorian,month)&&
           read(L"تاریخ قمری",s.hijri,s.hijriMonthName);
}
CalendarSnapshot ParseTodayPage(V h){
    CalendarSnapshot s;
    s.valid=ParseThreeDates(h,s)&&ParseOccasions(h,s);
    return s;
}
struct Internet {
    HINTERNET h;
    ~Internet(){if(h) WinHttpCloseHandle(h);}
};
std::string HttpGetToday(){
    Internet session{WinHttpOpen(L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) Hengam/1.0",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if(!session.h) return {};
    WinHttpSetTimeouts(session.h,3500,3500,5000,5000);
    Internet host{WinHttpConnect(session.h,L"www.time.ir",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h) return {};
    Internet req{WinHttpOpenRequest(host.h,L"GET",L"/today",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE)};
    DWORD flags=WINHTTP_DECOMPRESSION_FLAG_ALL;
    if(!req.h) return {};
    WinHttpSetOption(req.h,WINHTTP_OPTION_DECOMPRESSION,&flags,sizeof(flags));
    if(!WinHttpSendRequest(req.h,L"Accept: text/html\r\nAccept-Language: fa-IR,fa;q=0.9\r\n",DWORD(-1),nullptr,0,0,0)||
       !WinHttpReceiveResponse(req.h,nullptr)) return {};
    DWORD status=0,len=sizeof(status);
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&status,&len,nullptr)||status!=200) return {};
    std::string html;
    auto start=GetTickCount64();
    while(html.size()<4*1024*1024&&GetTickCount64()-start<15000){
        char buffer[16384];
        DWORD n=0;
        if(!WinHttpReadData(req.h,buffer,sizeof(buffer),&n)) break;
        if(!n) return html;
        html.append(buffer,n);
    }
    return {};
}
CalendarSnapshot FetchToday(){return ParseTodayPage(Utf8ToWide(HttpGetToday()));}
bool Current(const CalendarSnapshot& s){
    SYSTEMTIME t{};GetLocalTime(&t);
    auto g=s.gregorian;
    return s.valid&&g.year==t.wYear&&g.month==t.wMonth&&g.day==t.wDay;
}
using Path=std::filesystem::path;
Path CacheFilePath(){
    PWSTR dir=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir))) return {};
    Path p(dir);CoTaskMemFree(dir);
    return p/L"Hengam"/L"today.json";
}
std::string ReadCacheFile(){
    std::ifstream f(CacheFilePath(),std::ios::binary|std::ios::ate);
    std::streamoff size=f.tellg();
    if(size<=0||size>1048576) return {};
    std::string data(static_cast<size_t>(size),0);
    f.seekg(0);
    return f.read(data.data(),size)?data:std::string{};
}
void WriteCacheFile(const std::string& data){
    auto path=CacheFilePath();
    if(path.empty()) return;
    std::filesystem::create_directories(path.parent_path());
    auto tmp=path;tmp+=L".tmp";
    std::ofstream out(tmp,std::ios::binary);
    out.write(data.data(),data.size());out.close();
    if(out) MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
void AppendJsonString(W& out,V value){
    out+=L'"';
    for(auto c:value){
        if(c==L'"'||c==L'\\') out+=L'\\';
        out+=c<32?L' ':c;
    }
    out+=L'"';
}
void AppendJsonDate(W& out,Date d){AppendJsonString(out,FormatDate(d));}
W EncodeSnapshotJson(const CalendarSnapshot& s){
    W j=L"{\"gregorian\":";AppendJsonDate(j,s.gregorian);
    j+=L",\"jalali\":";AppendJsonDate(j,s.jalali);
    j+=L",\"hijri\":";AppendJsonDate(j,s.hijri);
    j+=L",\"jalaliMonth\":";AppendJsonString(j,s.jalaliMonthName);
    j+=L",\"hijriMonth\":";AppendJsonString(j,s.hijriMonthName);
    j+=L",\"holiday\":";j+=s.holiday?L"true":L"false";
    j+=L",\"occasions\":[";
    for(auto& o:s.occasions){
        if(j.back()!=L'[') j+=L',';
        j+=L"{\"text\":";AppendJsonString(j,o.text);
        j+=L",\"url\":";AppendJsonString(j,o.url);
        j+=L",\"holiday\":";j+=o.holiday?L"true}":L"false}";
    }
    return j+L"]}";
}
// Only accept the schema and field order emitted above.
using JsonValue=W;
struct JsonReader {
    V v;
    bool take(V token){
        if(v.substr(0,token.size())!=token) return false;
        v.remove_prefix(token.size());return true;
    }
    bool string(JsonValue& out){
        if(!take(L"\"")) return false;
        while(!v.empty()){
            if(take(L"\"")) return true;
            if(take(L"\\")&&(v.empty()||(v.front()!=L'\\'&&v.front()!=L'"'))) return false;
            if(v.front()<32) return false;
            out+=v.front();v.remove_prefix(1);
        }
        return false;
    }
    bool date(Date& d){W value;return string(value)&&ParseThreeNumbers(value,d)&&value==FormatDate(d);}
    bool flag(bool& f){f=take(L"true");return f||take(L"false");}
};
CalendarSnapshot DecodeSnapshotJson(V data){
    JsonReader r{data};CalendarSnapshot s;
    if(!r.take(L"{\"gregorian\":")||!r.date(s.gregorian)||!r.take(L",\"jalali\":")||!r.date(s.jalali)||
       !r.take(L",\"hijri\":")||!r.date(s.hijri)||!r.take(L",\"jalaliMonth\":")||!r.string(s.jalaliMonthName)||
       !r.take(L",\"hijriMonth\":")||!r.string(s.hijriMonthName)||!r.take(L",\"holiday\":")||!r.flag(s.holiday)||
       !r.take(L",\"occasions\":[")) return {};
    while(!r.take(L"]}")){
        Occasion o;
        if((!s.occasions.empty()&&!r.take(L","))||!r.take(L"{\"text\":")||!r.string(o.text)||
           !r.take(L",\"url\":")||!r.string(o.url)||!r.take(L",\"holiday\":")||!r.flag(o.holiday)||!r.take(L"}")) return {};
        s.occasions.push_back(o);
    }
    s.valid=r.v.empty();return s;
}
void WriteCachedSnapshot(const CalendarSnapshot& s){WriteCacheFile(WideToUtf8(EncodeSnapshotJson(s)));}
}
struct CalendarService::Impl {
    std::mutex mutex;
    std::condition_variable cv;
    std::thread worker;
    bool stop=false,pending=false,busy=false,waiting=false;
    int failures=0;
    CalendarSnapshot snapshot;
    CalendarSnapshot LoadCachedDay(){return DecodeSnapshotJson(Utf8ToWide(ReadCacheFile()));}
    void Run(){
        HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        std::unique_lock<std::mutex> lock(mutex);
        while(!stop){
            cv.wait(lock,[&]{return stop||pending;});
            if(stop) break;
            pending=false;busy=true;lock.unlock();
            CalendarSnapshot day;
            try{day=LoadCachedDay();}catch(...){}
            if(!Current(day)){
                try{day=FetchToday();if(Current(day)) WriteCachedSnapshot(day);}catch(...){}
            }
            lock.lock();busy=false;
            if(Current(day)){snapshot=std::move(day);failures=0;}
            else{
                pending=true;
                failures=std::min(failures+1,6);
                waiting=true;
                cv.wait_for(lock,std::chrono::seconds(std::min(60,2<<(failures-1))),[&]{return stop;});
                waiting=false;
            }
        }
        lock.unlock();
        if(SUCCEEDED(hr)) CoUninitialize();
    }
};
CalendarService::CalendarService():impl_(std::make_unique<Impl>()){}
CalendarService::~CalendarService(){Stop();}
void CalendarService::Start(){
    auto& p=*impl_;
    if(p.worker.joinable()) return;
    p.stop=false;p.pending=true;p.worker=std::thread(&Impl::Run,&p);
}
void CalendarService::Stop(){
    auto& p=*impl_;
    {std::lock_guard<std::mutex> guard(p.mutex);p.stop=true;p.pending=false;}
    p.cv.notify_one();
    if(p.worker.joinable()) p.worker.join();
}
void CalendarService::RequestToday(){
    auto& p=*impl_;std::lock_guard<std::mutex> guard(p.mutex);
    if(!p.stop&&!p.busy&&!p.pending&&!Current(p.snapshot)){p.pending=true;p.cv.notify_one();}
}
CalendarSnapshot CalendarService::Snapshot() const{
    std::lock_guard<std::mutex> guard(impl_->mutex);return impl_->snapshot;
}
bool CalendarService::IsPending() const{
    std::lock_guard<std::mutex> guard(impl_->mutex);return impl_->busy||(impl_->pending&&!impl_->waiting);
}
}

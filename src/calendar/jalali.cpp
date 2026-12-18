#include "jalali.hpp"
#include <array>
#include <cwchar>
namespace hengam {
namespace {
int serial(int y,int m,int d) {
    constexpr std::array<int,13> start{0,31,59,90,120,151,181,212,243,273,304,334,365};
    if(y<1600||y>9999||m<1||m>12||d<1) return -1;
    bool leap=y%4==0&&(y%100!=0||y%400==0);
    if(d>start[m]-start[m-1]+(m==2&&leap)) return -1;
    --y;
    return y*365+y/4-y/100+y/400+start[m-1]+(m>2&&leap)+d-1;
}
}
Date GregorianToJalali(int y,int m,int d) {
    int day=serial(y,m,d);
    if(day<0) return {};
    int n=day-serial(1600,3,20)+12053;
    int year=946+33*(n/12053);
    n%=12053;
    year+=4*(n/1461);
    n%=1461;
    if(n>=366){year+=(n-1)/365;n=(n-1)%365;}
    if(n<186) return {year,n/31+1,n%31+1};
    return {year,7+(n-186)/30,1+(n-186)%30};
}
Date GregorianToHijri(int y,int m,int d) {
    int day=serial(y,m,d);
    if(day<0) return {};
    // 19 July 622 in the proleptic Gregorian calendar.
    int n=day-227014;
    int year=1+30*(n/10631);
    n%=10631;
    for(;;++year){
        int length=354+((11*year+14)%30<11);
        if(n<length) break;
        n-=length;
    }
    int month=1;
    while(month<12 && n>=29+month%2){n-=29+month%2;++month;}
    return {year,month,n+1};
}
std::wstring FormatDate(const Date& date){
    wchar_t result[32]{};
    swprintf_s(result,L"%04d/%02d/%02d",date.year,date.month,date.day);
    return result;
}
std::wstring ToPersianDigits(std::wstring_view text){
    std::wstring out(text);
    for(auto& c:out) if(c>=L'0'&&c<=L'9') c=L"۰۱۲۳۴۵۶۷۸۹"[c-L'0'];
    return out;
}
}

#include <windows.h>
#include "native_calendar.hpp"
namespace hengam {
namespace {
const wchar_t* JalaliMonthName(int m){
    static const wchar_t* const a[]={L"",L"فروردین",L"اردیبهشت",L"خرداد",L"تیر",L"مرداد",L"شهریور",L"مهر",L"آبان",L"آذر",L"دی",L"بهمن",L"اسفند"};
    return a[m];
}
const wchar_t* GregorianMonthName(int m){
    static const wchar_t* const a[]={L"",L"ژانویه",L"فوریه",L"مارس",L"آوریل",L"مه",L"ژوئن",L"ژوئیه",L"اوت",L"سپتامبر",L"اکتبر",L"نوامبر",L"دسامبر"};
    return a[m];
}
const wchar_t* HijriMonthName(int m){
    static const wchar_t* const a[]={L"",L"محرم",L"صفر",L"ربیع‌الاول",L"ربیع‌الثانی",L"جمادی‌الاول",L"جمادی‌الثانی",L"رجب",L"شعبان",L"رمضان",L"شوال",L"ذی‌القعده",L"ذی‌الحجه"};
    return a[m];
}
int DayOfWeek(Date date){
    constexpr int t[]={0,3,2,5,0,3,5,1,4,6,2,4};
    int y=date.year-(date.month<3);
    return (y+y/4-y/100+y/400+t[date.month-1]+date.day)%7;
}
const wchar_t* WeekdayName(int i){
    static const wchar_t* const a[]={L"یک‌شنبه",L"دوشنبه",L"سه‌شنبه",L"چهارشنبه",L"پنج‌شنبه",L"جمعه",L"شنبه"};
    return a[i];
}
Date LocalGregorian(){SYSTEMTIME t{};GetLocalTime(&t);return {t.wYear,t.wMonth,t.wDay};}
bool SameDate(Date a,Date b){return a.year==b.year&&a.month==b.month&&a.day==b.day;}
}
PopoverContent MakeLocalPopoverContent(){
    PopoverContent c;
    auto g=c.gregorian=LocalGregorian();
    c.weekday=WeekdayName(DayOfWeek(g));
    c.jalali=GregorianToJalali(g.year,g.month,g.day);
    c.hijri=GregorianToHijri(g.year,g.month,g.day);
    c.hasHijri=c.hijri.year>0;
    c.jalaliMonthName=JalaliMonthName(c.jalali.month);
    c.gregorianMonthName=GregorianMonthName(g.month);
    c.hijriMonthName=HijriMonthName(c.hijri.month);
    c.holiday=DayOfWeek(g)==5;
    return c;
}
PopoverContent MakePopoverContent(const CalendarSnapshot& s){
    auto c=MakeLocalPopoverContent();
    if(s.valid&&SameDate(s.gregorian,c.gregorian)){
        c.jalali=s.jalali;
        if(!s.jalaliMonthName.empty()) c.jalaliMonthName=s.jalaliMonthName;
        if(s.hijri.year>0){
            c.hijri=s.hijri;
            c.hasHijri=true;
            c.hijriMonthName=s.hijriMonthName.empty()?HijriMonthName(s.hijri.month):s.hijriMonthName;
        }
        c.occasions=s.occasions;
        c.holiday=s.holiday||c.holiday;
        c.holidayKnown=c.fromApi=true;
    }
    return c;
}
}

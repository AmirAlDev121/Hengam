#pragma once
#include <string>
#include <string_view>
namespace hengam {
struct Date { int year = 0; int month = 0; int day = 0; };
Date GregorianToJalali(int year, int month, int day);
Date GregorianToHijri(int year, int month, int day);
std::wstring FormatDate(const Date& date);
std::wstring ToPersianDigits(std::wstring_view text);
}  // namespace hengam

#pragma once
#include <string>
#include <vector>
#include "calendar_service.hpp"
#include "jalali.hpp"
namespace hengam {
struct PopoverContent {
    Date jalali{};
    Date gregorian{};
    Date hijri{};
    bool hasHijri = false;
    std::wstring jalaliMonthName;
    std::wstring gregorianMonthName;
    std::wstring hijriMonthName;
    std::wstring weekday;
    std::vector<Occasion> occasions;
    bool holiday = false;
    bool holidayKnown = false;
    bool fromApi = false;
};
PopoverContent MakeLocalPopoverContent();
PopoverContent MakePopoverContent(const CalendarSnapshot& snapshot);
}  // namespace hengam

#pragma once
#include <memory>
#include <string>
#include <vector>
#include "jalali.hpp"
namespace hengam {
struct Occasion {
    std::wstring text;
    std::wstring url;
    bool holiday = false;
};
struct CalendarSnapshot {
    bool valid = false;
    Date jalali{};
    Date gregorian{};
    Date hijri{};
    std::wstring jalaliMonthName;
    std::wstring hijriMonthName;
    std::vector<Occasion> occasions;
    bool holiday = false;
};
class CalendarService {
public:
    CalendarService();
    ~CalendarService();
    CalendarService(const CalendarService&) = delete;
    CalendarService& operator=(const CalendarService&) = delete;
    void Start();
    void Stop();
    void RequestToday();
    CalendarSnapshot Snapshot() const;
    bool IsPending() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}  // namespace hengam

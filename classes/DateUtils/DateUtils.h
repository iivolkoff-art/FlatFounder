#pragma once
#include <string>


class DateUtils
{
public:
    DateUtils();
    static std::string dateProcces(const std::string& date, int hoursOffset = 0);
};

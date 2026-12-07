// date_utils.h
// Dates are converted to ONE integer: the number of days since 1 Jan 1970
// (a "day number"). Comparing two dates then becomes comparing two ints,
// which is simple, fast and avoids date-comparison bugs.
#ifndef DATE_UTILS_H
#define DATE_UTILS_H

#include <ctime>
#include <string>

// Leap year rule: divisible by 4, except centuries, unless divisible by 400.
inline bool isLeapYear(int year) {
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

// Number of days in a given month (month is 1..12).
inline int daysInMonth(int month, int year) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return days[month - 1];
}

// Is this a real calendar date? Rejects month 13, 31 Feb, day 0, etc.
inline bool isValidDate(int day, int month, int year) {
    if (year < 1970 || year > 9999) return false;
    if (month < 1 || month > 12)    return false;
    if (day < 1 || day > daysInMonth(month, year)) return false;
    return true;
}

// Convert (day, month, year) to a day number. Assumes the date is valid.
inline int toDayNumber(int day, int month, int year) {
    int total = 0;
    for (int y = 1970; y < year; y++)          // add whole years
        total += isLeapYear(y) ? 366 : 365;
    for (int m = 1; m < month; m++)            // add whole months
        total += daysInMonth(m, year);
    total += day - 1;                          // add days (1 Jan 1970 -> 0)
    return total;
}

// Today's date as a day number (uses the computer's clock).
inline int todayDayNumber() {
    time_t now = time(0);
    tm* local = localtime(&now);
    return toDayNumber(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

// Convert a day number back to "DD-MM-YYYY" text for display.
inline std::string dayNumberToString(int dayNumber) {
    int year = 1970;
    while (dayNumber >= (isLeapYear(year) ? 366 : 365)) {
        dayNumber -= isLeapYear(year) ? 366 : 365;
        year++;
    }
    int month = 1;
    while (dayNumber >= daysInMonth(month, year)) {
        dayNumber -= daysInMonth(month, year);
        month++;
    }
    int day = dayNumber + 1;
    char buf[64];
    snprintf(buf, sizeof(buf), "%02d-%02d-%04d", day, month, year);
    return std::string(buf);
}

#endif

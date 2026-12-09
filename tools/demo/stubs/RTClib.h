#pragma once
#include <Arduino.h>
class DateTime {
public:
    int y = 2026, mo = 6, d = 14, h = 7, mi = 42, se = 10;
    enum timestampOpt { TIMESTAMP_FULL, TIMESTAMP_TIME, TIMESTAMP_DATE };
    DateTime() {}
    DateTime(int Y, int M, int D, int H = 0, int Mi = 0, int S = 0) : y(Y), mo(M), d(D), h(H), mi(Mi), se(S) {}
    int year() const { return y; } int month() const { return mo; } int day() const { return d; }
    int hour() const { return h; } int minute() const { return mi; } int second() const { return se; }
    int dayOfTheWeek() const { return 0; }
    uint32_t unixtime() const { return 1781000000; }
    String timestamp(timestampOpt o = TIMESTAMP_FULL) const { char b[32];
        if (o == TIMESTAMP_TIME) snprintf(b, sizeof b, "%02d:%02d:%02d", h, mi, se);
        else if (o == TIMESTAMP_DATE) snprintf(b, sizeof b, "%04d-%02d-%02d", y, mo, d);
        else snprintf(b, sizeof b, "%04d-%02d-%02dT%02d:%02d:%02d", y, mo, d, h, mi, se); return String(b); }
};
class RTC_DS3231 { public: DateTime now(); };

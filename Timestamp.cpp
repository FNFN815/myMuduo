#include "Timestamp.hpp"

#include <chrono>
#include <cstdio>
#include<time.h>

TimeStamp::TimeStamp() : microSecondsSinceEpoch_(0) {}
TimeStamp::TimeStamp(int64_t microSecondsSinceEpoch) : microSecondsSinceEpoch_(microSecondsSinceEpoch) {}
TimeStamp TimeStamp::now()
{
    auto nowtime = std::chrono::system_clock::now();
    return TimeStamp(std::chrono::duration_cast<std::chrono::microseconds>(nowtime.time_since_epoch()).count());
}
std::string TimeStamp::toString() const
{
    int64_t us = microSecondsSinceEpoch_; // 0.000001秒
    int64_t sec = us / 1000000;           // 秒
    int64_t us_part = us % 1000000;
    std::time_t sec_t = static_cast<time_t>(sec);
    std::tm tm_buf;
    localtime_r(&sec_t, &tm_buf);
    char time_buf[32]; // 用于 "YYYY-MM-DD HH:MM:SS"
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_buf);

    char result[64];
    snprintf(result, sizeof(result), "%s.%06ld", time_buf, us_part);
    return std::string(result);
}

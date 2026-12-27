// Time logic with no graphics dependency, so it can be unit tested.
#pragma once
#include <string>

namespace clockcg {

struct TimeOfDay {
    int hour = 0;    // 0-23
    int minute = 0;  // 0-59
    int second = 0;  // 0-59
    int millis = 0;  // 0-999
};

// Degrees clockwise from 12 o'clock.
struct HandAngles {
    double hour = 0, minute = 0, second = 0;
};

HandAngles handAngles(const TimeOfDay& t, bool smoothSeconds);

// Shifts seconds-since-epoch by a UTC offset and returns the time of day.
TimeOfDay atOffset(long long epochMillis, int offsetMinutes);

std::string formatTime(const TimeOfDay& t, bool use24h);
std::string formatDuration(long long millis, bool withTenths);
std::string formatOffset(int offsetMinutes);

// Parses "HH:MM" (24 hour). Returns false and leaves `out` untouched if invalid.
bool parseHourMinute(const std::string& text, TimeOfDay& out);

class Stopwatch {
public:
    void toggle(long long now);
    void reset();
    bool running() const { return running_; }
    long long elapsed(long long now) const;

private:
    bool running_ = false;
    long long startedAt_ = 0;
    long long banked_ = 0;
};

class Countdown {
public:
    void start(long long now, long long durationMillis);
    void cancel() { active_ = false; }
    bool active() const { return active_; }
    long long remaining(long long now) const;
    // True exactly once, on the first call after the countdown ends.
    bool poll(long long now);

private:
    bool active_ = false;
    long long endsAt_ = 0;
};

class Alarm {
public:
    void set(int hour, int minute);
    void clear() { set_ = false; }
    bool isSet() const { return set_; }
    std::string label() const;
    // True once when the clock enters the alarm minute.
    bool poll(const TimeOfDay& t);

private:
    bool set_ = false;
    bool fired_ = false;
    int hour_ = 0, minute_ = 0;
};

}  // namespace clockcg

#include "clock_core.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

namespace clockcg {

HandAngles handAngles(const TimeOfDay& t, bool smoothSeconds) {
    const double seconds = t.second + (smoothSeconds ? t.millis / 1000.0 : 0.0);
    const double minutes = t.minute + seconds / 60.0;
    const double hours = (t.hour % 12) + minutes / 60.0;
    return {hours * 30.0, minutes * 6.0, seconds * 6.0};
}

TimeOfDay atOffset(long long epochMillis, int offsetMinutes) {
    constexpr long long day = 24LL * 60 * 60 * 1000;
    long long ms = (epochMillis + offsetMinutes * 60000LL) % day;
    if (ms < 0) ms += day;
    TimeOfDay t;
    t.millis = static_cast<int>(ms % 1000);
    t.second = static_cast<int>(ms / 1000 % 60);
    t.minute = static_cast<int>(ms / 60000 % 60);
    t.hour = static_cast<int>(ms / 3600000);
    return t;
}

std::string formatTime(const TimeOfDay& t, bool use24h) {
    char buf[32];
    if (use24h) {
        std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", t.hour, t.minute, t.second);
    } else {
        const int h = t.hour % 12 == 0 ? 12 : t.hour % 12;
        std::snprintf(buf, sizeof buf, "%d:%02d:%02d %s", h, t.minute, t.second,
                      t.hour < 12 ? "AM" : "PM");
    }
    return buf;
}

std::string formatDuration(long long millis, bool withTenths) {
    millis = std::max(millis, 0LL);
    const long long s = millis / 1000;
    char buf[48];
    if (withTenths) {
        std::snprintf(buf, sizeof buf, "%02lld:%02lld:%02lld.%lld", s / 3600, s / 60 % 60,
                      s % 60, millis / 100 % 10);
    } else {
        std::snprintf(buf, sizeof buf, "%02lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60);
    }
    return buf;
}

std::string formatOffset(int offsetMinutes) {
    const int a = std::abs(offsetMinutes);
    char buf[24];
    std::snprintf(buf, sizeof buf, "UTC%c%02d:%02d", offsetMinutes < 0 ? '-' : '+', a / 60,
                  a % 60);
    return buf;
}

bool parseHourMinute(const std::string& text, TimeOfDay& out) {
    if (text.size() != 5 || text[2] != ':') return false;
    for (int i : {0, 1, 3, 4})
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    const int h = std::stoi(text.substr(0, 2));
    const int m = std::stoi(text.substr(3, 2));
    if (h > 23 || m > 59) return false;
    out = {h, m, 0, 0};
    return true;
}

void Stopwatch::toggle(long long now) {
    if (running_) banked_ += now - startedAt_;
    else startedAt_ = now;
    running_ = !running_;
}

void Stopwatch::reset() {
    running_ = false;
    banked_ = 0;
}

long long Stopwatch::elapsed(long long now) const {
    return banked_ + (running_ ? now - startedAt_ : 0);
}

void Countdown::start(long long now, long long durationMillis) {
    active_ = durationMillis > 0;
    endsAt_ = now + durationMillis;
}

long long Countdown::remaining(long long now) const {
    return active_ ? std::max(endsAt_ - now, 0LL) : 0;
}

bool Countdown::poll(long long now) {
    if (!active_ || now < endsAt_) return false;
    active_ = false;
    return true;
}

void Alarm::set(int hour, int minute) {
    set_ = true;
    fired_ = false;
    hour_ = hour;
    minute_ = minute;
}

std::string Alarm::label() const {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02d:%02d", hour_, minute_);
    return buf;
}

bool Alarm::poll(const TimeOfDay& t) {
    const bool match = set_ && t.hour == hour_ && t.minute == minute_;
    const bool fire = match && !fired_;
    fired_ = match;
    return fire;
}

}  // namespace clockcg

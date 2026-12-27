#include <cmath>
#include <cstdio>

#include "clock_core.hpp"

using namespace clockcg;

static int failures = 0;
#define CHECK(x)                                                   \
    do {                                                           \
        if (!(x)) {                                                \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); \
            ++failures;                                            \
        }                                                          \
    } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main() {
    const HandAngles a = handAngles({15, 30, 0, 0}, true);
    CHECK(near(a.hour, 105.0));
    CHECK(near(a.minute, 180.0));
    CHECK(near(a.second, 0.0));
    CHECK(near(handAngles({0, 0, 1, 500}, true).second, 9.0));
    CHECK(near(handAngles({0, 0, 1, 500}, false).second, 6.0));

    CHECK(formatTime(atOffset(0, 330), true) == "05:30:00");
    CHECK(formatTime(atOffset(0, -300), true) == "19:00:00");
    CHECK(formatTime({0, 5, 9, 0}, false) == "12:05:09 AM");
    CHECK(formatTime({12, 0, 0, 0}, false) == "12:00:00 PM");
    CHECK(formatDuration(3723456, true) == "01:02:03.4");
    CHECK(formatDuration(-5, false) == "00:00:00");
    CHECK(formatOffset(-210) == "UTC-03:30");

    TimeOfDay t;
    CHECK(parseHourMinute("07:45", t) && t.hour == 7 && t.minute == 45);
    CHECK(!parseHourMinute("24:00", t));
    CHECK(!parseHourMinute("7:45", t));
    CHECK(!parseHourMinute("ab:cd", t));

    Stopwatch s;
    s.toggle(1000);
    s.toggle(3000);
    CHECK(s.elapsed(9000) == 2000);
    s.toggle(10000);
    CHECK(s.elapsed(10500) == 2500);
    s.reset();
    CHECK(s.elapsed(11000) == 0 && !s.running());

    Countdown c;
    c.start(0, 60000);
    CHECK(c.remaining(15000) == 45000);
    CHECK(!c.poll(59999));
    CHECK(c.poll(60000));
    CHECK(!c.poll(60001));

    Alarm al;
    al.set(6, 30);
    CHECK(!al.poll({6, 29, 59, 0}));
    CHECK(al.poll({6, 30, 0, 0}));
    CHECK(!al.poll({6, 30, 1, 0}));
    CHECK(!al.poll({6, 31, 0, 0}));
    CHECK(al.poll({6, 30, 0, 0}));

    if (failures == 0) std::printf("All tests passed\n");
    return failures == 0 ? 0 : 1;
}

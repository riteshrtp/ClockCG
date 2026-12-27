// ClockCG: an OpenGL analog and digital clock with stopwatch, timer and alarm.
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "clock_core.hpp"

using namespace clockcg;

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Color { float r, g, b; };
struct Theme { const char* name; Color bg, face, ink, accent; };

const Theme kThemes[] = {
    {"Midnight", {0.05f, 0.07f, 0.12f}, {0.10f, 0.13f, 0.21f}, {0.93f, 0.95f, 1.0f}, {1.0f, 0.45f, 0.35f}},
    {"Paper", {0.95f, 0.93f, 0.89f}, {1.0f, 0.99f, 0.96f}, {0.13f, 0.12f, 0.10f}, {0.76f, 0.18f, 0.14f}},
    {"Forest", {0.05f, 0.12f, 0.10f}, {0.08f, 0.18f, 0.15f}, {0.88f, 0.96f, 0.90f}, {0.95f, 0.74f, 0.28f}},
    {"Classic", {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.1f, 0.1f}},
};
constexpr int kThemeCount = sizeof kThemes / sizeof kThemes[0];

struct Zone { const char* name; int offset; };
// Fixed offsets: daylight saving time is not applied. "Local" follows the OS.
const Zone kZones[] = {{"Local", 0}, {"UTC", 0}, {"India", 330}, {"Dubai", 240},
                       {"Singapore", 480}, {"Tokyo", 540}};
constexpr int kZoneCount = sizeof kZones / sizeof kZones[0];

struct App {
    int theme = 0, zone = 0, width = 640, height = 700;
    bool use24h = false, smooth = true, help = false;
    Stopwatch stopwatch;
    Countdown countdown;
    Alarm alarm;
    long long flashUntil = 0;
    std::string message, screenshot;
} app;

long long epochMillis() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

long long ticks() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

TimeOfDay currentTime() {
    const long long now = epochMillis();
    if (app.zone != 0) return atOffset(now, kZones[app.zone].offset);
    const std::time_t secs = static_cast<std::time_t>(now / 1000);
    const std::tm tm = *std::localtime(&secs);
    return {tm.tm_hour, tm.tm_min, tm.tm_sec > 59 ? 59 : tm.tm_sec,
            static_cast<int>(now % 1000)};
}

std::string currentDate() {
    long long now = epochMillis() / 1000;
    if (app.zone != 0) now += kZones[app.zone].offset * 60;
    const std::time_t secs = static_cast<std::time_t>(now);
    const std::tm tm = app.zone == 0 ? *std::localtime(&secs) : *std::gmtime(&secs);
    char buf[48];
    std::strftime(buf, sizeof buf, "%A, %d %B %Y", &tm);
    return buf;
}

void setColor(const Color& c) { glColor3f(c.r, c.g, c.b); }

void disc(double radius) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 120; ++i) {
        const double a = 2 * kPi * i / 120;
        glVertex2d(radius * std::cos(a), radius * std::sin(a));
    }
    glEnd();
}

// A tapered quad pointing `degrees` clockwise from 12 o'clock.
void hand(double degrees, double length, double tail, double halfWidth) {
    glPushMatrix();
    glRotated(-degrees, 0, 0, 1);
    glBegin(GL_POLYGON);
    glVertex2d(-halfWidth, -tail);
    glVertex2d(halfWidth, -tail);
    glVertex2d(halfWidth * 0.45, length);
    glVertex2d(-halfWidth * 0.45, length);
    glEnd();
    glPopMatrix();
}

void text(double x, double y, const std::string& s, double size) {
    double width = 0;
    for (char ch : s) width += glutStrokeWidth(GLUT_STROKE_ROMAN, ch);
    const double scale = size / 119.05;  // height of the stroke font
    glPushMatrix();
    glTranslated(x - width * scale / 2, y - size / 2, 0);
    glScaled(scale, scale, 1);
    for (char ch : s) glutStrokeCharacter(GLUT_STROKE_ROMAN, ch);
    glPopMatrix();
}

void drawFace(const Theme& th) {
    setColor(th.face);
    disc(80);
    setColor(th.ink);
    for (int i = 0; i < 60; ++i) {
        const bool major = i % 5 == 0;
        glLineWidth(major ? 3.0f : 1.0f);
        const double a = 2 * kPi * i / 60, inner = major ? 69 : 74;
        glBegin(GL_LINES);
        glVertex2d(inner * std::sin(a), inner * std::cos(a));
        glVertex2d(77 * std::sin(a), 77 * std::cos(a));
        glEnd();
    }
    glLineWidth(2.0f);
    for (int h = 1; h <= 12; ++h) {
        const double a = 2 * kPi * h / 12;
        text(60 * std::sin(a), 60 * std::cos(a), std::to_string(h), 8);
    }
}

void savePpm(const std::string& path) {
    std::vector<unsigned char> px(static_cast<size_t>(app.width) * app.height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, app.width, app.height, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    if (FILE* f = std::fopen(path.c_str(), "wb")) {
        std::fprintf(f, "P6\n%d %d\n255\n", app.width, app.height);
        for (int y = app.height - 1; y >= 0; --y)
            std::fwrite(&px[static_cast<size_t>(y) * app.width * 3], 3, app.width, f);
        std::fclose(f);
    }
}

void display() {
    const Theme& th = kThemes[app.theme];
    const long long now = ticks();
    const bool flashing = now < app.flashUntil && (now / 400) % 2 == 0;
    const Color bg = flashing ? th.accent : th.bg;
    glClearColor(bg.r, bg.g, bg.b, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    const TimeOfDay t = currentTime();
    glPushMatrix();
    glTranslated(0, 20, 0);
    drawFace(th);
    const HandAngles a = handAngles(t, app.smooth);
    setColor(th.ink);
    hand(a.hour, 40, 8, 2.4);
    hand(a.minute, 58, 10, 1.7);
    setColor(th.accent);
    hand(a.second, 66, 14, 0.6);
    disc(2.6);
    glPopMatrix();

    setColor(th.ink);
    glLineWidth(2.0f);
    text(0, -72, formatTime(t, app.use24h), 10);
    glLineWidth(1.0f);
    const Zone& z = kZones[app.zone];
    text(0, -85, currentDate() + (app.zone ? "  " + std::string(z.name) + " " + formatOffset(z.offset) : ""), 5);

    std::string status;
    if (app.stopwatch.running() || app.stopwatch.elapsed(now) > 0)
        status += "Stopwatch " + formatDuration(app.stopwatch.elapsed(now), true) + "   ";
    if (app.countdown.active())
        status += "Timer " + formatDuration(app.countdown.remaining(now) + 999, false) + "   ";
    if (app.alarm.isSet()) status += "Alarm " + app.alarm.label();
    text(0, -96, now < app.flashUntil ? app.message : status, 5);
    text(0, 110, "Press H for help", 4);

    if (app.help) {
        setColor(th.face);
        glRectd(-90, -55, 90, 95);
        setColor(th.ink);
        const char* lines[] = {"S  start or pause stopwatch", "R  reset stopwatch",
                               "1 / 5  one or five minute timer", "0  cancel timer and alarm",
                               "Z  next time zone", "F  12 or 24 hour",
                               "M  smooth or ticking seconds", "T or left click  next theme",
                               "Right click  menu", "Esc  quit"};
        double y = 82;
        for (const char* line : lines) {
            text(0, y, line, 6);
            y -= 14;
        }
    }

    if (!app.screenshot.empty()) {
        glFinish();
        savePpm(app.screenshot);
        std::exit(0);
    }
    glutSwapBuffers();
}

void reshape(int w, int h) {
    app.width = w > 0 ? w : 1;
    app.height = h > 0 ? h : 1;
    glViewport(0, 0, app.width, app.height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double aspect = static_cast<double>(app.width) / app.height;
    const double halfW = 100, halfH = 116;  // design area in world units
    if (aspect > halfW / halfH) glOrtho(-halfH * aspect, halfH * aspect, -halfH, halfH, -1, 1);
    else glOrtho(-halfW, halfW, -halfW / aspect, halfW / aspect, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void notify(const std::string& message) {
    app.message = message;
    app.flashUntil = ticks() + 8000;
    std::fputc('\a', stdout);
    std::fflush(stdout);
}

void timer(int) {
    if (app.countdown.poll(ticks())) notify("Time is up!");
    // Alarms always follow local time, whichever zone is on screen.
    const int shown = app.zone;
    app.zone = 0;
    if (app.alarm.poll(currentTime())) notify("Alarm " + app.alarm.label());
    app.zone = shown;
    glutPostRedisplay();
    glutTimerFunc(33, timer, 0);
}

void command(int key) {
    const long long now = ticks();
    app.flashUntil = 0;
    switch (key) {
        case 's': app.stopwatch.toggle(now); break;
        case 'r': app.stopwatch.reset(); break;
        case '1': app.countdown.start(now, 60000); break;
        case '5': app.countdown.start(now, 300000); break;
        case '0': app.countdown.cancel(); app.alarm.clear(); break;
        case 'z': app.zone = (app.zone + 1) % kZoneCount; break;
        case 'f': app.use24h = !app.use24h; break;
        case 'm': app.smooth = !app.smooth; break;
        case 't': app.theme = (app.theme + 1) % kThemeCount; break;
        case 'h': app.help = !app.help; break;
        case 27: std::exit(0);
        default: break;
    }
    glutPostRedisplay();
}

void keyboard(unsigned char key, int, int) { command(std::tolower(key)); }
void mouse(int button, int state, int, int) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) command('t');
}

void createMenu() {
    glutCreateMenu(command);
    glutAddMenuEntry("Start / pause stopwatch", 's');
    glutAddMenuEntry("Reset stopwatch", 'r');
    glutAddMenuEntry("1 minute timer", '1');
    glutAddMenuEntry("5 minute timer", '5');
    glutAddMenuEntry("Cancel timer and alarm", '0');
    glutAddMenuEntry("Next time zone", 'z');
    glutAddMenuEntry("12 / 24 hour", 'f');
    glutAddMenuEntry("Next theme", 't');
    glutAddMenuEntry("Help", 'h');
    glutAddMenuEntry("Quit", 27);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}

int usage(const char* name) {
    std::fprintf(stderr,
                 "Usage: %s [--alarm HH:MM] [--timer SECONDS] [--24h] [--theme 0-%d]\n"
                 "          [--screenshot FILE.ppm]\n",
                 name, kThemeCount - 1);
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--24h") app.use24h = true;
        else if (arg == "--alarm" && hasValue) {
            TimeOfDay t;
            if (!parseHourMinute(argv[++i], t)) return usage(argv[0]);
            app.alarm.set(t.hour, t.minute);
        } else if (arg == "--timer" && hasValue) {
            const long secs = std::strtol(argv[++i], nullptr, 10);
            if (secs <= 0 || secs > 359999) return usage(argv[0]);
            app.countdown.start(ticks(), secs * 1000LL);
        } else if (arg == "--theme" && hasValue) {
            app.theme = std::atoi(argv[++i]);
            if (app.theme < 0 || app.theme >= kThemeCount) return usage(argv[0]);
        } else if (arg == "--screenshot" && hasValue) app.screenshot = argv[++i];
        else return usage(argv[0]);
    }
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_MULTISAMPLE);
    glutInitWindowSize(app.width, app.height);
    glutCreateWindow("ClockCG");
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    createMenu();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(33, timer, 0);
    glutMainLoop();
    return 0;
}

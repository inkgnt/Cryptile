
#include "root/root_view.h"

#include <QApplication>

#ifdef _WIN32
#include <windows.h>
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif
#elif defined(__APPLE__)
#include <sys/types.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <objc/runtime.h>
#include <objc/message.h>
#include <objc/NSObjCRuntime.h>
#elif defined(__linux__)
#include <sys/prctl.h>
#endif

int main(int argc, char *argv[])
{
#ifdef _WIN32
// TODO IsDebuggerPresent())
#elif defined(__APPLE__)
    ptrace(PT_DENY_ATTACH, 0, 0, 0);
    struct rlimit rl {0, 0};
    setrlimit(RLIMIT_CORE, &rl);
#elif defined(__linux__)
    prctl(PR_SET_DUMPABLE, 0);
#endif
    QApplication app(argc, argv);
    app.setApplicationName("Cryptile");

    QFont font = QApplication::font();
    font.setPointSize(font.pointSize());
    QApplication::setFont(font);

    RootView v;

#ifdef _WIN32
    HWND hwnd = reinterpret_cast<HWND>(v.winId());
    if (!SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE))
        SetWindowDisplayAffinity(hwnd, WDA_MONITOR);
#elif defined(__APPLE__)
    id nsView = reinterpret_cast<id>(v.winId());

    SEL windowSel = sel_registerName("window");
    id nsWindow = ((id(*)(id, SEL))objc_msgSend)(nsView, windowSel);

    if (nsWindow) {
        SEL setSharingTypeSel = sel_registerName("setSharingType:");
        ((void(*)(id, SEL, NSInteger))objc_msgSend)(nsWindow, setSharingTypeSel, 0);
    }
#endif

    v.show();

    auto result = app.exec();

    return result;
}

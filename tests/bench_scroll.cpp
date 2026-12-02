// Scrolling cost of the file views with a large folder, offscreen. Not a test:
// run it by hand before and after a change to the views or their items.
//
//   build/bench_scroll [count]        # default 20000 items
//
// For the list and the grid it prints how long the folder took to load and
// the time from a scroll step to the next rendered frame: wheel-sized steps
// (40 px, the common case) and page-sized steps (every item new).
#include "UiHarness.h"

#include <QElapsedTimer>

#include <algorithm>
#include <cstdio>

namespace {

struct Timing {
    double mean = 0;
    double worst = 0;
};

// Scrolls `steps` times by `pixels` and times the work of each step on the GUI
// thread: the view lays out at once (forceLayout), building the items that
// come into sight. Rendering is left out; the offscreen platform paces frames.
Timing scroll(UiHarness &ui, int steps, qreal pixels)
{
    QObject *flick = ui.view->property("flick").value<QObject *>();
    flick->setProperty("contentY", 0);
    QTest::qWait(50);
    QList<double> times;
    for (int step = 0; step < steps; ++step) {
        QElapsedTimer timer;
        timer.start();
        QMetaObject::invokeMethod(ui.view, "scrollBy", Q_ARG(QVariant, pixels));
        QMetaObject::invokeMethod(flick, "forceLayout");
        times.append(timer.nsecsElapsed() / 1e6);
        QCoreApplication::processEvents();
    }
    Timing timing;
    for (double time : std::as_const(times))
        timing.mean += time / times.size();
    timing.worst = *std::max_element(times.cbegin(), times.cend());
    return timing;
}

} // namespace

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    const int count = argc > 1 ? QByteArray(argv[1]).toInt() : 20000;

    // A mix of types, as in a real folder; the image files are empty, so
    // their thumbnails fail at once and the cost of decoding is left out.
    static const char *const kinds[] = {"txt", "pdf", "mp3", "png", "cpp", "docx", "zip", ""};
    QStringList entries;
    for (int i = 0; i < count; ++i) {
        const char *kind = kinds[i % 8];
        entries.append(*kind ? QStringLiteral("item-%1.%2").arg(i).arg(QLatin1String(kind))
                             : QStringLiteral("folder-%1/").arg(i));
    }
    UiHarness ui;
    QElapsedTimer load;
    load.start();
    if (!ui.start(entries)) {
        std::fprintf(stderr, "the UI did not start\n");
        return 1;
    }
    std::printf("items: %d, start with the folder loaded: %lld ms\n", count, load.elapsed());
    ui.window->resize(1100, 800);
    QTest::qWait(100);

    // Each view twice, with and without reusing items, so both run under the same load.
    for (const bool grid : {false, true}) {
        ui.settings.setGrid(grid);
        QTest::qWait(100);
        QObject *flick = ui.view->property("flick").value<QObject *>();
        const bool reusing = flick->property("reuseItems").toBool();
        for (const bool reuse : {reusing, !reusing, reusing, !reusing}) {
            flick->setProperty("reuseItems", reuse);
            const qreal page = ui.view->height();
            const Timing wheel = scroll(ui, 300, 40);
            const Timing pages = scroll(ui, 60, page);
            std::printf("%-5s %-8s wheel 40 px: mean %.2f ms, worst %.2f ms | page: mean %.2f ms, worst %.2f ms\n",
                        grid ? "grid" : "list", reuse ? "reuse" : "no reuse", wheel.mean, wheel.worst, pages.mean,
                        pages.worst);
        }
        flick->setProperty("reuseItems", reusing);
    }

    const int refreshes = qEnvironmentVariableIntValue("BENCH_REFRESHES") > 0 ? qEnvironmentVariableIntValue("BENCH_REFRESHES") : 3;
    QElapsedTimer reload;
    reload.start();
    for (int i = 0; i < refreshes; ++i)
        ui.folder.refreshNow();
    std::printf("refresh of the listing: %lld ms each\n", reload.elapsed() / refreshes);
    return 0;
}

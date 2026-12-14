#include "docklayout.h"
#include "magnification.h"

#include <QSignalSpy>

#include <QFile>
#include <QJSEngine>
#include <QTest>
#include <cmath>

using namespace Magnification;

class MagnificationTest : public QObject {
    Q_OBJECT
    // The scalar helpers QML calls directly remain in Magnification.js.
    QJSEngine engine;
    const QList<double> scales{1.75, 1.5, 1.2, 1.0};
    Row geometry(int count, double width, double pointer, double amount) {
        return layout(count, 48, 10, width, 16, pointer, amount, scales);
    }
private slots:
    void initTestCase() {
        QFile file(":/qml/Magnification.js");
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto script = QString::fromUtf8(file.readAll());
        script.remove(".pragma library");
        const auto result = engine.evaluate(script);
        QVERIFY2(!result.isError(), qPrintable(result.toString()));
    }
    void iconsNeverOverlapOrExceedScreen() {
        for (const auto width : {220, 400, 900}) {
            for (int pointer = 0; pointer <= width; pointer += 3) {
                const auto result = geometry(7, width, pointer, 1);
                const bool overflow = 7 * 48 + 6 * 10 > width - 32;
                QVERIFY(overflow || result.width <= width - 32 + 0.001);
                double right = -10;
                for (int i = 0; i < 7; ++i) {
                    const double x = result.items[i].x;
                    const double size = result.items[i].size;
                    QVERIFY(x >= right + 10 - 0.001);
                    QVERIFY(size >= 48 && size <= 48 * 1.75);
                    if (overflow) QCOMPARE(size, 48);
                    right = x + size;
                }
            }
        }
    }
    void preferredSizeFitsOrFallsBackToScrolling() {
        const auto fit = engine.globalObject().property("fitIconSize");
        QCOMPARE(fit.call({0, 80, 16, 24, 900, 18}).toNumber(), 80.0);
        QCOMPARE(fit.call({5, 80, 16, 24, 900, 18}).toNumber(), 80.0);
        const double size = fit.call({13, 100, 20, 32, 900, 18}).toNumber();
        QVERIFY(size < 100 && size > 18);
        QVERIFY((13 * 100 + 12 * 20 + 64) * size / 100 <= 900);
        const double smaller = fit.call({14, 100, 20, 32, 900, 18}).toNumber();
        QVERIFY(smaller < size);
        QCOMPARE(fit.call({100, 100, 20, 32, 300, 18}).toNumber(), 18.0);
        QCOMPARE(fit.call({5, 80, 16, 24, 900, 18}).toNumber(), 80.0);
    }
    void magnificationRequiresFullEffectToFit() {
        const auto can = engine.globalObject().property("canMagnify");
        const auto scales = engine.evaluate("[1.75,1.5,1.2,1.0]");
        QVERIFY(can.call({13, 48, 10, 16, 900, scales}).toBool());
        QVERIFY(!can.call({13, 70, 14, 23, 1000, scales}).toBool());
        QVERIFY(can.call({0, 48, 10, 16, 100, scales}).toBool());
        QVERIFY(can.call({1, 48, 10, 16, 116, scales}).toBool());
        QVERIFY(!can.call({1, 48, 10, 16, 115, scales}).toBool());
    }
    void centerPeakAndSymmetry() {
        const auto items = geometry(7, 900, 450, 1).items;
        QVERIFY(std::abs(items[3].size - 84) < 0.001);
        for (int i = 0; i < 3; ++i)
            QVERIFY(std::abs(items[i].size - items[6 - i].size) < 0.001);
    }
    void pointerSweepIsContinuous() {
        auto previous = geometry(7, 900, 0, 1);
        for (int pointer = 1; pointer <= 900; ++pointer) {
            const auto current = geometry(7, 900, pointer, 1);
            for (int i = 0; i < 7; ++i)
                QVERIFY(std::abs(current.items[i].x - previous.items[i].x) < 2);
            previous = current;
        }
    }
    void liftedSlotClosesWithoutChangingMagnification() {
        for (int gap = 0; gap < 7; ++gap) {
            for (const double amount : {0.0, 0.5, 1.0}) {
                for (const double pointer : {150.0, 450.0, 700.0}) {
                    const auto closed = layout(7, 48, 10, 900, 16, pointer, amount, scales, gap, 0);
                    const auto compact = geometry(6, 900, pointer, amount);
                    QVERIFY(qAbs(closed.width - compact.width) < 0.001);
                    for (int i = 0; i < 7; ++i) {
                        if (i == gap) continue;
                        const auto &a = closed.items[i];
                        const auto &b = compact.items[i < gap ? i : i - 1];
                        QVERIFY(qAbs(a.x - b.x) < 0.001);
                        QVERIFY(qAbs(a.size - b.size) < 0.001);
                    }
                }
            }
        }
        QCOMPARE(layout(1, 48, 10, 900, 16, 450, 1, scales, 0, 0).width, 0.0);
    }
    void insertionGapMovesEveryNeighborContinuously() {
        const auto compact = geometry(6, 900, 450, 1);
        for (int source = 0; source < 7; ++source) {
            for (int gap = 0; gap < 7; ++gap) {
                const auto closed = insertionLayout(7, 48, 10, 900, 16, 450, 1, scales, gap, 0);
                for (int original = 0; original < 7; ++original) {
                    if (original == source) continue;
                    int slot = original;
                    if (source < gap && original > source && original <= gap) --slot;
                    if (source > gap && original >= gap && original < source) ++slot;
                    const int rank = original < source ? original : original - 1;
                    const auto &a = closed.items[slot];
                    const auto &b = compact.items[rank];
                    QVERIFY(qAbs(a.x - b.x) < 0.001);
                    QVERIFY(qAbs(a.size - b.size) < 0.001);
                }
                const auto half = insertionLayout(7, 48, 10, 900, 16, 450, 1, scales, gap, 0.5);
                const auto full = geometry(7, 900, 450, 1);
                for (int slot = 0; slot < 7; ++slot) {
                    const double expected = (closed.items[slot].x + full.items[slot].x) / 2;
                    QVERIFY(qAbs(half.items[slot].x - expected) < 0.001);
                }
            }
        }
    }
    void numericSearchMatchesExpandedGeometry() {
        for (const int count : {1, 7, 16}) {
            for (const double width : {220.0, 900.0, 1500.0}) {
                for (const double amount : {0.0, 0.01, 0.5, 1.0}) {
                    for (const int gap : {-1, 0, count / 2, count - 1}) {
                        for (const double gapAmount : {0.0, 0.3, 1.0}) {
                            for (double focus = -3; focus <= count + 2; focus += 0.37) {
                                const auto expanded = shape(count, 48, 10, width - 32, focus, amount, scales, gap, gapAmount);
                                const double expected = (width - expanded.width) / 2 + anchor(expanded, focus, 58);
                                const double actual = pointerAtFocus(count, 48, 10, width - 32, width, focus, amount,
                                    scales, gap, gapAmount);
                                QVERIFY2(std::isfinite(actual) && std::abs(actual - expected) < 1e-9,
                                    qPrintable(QString("count %1 width %2 amount %3 gap %4/%5 focus %6: %7 != %8")
                                        .arg(count).arg(width).arg(amount).arg(gap).arg(gapAmount)
                                        .arg(focus).arg(actual, 0, 'g', 16).arg(expected, 0, 'g', 16)));
                            }
                        }
                    }
                }
            }
        }
    }
    void adaptiveSearchMatchesBisectionGeometry() {
        // Reference the original 20-step search through full geometry,
        // preserving its midpoint and pointer-boundary rounding.
        const auto reference = [&](int count, double width, double pointerX, double amount, int gap, double weight) {
            const double available = std::max(0.0, width - 32);
            const auto rest = shape(count, 48, 10, available, 0, 0, scales, gap, weight);
            if (amount <= 0 || rest.width >= available) return rest;
            double low = 1 - scales.size();
            double high = count - 1 - (gap >= 0 ? 1 - weight : 0) + scales.size() - 1;
            for (int i = 0; i < 20; ++i) {
                const double focus = (low + high) / 2;
                const auto current = shape(count, 48, 10, available, focus, amount, scales, gap, weight);
                if ((width - current.width) / 2 + anchor(current, focus, 58) < pointerX) low = focus;
                else high = focus;
            }
            return shape(count, 48, 10, available, (low + high) / 2, amount, scales, gap, weight);
        };
        for (const int count : {1, 7, 16}) {
            for (const int width : {220, 900, 1500}) {
                for (const double amount : {0.01, 0.5, 1.0}) {
                    for (const int gap : {-1, 0, count / 2, count - 1}) {
                        for (const double weight : {0.0, 0.3, 1.0}) {
                            for (int step = 0; step <= 17; ++step) {
                                const double pointer = width * step / 17.0;
                                const auto expected = reference(count, width, pointer, amount, gap, weight);
                                const auto actual = layout(count, 48, 10, width, 16, pointer, amount, scales, gap, weight);
                                QVERIFY(qAbs(actual.width - expected.width) < 1e-8);
                                for (int i = 0; i < count; ++i) {
                                    QVERIFY(qAbs(actual.items[i].x - expected.items[i].x) < 1e-8);
                                    QVERIFY(qAbs(actual.items[i].size - expected.items[i].size) < 1e-8);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    void emptyDock() {
        const auto result = geometry(0, 900, 450, 1);
        QCOMPARE(result.width, 0);
        QCOMPARE(result.items.size(), 0);
    }
    void dockLayoutSolvesTheShownRow() {
        DockLayout row;
        row.setCount(7);
        row.setIconSize(48);
        row.setSpacing(10);
        row.setPadding(16);
        row.setSurfaceWidth(900);
        row.setScales(scales);
        QSignalSpy changed(&row, &DockLayout::changed);
        row.setPointer(450, 1);
        QCOMPARE(changed.count(), 1);
        row.setPointer(450, 1);
        QCOMPARE(changed.count(), 1);
        const auto expected = geometry(7, 900, 450, 1);
        QCOMPARE(row.itemCount(), 7);
        QCOMPARE(row.width(), expected.width);
        QCOMPARE(row.committedWidth(), expected.width);
        for (int i = 0; i < 7; ++i) {
            QCOMPARE(row.itemX(i), expected.items[i].x);
            QCOMPARE(row.itemSize(i), expected.items[i].size);
        }
        // Delegates between slots interpolate; out-of-range reads fall back.
        QCOMPARE(row.slotX(2.25), expected.items[2].x + (expected.items[3].x - expected.items[2].x) * 0.25);
        QCOMPARE(row.slotSize(9), expected.items[6].size);
        QCOMPARE(row.itemX(7), 0.0);
        QCOMPARE(row.itemSize(-1), 48.0);
        // The nearest center wins; items clipped away are skipped.
        const double center3 = 100 + expected.items[3].x + expected.items[3].size / 2;
        QCOMPARE(row.nearestItem(center3, 100, 0, 2000), 3);
        QCOMPARE(row.nearestItem(center3, 100, 100 + expected.items[4].x, 2000), 4);
        QCOMPARE(row.hoverRects(0, 200, -1e9, 1e9).size(), hoverRects(expected.items, 0, 200, -1e9, 1e9).size());
    }
    void dockLayoutAppliesGroupGapInsertionAndCommit() {
        DockLayout row;
        row.setCount(7);
        row.setIconSize(48);
        row.setSpacing(10);
        row.setPadding(16);
        row.setSurfaceWidth(900);
        row.setScales(scales);
        row.setGroupGap(14);
        row.setCommittedGroupBoundary(3);
        row.setGroupBoundary(3);
        row.setPointer(300, 1);
        // The row is solved in the width left beside the gap, then split at the boundary.
        const auto plain = layout(7, 48, 10, 900 - 14, 16, 300 - 7, 1, scales);
        QCOMPARE(row.width(), plain.width + 14);
        QCOMPARE(row.itemX(2), plain.items[2].x);
        QCOMPARE(row.itemX(3), plain.items[3].x + 14);
        const auto placement = row.placement(7, 3);
        QCOMPARE(placement.value("width").toDouble(), plain.width + 14);
        QCOMPARE(placement.value("items").toList().at(3).toMap().value("x").toDouble(), plain.items[3].x + 14);

        row.setInsertionSlot(5);
        row.setInsertionExtra(1);
        row.setInsertionAmount(0.5);
        const auto parted = insertionLayout(8, 48, 10, 900 - 14, 16, 300 - 7, 1, scales, 5, 0.5);
        QCOMPARE(row.itemCount(), 8);
        QCOMPARE(row.itemWeight(5), 0.5);
        QCOMPARE(row.itemX(6), parted.items[6].x + 14);
        QCOMPARE(row.committedWidth(), plain.width + 14);

        // Committing shows the committed row while its width catches up.
        row.setCommitWidth(100);
        row.setCommitProgress(0.25);
        row.setCommitting(true);
        QCOMPARE(row.itemCount(), 7);
        QCOMPARE(row.width(), 100 + (plain.width + 14 - 100) * 0.25);
        QCOMPARE(row.itemX(3), plain.items[3].x + 14);
    }
    void animationUsesElapsedTime() {
        const auto transition = engine.globalObject().property("transition");
        const auto samples = engine.evaluate("[0,.2,.6,.85,1]");
        auto run = [&](int fps) {
            double elapsed = 0;
            double progress = 0;
            while (elapsed < 200) {
                elapsed += 1000.0 / fps;
                progress = transition.call({elapsed, 167, samples}).toNumber();
            }
            return progress;
        };
        QCOMPARE(run(60), 1);
        QCOMPARE(run(120), 1);
        QCOMPARE(transition.call({83.5, 167, samples}).toNumber(), 0.6);
    }
};
QTEST_GUILESS_MAIN(MagnificationTest)
#include "magnification_test.moc"

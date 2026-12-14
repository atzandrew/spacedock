#pragma once

#include <QList>
#include <QRectF>

// Magnified icon-row geometry. Pure functions, ported from qml/Magnification.js
// so the per-frame hover layout runs without allocating JavaScript objects.
// The scalar helpers QML still calls directly (fitIconSize, canMagnify,
// transition) stay in Magnification.js.
namespace Magnification {

struct Item {
    double x = 0;
    double size = 0;
    // Fraction of the slot this item occupies; an insertion gap opens from 0 to 1.
    double weight = 1;
    // Position on the unmagnified row, in slots; used to anchor the peak.
    double position = 0;
};

struct Row {
    QList<Item> items;
    double width = 0;
    double focus = -1;
};

// Piecewise-linear interpolation of tuning samples.
double sample(const QList<double> &values, double position);

Row shape(int count, double baseSize, double spacing, double available, double focus, double amount,
          const QList<double> &scales, int gapIndex = -1, double gapAmount = 1);
double anchor(const Row &row, double focus, double pitch);
// The pointer coordinate whose magnification peak sits at focus; the same
// result as shape() + anchor() without building the row.
double pointerAtFocus(int count, double baseSize, double spacing, double available, double screenWidth,
                      double focus, double amount, const QList<double> &scales, int gapIndex, double gapAmount);
Row layout(int count, double baseSize, double spacing, double screenWidth, double padding, double pointerX,
           double amount, const QList<double> &scales, int gapIndex = -1, double gapAmount = 1);
Row insertionLayout(int count, double baseSize, double spacing, double screenWidth, double padding,
                    double pointerX, double amount, const QList<double> &scales, int gapIndex, double gapAmount);
// Shift every item from boundary onward right by gap, widening the row.
Row withGroupGap(Row row, int boundary, double gap);
QList<QRectF> hoverRects(const QList<Item> &items, double offsetX, double baseline, double clipLeft,
                         double clipRight);

} // namespace Magnification

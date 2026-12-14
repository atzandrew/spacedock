#include "magnification.h"

#include <algorithm>
#include <cmath>

namespace Magnification {

namespace {

// The item's position on the unmagnified row, with an insertion gap that
// occupies gapAmount of a slot and is centered in the space it opens.
double slotPosition(int i, int gapIndex, double gapAmount)
{
    return i - (gapIndex >= 0 && i > gapIndex ? 1 - gapAmount : 0) - (i == gapIndex ? (1 - gapAmount) / 2 : 0);
}

} // namespace

double sample(const QList<double> &values, double position)
{
    if (values.isEmpty()) return 1;
    const double x = std::max(0.0, std::min(double(values.size() - 1), position));
    const int lower = int(std::floor(x));
    const int upper = std::min(lower + 1, int(values.size()) - 1);
    return values[lower] + (values[upper] - values[lower]) * (x - lower);
}

Row shape(int count, double baseSize, double spacing, double available, double focus, double amount,
          const QList<double> &scales, int gapIndex, double gapAmount)
{
    QList<double> sizes;
    sizes.reserve(count);
    const double occupied = count - (gapIndex >= 0 ? 1 - gapAmount : 0);
    const double baseWidth = std::max(0.0, occupied * baseSize + (occupied - 1) * spacing);
    double extra = 0;
    for (int i = 0; i < count; ++i) {
        const double position = slotPosition(i, gapIndex, gapAmount);
        const double size = baseSize * (1 + amount * (sample(scales, std::abs(position - focus)) - 1));
        sizes.append(size);
        extra += (size - baseSize) * (i == gapIndex ? gapAmount : 1);
    }
    // Keep the normal scrolling layout when the resting dock already overflows.
    // Otherwise limit magnification to the available screen width.
    const double fit = baseWidth > available ? 0 : extra > 0 ? std::min(1.0, (available - baseWidth) / extra) : 1;
    Row row;
    row.items.reserve(count);
    double x = 0;
    for (int i = 0; i < count; ++i) {
        const double size = baseSize + (sizes[i] - baseSize) * fit;
        const double weight = i == gapIndex ? gapAmount : 1;
        row.items.append({x, size, weight, slotPosition(i, gapIndex, gapAmount)});
        x += (size + spacing) * weight;
    }
    row.width = std::max(0.0, count > 0 ? x - spacing : 0);
    row.focus = focus;
    return row;
}

double anchor(const Row &row, double focus, double pitch)
{
    QList<Item> items;
    for (const auto &item : row.items)
        if (item.weight > 0) items.append(item);
    if (items.isEmpty()) return 0;
    const auto center = [](const Item &item) { return item.x + item.size * item.weight / 2; };
    const auto &first = items.first();
    const auto &last = items.last();
    if (focus <= first.position) return center(first) + (focus - first.position) * pitch;
    if (focus >= last.position) return center(last) + (focus - last.position) * pitch;
    for (int i = 0; i + 1 < items.size(); ++i) {
        const auto &a = items[i];
        const auto &b = items[i + 1];
        if (focus <= b.position)
            return center(a) + (center(b) - center(a)) * (focus - a.position) / (b.position - a.position);
    }
    return center(last);
}

double pointerAtFocus(int count, double baseSize, double spacing, double available, double screenWidth,
                      double focus, double amount, const QList<double> &scales, int gapIndex, double gapAmount)
{
    const double closed = gapIndex >= 0 ? 1 - gapAmount : 0;
    const double occupied = count - closed;
    const double baseWidth = std::max(0.0, occupied * baseSize + (occupied - 1) * spacing);
    double extra = 0;
    double x = 0;
    double previousPosition = 0;
    double previousBase = 0;
    double previousExtra = 0;
    bool havePrevious = false;
    bool found = false;
    double anchorBase = 0;
    double anchorExtra = 0;
    for (int i = 0; i < count; ++i) {
        const double position = i - (i > gapIndex && gapIndex >= 0 ? closed : 0) - (i == gapIndex ? closed / 2 : 0);
        const double growth = baseSize * amount * (sample(scales, std::abs(position - focus)) - 1);
        const double weight = i == gapIndex ? gapAmount : 1;
        if (weight > 0) {
            const double centerBase = x + baseSize * weight / 2;
            const double centerExtra = extra + growth * weight / 2;
            if (!found && focus <= position) {
                if (havePrevious) {
                    const double fraction = (focus - previousPosition) / (position - previousPosition);
                    anchorBase = previousBase + (centerBase - previousBase) * fraction;
                    anchorExtra = previousExtra + (centerExtra - previousExtra) * fraction;
                } else {
                    anchorBase = centerBase + (focus - position) * (baseSize + spacing);
                    anchorExtra = centerExtra;
                }
                found = true;
            }
            previousPosition = position;
            previousBase = centerBase;
            previousExtra = centerExtra;
            havePrevious = true;
        }
        x += (baseSize + spacing) * weight;
        extra += growth * weight;
    }
    if (!found && havePrevious) {
        anchorBase = previousBase + (focus - previousPosition) * (baseSize + spacing);
        anchorExtra = previousExtra;
    }
    const double fit = baseWidth > available ? 0 : extra > 0 ? std::min(1.0, (available - baseWidth) / extra) : 1;
    return (screenWidth - std::max(0.0, x - spacing + extra * fit)) / 2 + anchorBase + anchorExtra * fit;
}

Row layout(int count, double baseSize, double spacing, double screenWidth, double padding, double pointerX,
           double amount, const QList<double> &scales, int gapIndex, double gapAmount)
{
    const double available = std::max(0.0, screenWidth - padding * 2);
    if (count == 0) return {};
    const auto rest = shape(count, baseSize, spacing, available, 0, 0, scales, gapIndex, gapAmount);
    if (amount <= 0 || rest.width >= available) return rest;
    const auto pointerAt = [&](double focus) {
        return pointerAtFocus(count, baseSize, spacing, available, screenWidth, focus, amount, scales, gapIndex,
                              gapAmount);
    };
    const auto shapeAt = [&](double focus) {
        return shape(count, baseSize, spacing, available, focus, amount, scales, gapIndex, gapAmount);
    };
    // Invert the expanded geometry so the magnification peak follows the pointer
    // without chasing positions fed back from moving icon delegates.
    const double radius = scales.size() - 1;
    double low = -radius;
    double high = count - 1 - (gapIndex >= 0 ? 1 - gapAmount : 0) + radius;
    const double origin = low;
    const double end = high;
    const double cellWidth = (end - origin) / 1048576; // the original 20-step search grid
    double lowPointer = pointerAt(low);
    double highPointer = pointerAt(high);
    if (pointerX <= lowPointer) return shapeAt(low + cellWidth / 2);
    if (pointerX >= highPointer) return shapeAt(high - cellWidth / 2);
    // Find the inverse quickly, then validate its cell on the original search
    // grid. Keeping that cell's midpoint preserves pointer hit-test boundaries.
    for (int iteration = 0; iteration < 8; ++iteration) {
        const double fraction = std::max(0.1, std::min(0.9, (pointerX - lowPointer) / (highPointer - lowPointer)));
        const double focus = low + (high - low) * fraction;
        const double pointer = pointerAt(focus);
        if (std::abs(pointer - pointerX) <= 0.000001) {
            double cellLow = origin + std::floor((focus - origin) / cellWidth) * cellWidth;
            double cellPointer = pointerAt(cellLow);
            if (pointerX <= cellPointer) {
                cellLow -= cellWidth;
                cellPointer = pointerAt(cellLow);
            }
            const double cellHighPointer = pointerAt(cellLow + cellWidth);
            if (cellLow >= origin && cellLow + cellWidth <= end && cellPointer < pointerX && pointerX <= cellHighPointer)
                return shapeAt(cellLow + cellWidth / 2);
            break;
        }
        if (pointer < pointerX) {
            low = focus;
            lowPointer = pointer;
        } else {
            high = focus;
            highPointer = pointer;
        }
    }
    // Unusual curves retain the original search and its precision.
    low = origin;
    high = end;
    for (int iteration = 0; iteration < 20; ++iteration) {
        const double focus = (low + high) / 2;
        if (pointerAt(focus) < pointerX) low = focus;
        else high = focus;
    }
    return shapeAt((low + high) / 2);
}

Row insertionLayout(int count, double baseSize, double spacing, double screenWidth, double padding,
                    double pointerX, double amount, const QList<double> &scales, int gapIndex, double gapAmount)
{
    // Interpolate the entire compact row into its parted layout in one pass.
    // Changing a zero-width insertion slot cannot move any visible application.
    auto full = layout(count, baseSize, spacing, screenWidth, padding, pointerX, amount, scales);
    if (gapIndex < 0 || count == 0) return full;
    const auto compact = layout(count - 1, baseSize, spacing, screenWidth, padding, pointerX, amount, scales);
    Row row;
    row.items.reserve(full.items.size());
    for (int slot = 0; slot < full.items.size(); ++slot) {
        const auto &item = full.items[slot];
        const int rank = slot < gapIndex ? slot : slot - 1;
        Item closed;
        if (slot == gapIndex) {
            closed.x = slot < compact.items.size() ? compact.items[slot].x : compact.width;
            closed.size = item.size;
        } else if (rank >= 0 && rank < compact.items.size()) {
            closed = compact.items[rank];
        }
        row.items.append({closed.x + (item.x - closed.x) * gapAmount,
                          closed.size + (item.size - closed.size) * gapAmount,
                          slot == gapIndex ? gapAmount : 1, item.position});
    }
    row.width = compact.width + (full.width - compact.width) * gapAmount;
    row.focus = full.focus;
    return row;
}

Row withGroupGap(Row row, int boundary, double gap)
{
    if (gap == 0) return row;
    for (int i = boundary; i < row.items.size(); ++i)
        if (i >= 0) row.items[i].x += gap;
    row.width += gap;
    return row;
}

QList<QRectF> hoverRects(const QList<Item> &items, double offsetX, double baseline, double clipLeft,
                         double clipRight)
{
    // Magnification treats the row as a continuous hover surface. Bridge only the
    // gaps between adjacent icons; keep the empty space around the dock click-through.
    QList<QRectF> rectangles;
    const auto append = [&](double left, double right, double size) {
        left = std::max(clipLeft, left);
        right = std::min(clipRight, right);
        if (right > left) rectangles.append(QRectF(left, baseline - size, right - left, size));
    };
    for (int i = 0; i < items.size(); ++i) {
        const auto &item = items[i];
        const double extent = item.size * item.weight;
        if (extent > 0) append(offsetX + item.x, offsetX + item.x + extent, item.size);
        if (i + 1 < items.size()) {
            const auto &next = items[i + 1];
            append(offsetX + item.x + extent, offsetX + next.x, std::max(item.size, next.size));
        }
    }
    return rectangles;
}

} // namespace Magnification

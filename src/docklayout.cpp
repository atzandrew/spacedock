#include "docklayout.h"

#include <QCoreApplication>
#include <QQmlEngine>

#include <cmath>

namespace {
void registerDockLayout()
{
    qmlRegisterType<DockLayout>("SpaceDock", 1, 0, "DockLayout");
}
} // namespace
// Registered at startup so the dock and every test engine can import it.
Q_COREAPP_STARTUP_FUNCTION(registerDockLayout)

DockLayout::DockLayout(QObject *parent)
    : QObject(parent)
{
}

Magnification::Row DockLayout::solve(int count) const
{
    return Magnification::layout(count, m_iconSize, m_spacing, m_surfaceWidth - m_groupGap, m_padding,
                                 m_pointerX - m_groupGap / 2, m_amount, m_scales);
}

void DockLayout::recalculate()
{
    const auto resting = solve(m_count);
    m_committed = Magnification::withGroupGap(resting, m_committedGroupBoundary, m_groupGap);
    if (m_committing) {
        m_row.items = m_committed.items;
        m_row.width = m_commitWidth + (m_committed.width - m_commitWidth) * m_commitProgress;
    } else {
        const auto insertion = m_insertionSlot < 0
            ? resting
            : Magnification::insertionLayout(m_count + m_insertionExtra, m_iconSize, m_spacing,
                                             m_surfaceWidth - m_groupGap, m_padding, m_pointerX - m_groupGap / 2,
                                             m_amount, m_scales, m_insertionSlot, m_insertionAmount);
        m_row = Magnification::withGroupGap(insertion, m_groupBoundary, m_groupGap);
    }
    ++m_revision;
    emit changed();
}

void DockLayout::setPointer(double pointerX, double amount)
{
    if (pointerX == m_pointerX && amount == m_amount) return;
    m_pointerX = pointerX;
    m_amount = amount;
    recalculate();
    emit placementChanged();
}

const Magnification::Item *DockLayout::item(int index) const
{
    return index >= 0 && index < m_row.items.size() ? &m_row.items[index] : nullptr;
}

double DockLayout::itemX(int index) const
{
    const auto *found = item(index);
    return found ? found->x : 0;
}

double DockLayout::itemSize(int index) const
{
    const auto *found = item(index);
    return found ? found->size : m_iconSize;
}

double DockLayout::itemWeight(int index) const
{
    const auto *found = item(index);
    return found ? found->weight : 1;
}

double DockLayout::slotX(double slot) const
{
    slot = std::max(0.0, std::min(double(m_row.items.size() - 1), slot));
    const int lower = int(std::floor(slot));
    const auto *a = item(lower);
    const auto *b = item(int(std::ceil(slot)));
    if (!a) return 0;
    if (!b) b = a;
    return a->x + (b->x - a->x) * (slot - lower);
}

double DockLayout::slotSize(double slot) const
{
    slot = std::max(0.0, std::min(double(m_row.items.size() - 1), slot));
    const int lower = int(std::floor(slot));
    const auto *a = item(lower);
    const auto *b = item(int(std::ceil(slot)));
    if (!a) return m_iconSize;
    if (!b) b = a;
    return a->size + (b->size - a->size) * (slot - lower);
}

int DockLayout::nearestItem(double x, double originX, double clipLeft, double clipRight) const
{
    int best = -1;
    double distance = INFINITY;
    for (int i = 0; i < m_row.items.size(); ++i) {
        const auto &entry = m_row.items[i];
        const double left = originX + entry.x;
        if (left + entry.size <= clipLeft || left >= clipRight) continue;
        const double next = std::abs(x - left - entry.size / 2);
        if (next < distance) {
            best = i;
            distance = next;
        }
    }
    return best;
}

QVariantList DockLayout::hoverRects(double offsetX, double baseline, double clipLeft, double clipRight) const
{
    QVariantList result;
    for (const auto &rectangle : Magnification::hoverRects(m_row.items, offsetX, baseline, clipLeft, clipRight))
        result.append(rectangle);
    return result;
}

QVariantMap DockLayout::placement(int count, int groupBoundary) const
{
    const auto row = Magnification::withGroupGap(solve(count), groupBoundary, m_groupGap);
    QVariantList items;
    items.reserve(row.items.size());
    for (const auto &entry : row.items)
        items.append(QVariantMap{{"x", entry.x}, {"size", entry.size}, {"weight", entry.weight}});
    return {{"items", items}, {"width", row.width}};
}

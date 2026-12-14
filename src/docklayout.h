#pragma once

#include "magnification.h"

#include <QObject>
#include <QVariant>

// The magnified icon row as one object: QML binds the row's inputs, sets the
// pointer once per frame, and delegates read plain numbers for their slot.
// Solving the row here keeps hover frames free of the JavaScript binding
// cascade and garbage it used to produce on every pointer move.
class DockLayout : public QObject {
    Q_OBJECT
    // Slots in the resting row: every task plus the trash.
    Q_PROPERTY(int count READ count WRITE setCount NOTIFY inputsChanged)
    Q_PROPERTY(double iconSize READ iconSize WRITE setIconSize NOTIFY inputsChanged)
    Q_PROPERTY(double spacing READ spacing WRITE setSpacing NOTIFY inputsChanged)
    Q_PROPERTY(double padding READ padding WRITE setPadding NOTIFY inputsChanged)
    Q_PROPERTY(double surfaceWidth READ surfaceWidth WRITE setSurfaceWidth NOTIFY inputsChanged)
    Q_PROPERTY(QList<double> scales READ scales WRITE setScales NOTIFY inputsChanged)
    // Space between the pinned and unpinned groups; 0 when there is one group.
    Q_PROPERTY(double groupGap READ groupGap WRITE setGroupGap NOTIFY inputsChanged)
    // First slot after the group gap in the committed row and in the shown row.
    Q_PROPERTY(int committedGroupBoundary READ committedGroupBoundary WRITE setCommittedGroupBoundary NOTIFY inputsChanged)
    Q_PROPERTY(int groupBoundary READ groupBoundary WRITE setGroupBoundary NOTIFY inputsChanged)
    // An opening slot for a reorder or an external drop: -1 for none.
    Q_PROPERTY(int insertionSlot READ insertionSlot WRITE setInsertionSlot NOTIFY inputsChanged)
    // Slots the insertion row has beyond the resting row (an external drop adds one).
    Q_PROPERTY(int insertionExtra READ insertionExtra WRITE setInsertionExtra NOTIFY inputsChanged)
    Q_PROPERTY(double insertionAmount READ insertionAmount WRITE setInsertionAmount NOTIFY inputsChanged)
    // While an external drop commits, the shown row is the committed one
    // with its width interpolated from commitWidth.
    Q_PROPERTY(bool committing READ committing WRITE setCommitting NOTIFY inputsChanged)
    Q_PROPERTY(double commitWidth READ commitWidth WRITE setCommitWidth NOTIFY inputsChanged)
    Q_PROPERTY(double commitProgress READ commitProgress WRITE setCommitProgress NOTIFY inputsChanged)
    // Set together by setPointer(), once per frame.
    Q_PROPERTY(double pointerX READ pointerX NOTIFY changed)
    Q_PROPERTY(double amount READ amount NOTIFY changed)

    // Outputs. Every recalculation bumps revision; bindings that call the
    // invokable accessors read it to depend on the row.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY changed)
    Q_PROPERTY(double width READ width NOTIFY changed)
    Q_PROPERTY(double committedWidth READ committedWidth NOTIFY changed)

public:
    explicit DockLayout(QObject *parent = nullptr);

    int count() const { return m_count; }
    void setCount(int value) { assign(m_count, value, true); }
    double iconSize() const { return m_iconSize; }
    void setIconSize(double value) { assign(m_iconSize, value, true); }
    double spacing() const { return m_spacing; }
    void setSpacing(double value) { assign(m_spacing, value, true); }
    double padding() const { return m_padding; }
    void setPadding(double value) { assign(m_padding, value, true); }
    double surfaceWidth() const { return m_surfaceWidth; }
    void setSurfaceWidth(double value) { assign(m_surfaceWidth, value, true); }
    QList<double> scales() const { return m_scales; }
    void setScales(const QList<double> &value) { assign(m_scales, value, true); }
    double groupGap() const { return m_groupGap; }
    void setGroupGap(double value) { assign(m_groupGap, value, true); }
    int committedGroupBoundary() const { return m_committedGroupBoundary; }
    void setCommittedGroupBoundary(int value) { assign(m_committedGroupBoundary, value); }
    int groupBoundary() const { return m_groupBoundary; }
    void setGroupBoundary(int value) { assign(m_groupBoundary, value); }
    int insertionSlot() const { return m_insertionSlot; }
    void setInsertionSlot(int value) { assign(m_insertionSlot, value); }
    int insertionExtra() const { return m_insertionExtra; }
    void setInsertionExtra(int value) { assign(m_insertionExtra, value); }
    double insertionAmount() const { return m_insertionAmount; }
    void setInsertionAmount(double value) { assign(m_insertionAmount, value); }
    bool committing() const { return m_committing; }
    void setCommitting(bool value) { assign(m_committing, value); }
    double commitWidth() const { return m_commitWidth; }
    void setCommitWidth(double value) { assign(m_commitWidth, value); }
    double commitProgress() const { return m_commitProgress; }
    void setCommitProgress(double value) { assign(m_commitProgress, value); }
    double pointerX() const { return m_pointerX; }
    double amount() const { return m_amount; }

    int revision() const { return m_revision; }
    int itemCount() const { return int(m_row.items.size()); }
    double width() const { return m_row.width; }
    double committedWidth() const { return m_committed.width; }

    // The magnification inputs, in surface coordinates. One call solves the row once.
    Q_INVOKABLE void setPointer(double pointerX, double amount);

    // Shown-row items. Out of range: x 0, size iconSize, weight 1.
    Q_INVOKABLE double itemX(int index) const;
    Q_INVOKABLE double itemSize(int index) const;
    Q_INVOKABLE double itemWeight(int index) const;
    // A delegate's place at a fractional slot, interpolated between neighbors.
    Q_INVOKABLE double slotX(double slot) const;
    Q_INVOKABLE double slotSize(double slot) const;
    // The shown item whose center is nearest x, skipping items outside
    // [clipLeft, clipRight]; -1 if none. originX maps row to caller coordinates.
    Q_INVOKABLE int nearestItem(double x, double originX, double clipLeft, double clipRight) const;
    // Hover rectangles of the shown row, as rects in caller coordinates.
    Q_INVOKABLE QVariantList hoverRects(double offsetX, double baseline, double clipLeft, double clipRight) const;
    // The unparted row used for drag and drop targeting, as {items: [{x, size, weight}], width}.
    Q_INVOKABLE QVariantMap placement(int count, int groupBoundary) const;

signals:
    void inputsChanged();
    void changed();
    // The unparted row behind placement() changed: the pointer, magnification
    // or row metrics, but not an insertion gap or a commit.
    void placementChanged();

private:
    template <typename T>
    void assign(T &field, const T &value, bool movesPlacement = false)
    {
        if (field == value) return;
        field = value;
        emit inputsChanged();
        recalculate();
        if (movesPlacement) emit placementChanged();
    }
    void recalculate();
    Magnification::Row solve(int count) const;
    const Magnification::Item *item(int index) const;

    int m_count = 0;
    double m_iconSize = 0;
    double m_spacing = 0;
    double m_padding = 0;
    double m_surfaceWidth = 0;
    QList<double> m_scales{1};
    double m_groupGap = 0;
    int m_committedGroupBoundary = 0;
    int m_groupBoundary = 0;
    int m_insertionSlot = -1;
    int m_insertionExtra = 0;
    double m_insertionAmount = 1;
    bool m_committing = false;
    double m_commitWidth = 0;
    double m_commitProgress = 0;
    double m_pointerX = 0;
    double m_amount = 0;

    int m_revision = 0;
    Magnification::Row m_committed;
    Magnification::Row m_row;
};

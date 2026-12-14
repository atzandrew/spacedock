.pragma library

// Scalar helpers for QML bindings. The magnified row itself is solved in C++
// (src/magnification.cpp, exposed to QML as DockLayout).

// Preserve the chosen size when it fits; otherwise shrink the row down to a
// usable minimum, after which the viewport remains scrollable.
function fitIconSize(count, size, spacing, padding, screenWidth, minimum) {
    if (count <= 0 || size <= 0) return size
    const fullWidth = count * size + Math.max(0, count - 1) * spacing + 2 * padding
    if (fullWidth <= screenWidth) return size
    return Math.min(size, Math.max(minimum, size * Math.max(0, screenWidth - 2) / fullWidth))
}

// Require enough space for the full configured falloff at the most crowded
// focus point, so the effect is consistent across the row.
function canMagnify(count, size, spacing, padding, screenWidth, scales) {
    if (count <= 0) return true
    let extra = 0
    for (const focus of [Math.floor((count - 1) / 2), (count - 1) / 2]) {
        let total = 0
        for (let i = 0; i < count; ++i)
            total += size * (sample(scales, Math.abs(i - focus)) - 1)
        extra = Math.max(extra, total)
    }
    return count * size + Math.max(0, count - 1) * spacing + 2 * padding + extra <= screenWidth + 0.001
}

// Piecewise-linear interpolation of the provisional observations in tuning.json.
// No frame counters or hidden easing constants: equal elapsed time gives equal progress.
function sample(values, position) {
    const x = Math.max(0, Math.min(values.length - 1, position))
    const lower = Math.floor(x)
    const upper = Math.min(lower + 1, values.length - 1)
    return values[lower] + (values[upper] - values[lower]) * (x - lower)
}

function transition(elapsedMs, durationMs, values) {
    return sample(values, Math.min(1, Math.max(0, elapsedMs / durationMs)) * (values.length - 1))
}

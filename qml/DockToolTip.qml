import QtQuick

Item {
    id: tooltip
    objectName: "dockToolTip"
    required property var settings
    property string label: ""
    property real targetCenter: 0
    property real targetTop: 0
    readonly property string displayedText: caption.text
    width: Math.max(0, Math.min(caption.implicitWidth + 2 * settings.padding, parent.width - 2 * settings.margin))
    height: settings.height
    x: Math.max(settings.margin, Math.min(parent.width - width - settings.margin, targetCenter - width / 2))
    // Anchor the text line, excluding the transparent space reserved for its shadow.
    y: Math.max(settings.margin, targetTop - settings.gap - caption.baselineOffset - metrics.descent)
    // Raster shadows are cached by text/style/size, independently of position.
    // Both hardware and software renderers only composite the resulting image.
    FontMetrics { id: metrics; font: caption.font }
    // Label, width and elision settle in separate binding steps. Request the
    // shadow once they have settled, and only while shown: each intermediate
    // combination missed the cache and blurred a new raster on the loader
    // thread for every icon the pointer crossed. The inputs only trigger the
    // request; elision and the cache key are computed once, when it runs.
    readonly property var shadowInputs: [visible, label, width, height, Screen.devicePixelRatio,
        caption.font, caption.width, caption.y, caption.baselineOffset, settings]
    property string shadowSource: ""
    property bool shadowUpdatePending: false
    onShadowInputsChanged: {
        if (shadowUpdatePending) return
        shadowUpdatePending = true
        Qt.callLater(updateShadow)
    }
    function shadowSpec() {
        return JSON.stringify({
            text: metrics.elidedText(tooltip.label, Qt.ElideRight, caption.width),
            width: width, height: height, dpr: Screen.devicePixelRatio,
            family: caption.font.family, fontSize: caption.font.pixelSize,
            weight: caption.font.weight, baseline: caption.y + caption.baselineOffset,
            blur: tooltip.settings.shadowBlur, coreBlur: tooltip.settings.shadowCoreBlur,
            offset: tooltip.settings.shadowOffset, strength: tooltip.settings.shadowStrength,
            sourceScale: tooltip.settings.shadowSourceScale
        })
    }
    function updateShadow() {
        shadowUpdatePending = false
        shadowSource = visible && label !== "" ? "image://tooltipshadows/" + encodeURIComponent(shadowSpec()) : ""
    }
    Image {
        id: shadow
        anchors.fill: parent
        asynchronous: true
        source: tooltip.shadowSource
    }
    Text {
        id: caption
        objectName: "tooltipCaption"
        anchors.fill: parent
        anchors.leftMargin: tooltip.settings.padding
        anchors.rightMargin: tooltip.settings.padding
        text: tooltip.label
        textFormat: Text.PlainText
        font.family: tooltip.settings.fontFamily
        font.pixelSize: tooltip.settings.fontPixelSize
        font.weight: tooltip.settings.fontWeight
        color: "#ffffff"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        maximumLineCount: 1
    }
}

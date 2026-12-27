import QtQuick
import QtQuick.Shapes

// Original procedural artwork. Static geometry is estimated from the private
// reference crop (see tuning.json); colors remain provisional.
//
// Scene-graph items rather than a Canvas: the shelf's width follows the
// magnified row on every hover frame, and a Canvas would repaint its gradients
// in software and upload a new texture each time.
Item {
    id: shelf
    required property real inset
    required property real lip
    readonly property real rearInset: Math.min(inset, width / 4)
    readonly property real front: height - lip
    property bool mavericks: false

    Item {
        anchors.fill: parent
        visible: !shelf.mavericks
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "#a8edf4fa"
                strokeWidth: 1
                fillGradient: LinearGradient {
                    x1: 0; y1: 0
                    x2: 0; y2: shelf.front
                    GradientStop { position: 0; color: "#778b9aa7" }
                    GradientStop { position: 0.35; color: "#997e8c98" }
                    GradientStop { position: 1; color: "#c0bdc8d0" }
                }
                startX: shelf.rearInset; startY: 0.5
                PathLine { x: shelf.width - shelf.rearInset; y: 0.5 }
                PathLine { x: shelf.width - 0.5; y: shelf.front }
                PathLine { x: 0.5; y: shelf.front }
                PathLine { x: shelf.rearInset; y: 0.5 }
            }
        }
        Rectangle {
            y: shelf.front
            width: shelf.width
            height: shelf.lip
            gradient: Gradient {
                GradientStop { position: 0; color: "#e6e7eef3" }
                GradientStop { position: 0.3; color: "#b09baab7" }
                GradientStop { position: 1; color: "#e63b4651" }
            }
        }
        Rectangle {
            y: shelf.height - 1
            width: shelf.width
            height: 1
            color: "#90303b45"
        }
    }

    // Plain white glass, denser towards the front, with a bright line and a
    // gray lip below it. Opacities measured from a dock over dark wallpaper.
    Item {
        anchors.fill: parent
        visible: shelf.mavericks
        Shape {
            id: glass
            // The rear corners are slightly rounded.
            readonly property real corner: shelf.front / 14
            readonly property real slope: shelf.rearInset / Math.max(1, shelf.front)
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: -1
                fillGradient: LinearGradient {
                    x1: 0; y1: 0
                    x2: 0; y2: shelf.front
                    GradientStop { position: 0; color: Qt.rgba(1, 1, 1, 0.425) }
                    GradientStop { position: 0.2; color: Qt.rgba(1, 1, 1, 0.455) }
                    GradientStop { position: 0.38; color: Qt.rgba(1, 1, 1, 0.485) }
                    GradientStop { position: 0.51; color: Qt.rgba(1, 1, 1, 0.555) }
                    GradientStop { position: 0.64; color: Qt.rgba(1, 1, 1, 0.645) }
                    GradientStop { position: 0.8; color: Qt.rgba(1, 1, 1, 0.695) }
                    GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0.76) }
                }
                startX: shelf.rearInset + glass.corner; startY: 0
                PathLine { x: shelf.width - shelf.rearInset - glass.corner; y: 0 }
                PathQuad {
                    controlX: shelf.width - shelf.rearInset; controlY: 0
                    x: shelf.width - shelf.rearInset + glass.corner * glass.slope; y: glass.corner
                }
                PathLine { x: shelf.width; y: shelf.front }
                PathLine { x: 0; y: shelf.front }
                PathLine { x: shelf.rearInset - glass.corner * glass.slope; y: glass.corner }
                PathQuad {
                    controlX: shelf.rearInset; controlY: 0
                    x: shelf.rearInset + glass.corner; y: 0
                }
            }
        }
        Rectangle {
            id: frontLine
            y: shelf.front
            width: shelf.width
            height: shelf.lip / 4
            color: Qt.rgba(1, 1, 1, 0.92)
        }
        Rectangle {
            y: shelf.front + frontLine.height
            width: shelf.width
            height: shelf.lip - frontLine.height
            gradient: Gradient {
                GradientStop { position: 0; color: "#cc909090" }
                GradientStop { position: 1; color: "#cc868686" }
            }
        }
    }
}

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

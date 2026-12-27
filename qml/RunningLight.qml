import QtQuick
import QtQuick.Shapes

// The Mavericks style's running light: a white bar set into the shelf's front
// edge, with a thin flare along the edge and a faint blue glow above it.
Item {
    id: light
    // One quarter of the shelf's lip: the thickness of its bright front line.
    required property real unit
    width: 54 * unit
    height: 12 * unit

    Shape {
        width: 48; height: 48
        x: (light.width - width) / 2
        y: 8 * light.unit - height / 2
        // Flatten a circular glow into an ellipse.
        transform: Scale {
            origin.x: 24; origin.y: 24
            xScale: light.unit; yScale: light.unit / 3
        }
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: 24; centerY: 24; focalX: 24; focalY: 24
                centerRadius: 24
                GradientStop { position: 0; color: "#508cd2ff" }
                GradientStop { position: 0.5; color: "#248cd2ff" }
                GradientStop { position: 1; color: "#008cd2ff" }
            }
            startX: 0; startY: 0
            PathLine { x: 48; y: 0 }
            PathLine { x: 48; y: 24 }
            PathLine { x: 0; y: 24 }
            PathLine { x: 0; y: 0 }
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 8 * light.unit
        width: 24 * light.unit
        height: 4 * light.unit
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#0090d0ff" }
            GradientStop { position: 0.25; color: "#a090d0ff" }
            GradientStop { position: 0.75; color: "#a090d0ff" }
            GradientStop { position: 1; color: "#0090d0ff" }
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 7.6 * light.unit
        width: 40 * light.unit
        height: light.unit
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#00e0f4ff" }
            GradientStop { position: 0.5; color: "#ffffffff" }
            GradientStop { position: 1; color: "#00e0f4ff" }
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 8 * light.unit
        width: 12 * light.unit
        height: 4 * light.unit
        radius: light.unit / 2
        color: "white"
    }
}

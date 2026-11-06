import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 theme toggle: a 32x32 icon button that draws a crisp sun in dark
 * mode and a crescent moon in light mode.
 */
Button {
    id: control

    implicitWidth: Theme.controlHeight
    implicitHeight: Theme.controlHeight
    padding: 0
    hoverEnabled: true
    activeFocusOnTab: true

    contentItem: Canvas {
        id: canvas
        anchors.fill: parent

        function paintIcon() {
            var ctx = getContext("2d");
            ctx.reset();

            var color = !control.enabled ? Theme.foregroundDisabled : control.hovered ? Theme.foreground1 : Theme.foreground2;
            var cx = width / 2.0;
            var cy = height / 2.0;
            var size = Math.min(width, height);

            ctx.strokeStyle = color;
            ctx.fillStyle = color;
            ctx.lineWidth = 1.4;
            ctx.lineCap = "round";

            if (Theme.dark) {
                // Sun: a circle surrounded by rays.
                ctx.beginPath();
                ctx.arc(cx, cy, size * 0.145, 0, Math.PI * 2);
                ctx.stroke();
                for (var i = 0; i < 8; ++i) {
                    var angle = i * Math.PI / 4;
                    ctx.beginPath();
                    ctx.moveTo(cx + Math.cos(angle) * size * 0.225, cy + Math.sin(angle) * size * 0.225);
                    ctx.lineTo(cx + Math.cos(angle) * size * 0.30, cy + Math.sin(angle) * size * 0.30);
                    ctx.stroke();
                }
            } else {
                // Crescent: fill a circle and cut an offset circle out of it.
                ctx.beginPath();
                ctx.arc(cx - size * 0.012, cy, size * 0.225, 0, Math.PI * 2);
                ctx.fill();
                ctx.globalCompositeOperation = "destination-out";
                ctx.beginPath();
                ctx.arc(cx + size * 0.10, cy - size * 0.0625, size * 0.20, 0, Math.PI * 2);
                ctx.fill();
                ctx.globalCompositeOperation = "source-over";
            }
        }

        onPaint: paintIcon()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        Connections {
            target: Theme
            onDarkChanged: canvas.requestPaint()
        }
    }

    onHoveredChanged: canvas.requestPaint()
    onPressedChanged: canvas.requestPaint()

    background: Rectangle {
        radius: Theme.radiusMedium
        color: !control.enabled ? "transparent" : control.pressed ? Theme.subtlePressed : control.hovered ? Theme.subtleHover : "transparent"

        Rectangle {
            readonly property bool shown: control.activeFocus && control.enabled
            anchors.fill: parent
            anchors.margins: -(Theme.focusRingWidth + Theme.radiusSmall)
            radius: Theme.radiusMedium
            visible: shown
            color: "transparent"
            border.width: Theme.focusRingWidth
            border.color: Theme.foreground1
        }
    }

    ToolTip.visible: hovered
    ToolTip.text: Theme.dark ? qsTr("切换到浅色模式") : qsTr("切换到深色模式")
    ToolTip.delay: 600
}

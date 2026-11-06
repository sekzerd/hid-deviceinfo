import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 check box: 18px box, 4px radius, brand fill when checked.
 */
CheckBox {
    id: control

    implicitHeight: 22
    leftPadding: 0
    rightPadding: Theme.spaceXS
    topPadding: 0
    bottomPadding: 0
    spacing: 6
    hoverEnabled: true
    activeFocusOnTab: true

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeBody

    indicator: Rectangle {
        implicitWidth: 16
        implicitHeight: 16
        x: control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        radius: Theme.radiusMedium

        color: {
            if (!control.enabled)
                return Theme.background5;
            if (control.checked)
                return control.pressed ? Theme.brandPressed : control.hovered ? Theme.brandHover : Theme.brand;
            if (control.pressed)
                return Theme.subtlePressed;
            if (control.hovered)
                return Theme.subtleHover;
            return Theme.background1;
        }
        border.width: control.checked ? 0 : 1
        border.color: control.hovered ? Theme.foreground3 : Theme.stroke1

        Behavior on color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }
        Behavior on border.color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }

        Text {
            id: checkMark
            anchors.centerIn: parent
            visible: opacity > 0
            opacity: control.checked ? 1 : 0
            scale: control.checked ? 1 : 0.5
            text: "\u2713"
            color: Theme.foregroundOnBrand
            font.family: Theme.fontFamily
            font.pixelSize: 10
            font.weight: Font.Bold

            Behavior on opacity {
                NumberAnimation {
                    duration: 110
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on scale {
                NumberAnimation {
                    duration: 160
                    easing.type: Easing.OutBack
                }
            }
        }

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

    contentItem: Text {
        leftPadding: control.indicator.width + control.spacing
        text: control.text
        font: control.font
        color: control.enabled ? Theme.foreground1 : Theme.foregroundDisabled
        verticalAlignment: Text.AlignVCenter
    }
}

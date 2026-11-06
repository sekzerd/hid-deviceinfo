import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 button.
 *
 * variant: "primary" | "secondary" | "subtle"
 * 32px height, 4px corner radius, 12px horizontal padding, 14px semibold.
 */
Button {
    id: control

    property string variant: "secondary"

    readonly property bool isPrimary: variant === "primary"
    readonly property bool isSubtle: variant === "subtle"

    implicitHeight: Theme.controlHeight
    leftPadding: 10
    rightPadding: 10
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    activeFocusOnTab: true

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeBody
    font.weight: Font.DemiBold

    // Press feedback is a GPU transform, so it costs nothing to animate.
    scale: control.pressed ? 0.97 : 1.0
    Behavior on scale {
        NumberAnimation {
            duration: 120
            easing.type: Easing.OutCubic
        }
    }

    contentItem: Text {
        text: control.text
        font: control.font
        color: {
            if (!control.enabled)
                return Theme.foregroundDisabled;
            return control.isPrimary ? Theme.foregroundOnBrand : Theme.foreground1;
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight

        Behavior on color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }
    }

    background: Rectangle {
        implicitHeight: Theme.controlHeight
        radius: Theme.radiusMedium

        color: {
            if (!control.enabled)
                return control.isPrimary ? Theme.background5 : "transparent";
            if (control.isPrimary) {
                if (control.pressed)
                    return Theme.brandPressed;
                if (control.hovered)
                    return Theme.brandHover;
                return Theme.brand;
            }
            if (control.pressed)
                return Theme.subtlePressed;
            if (control.hovered)
                return Theme.subtleHover;
            return control.isSubtle ? "transparent" : Theme.background1;
        }

        Behavior on color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }

        border.width: control.isPrimary || control.isSubtle ? 0 : 1
        border.color: control.activeFocus ? Theme.foreground1 : Theme.stroke1

        Behavior on border.color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }

        // Fluent focus ring: 2px outer stroke with a 2px gap.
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
}

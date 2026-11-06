import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 text field.
 *
 * 32px height, 4px corner radius, 1px neutral stroke. On focus the bottom
 * border turns into a 2px brand accent, matching the Fluent 2 input style.
 */
TextField {
    id: control

    implicitHeight: Theme.controlHeight
    leftPadding: 8
    rightPadding: 8
    topPadding: 0
    bottomPadding: 0
    selectByMouse: true
    activeFocusOnTab: true
    verticalAlignment: TextInput.AlignVCenter

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeBody
    color: Theme.foreground1
    placeholderTextColor: Theme.foreground4
    selectionColor: Theme.brand
    selectedTextColor: Theme.foregroundOnBrand

    background: Item {
        Rectangle {
            anchors.fill: parent
            radius: Theme.radiusMedium
            color: control.readOnly ? Theme.background3 : Theme.background1
            border.width: 1
            border.color: !control.enabled ? Theme.stroke2 : Theme.stroke1

            Behavior on color {
                ColorAnimation {
                    duration: 180
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on border.color {
                ColorAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            height: control.activeFocus ? Theme.focusRingWidth : control.hovered ? 1 : 0
            radius: 1
            color: control.activeFocus ? Theme.accent : Theme.foreground3

            // The accent underline grows out of the bottom edge on focus.
            Behavior on height {
                NumberAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
            Behavior on color {
                ColorAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }
    }
}

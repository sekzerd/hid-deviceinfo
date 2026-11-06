import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 text area with a framed surface and a brand focus accent.
 */
TextArea {
    id: control

    leftPadding: 6
    rightPadding: 6
    topPadding: 6
    bottomPadding: 6
    selectByMouse: true
    activeFocusOnTab: true
    wrapMode: TextEdit.WrapAnywhere

    font.family: Theme.monoFontFamily
    font.pixelSize: 12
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
            height: control.activeFocus ? Theme.focusRingWidth : 0
            radius: 1
            color: Theme.accent

            // The accent underline grows out of the bottom edge on focus.
            Behavior on height {
                NumberAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }
    }
}

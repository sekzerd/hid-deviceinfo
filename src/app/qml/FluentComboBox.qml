import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 combo box.
 *
 * The closed field mirrors the text field styling; the popup uses a 6px
 * radius card with subtle hover states and a rounded selection.
 */
ComboBox {
    id: control

    readonly property int rowHeight: 32

    implicitHeight: Theme.controlHeight
    implicitWidth: 260
    leftPadding: 8
    rightPadding: 8
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    activeFocusOnTab: true

    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeBody

    contentItem: Text {
        leftPadding: control.leftPadding
        rightPadding: control.rightPadding + 16
        text: control.count === 0 ? qsTr("No HID device found") : control.displayText
        font: control.font
        color: control.count === 0 ? Theme.foreground4 : control.enabled ? Theme.foreground1 : Theme.foregroundDisabled
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideMiddle
    }

    indicator: Item {
        id: chevron
        x: control.width - width - Theme.spaceS - 2
        y: (control.height - height) / 2
        width: 8
        height: 4

        // Flip the chevron while the popup opens; the glyph is made of two
        // rotated rectangles so it is drawn by the scene graph, not the CPU.
        rotation: control.popup.visible ? 180 : 0
        Behavior on rotation {
            NumberAnimation {
                duration: 160
                easing.type: Easing.OutCubic
            }
        }

        Rectangle {
            x: 0.3
            y: -0.7
            width: 5
            height: 1.4
            radius: 0.7
            antialiasing: true
            transformOrigin: Item.Left
            rotation: 45
            color: control.enabled ? Theme.foreground3 : Theme.foregroundDisabled

            Behavior on color {
                ColorAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }

        Rectangle {
            x: 2.4
            y: -0.7
            width: 5
            height: 1.4
            radius: 0.7
            antialiasing: true
            transformOrigin: Item.Right
            rotation: -45
            color: control.enabled ? Theme.foreground3 : Theme.foregroundDisabled

            Behavior on color {
                ColorAnimation {
                    duration: 120
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    delegate: ItemDelegate {
        id: item

        width: control.width
        height: control.rowHeight
        highlighted: control.highlightedIndex === index

        contentItem: Text {
            leftPadding: Theme.spaceS + 2
            rightPadding: Theme.spaceS + 2
            text: model.path
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSizeBody
            color: Theme.foreground1
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideMiddle
        }

        background: Rectangle {
            anchors.margins: 2
            radius: Theme.radiusMedium
            color: item.highlighted ? Theme.subtleHover : "transparent"

            Behavior on color {
                ColorAnimation {
                    duration: 100
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    background: Item {
        Rectangle {
            anchors.fill: parent
            radius: Theme.radiusMedium
            color: control.enabled ? Theme.background1 : Theme.background3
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

    popup: Popup {
        y: control.height + Theme.spaceXS
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + Theme.spaceS, 9 * control.rowHeight + Theme.spaceS)
        padding: Theme.spaceXS

        enter: Transition {
            ParallelAnimation {
                NumberAnimation {
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 140
                    easing.type: Easing.OutCubic
                }
                NumberAnimation {
                    property: "scale"
                    from: 0.97
                    to: 1
                    duration: 160
                    easing.type: Easing.OutCubic
                }
            }
        }

        exit: Transition {
            NumberAnimation {
                property: "opacity"
                from: 1
                to: 0
                duration: 100
                easing.type: Easing.InCubic
            }
        }

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            boundsBehavior: Flickable.StopAtBounds

            ScrollIndicator.vertical: ScrollIndicator {}
        }

        background: Rectangle {
            radius: Theme.radiusLarge
            color: Theme.background1
            border.width: 1
            border.color: Theme.stroke2
        }
    }
}

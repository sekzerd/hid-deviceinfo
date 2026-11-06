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
        text: control.count === 0 ? qsTr("未找到 HID 设备") : control.displayText
        font: control.font
        color: control.count === 0 ? Theme.foreground4 : control.enabled ? Theme.foreground1 : Theme.foregroundDisabled
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideMiddle
    }

    indicator: Canvas {
        x: control.width - width - Theme.spaceS - 2
        y: (control.height - height) / 2
        width: 10
        height: 7
        contextType: "2d"

        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();
            ctx.strokeStyle = control.enabled ? Theme.foreground3 : Theme.foregroundDisabled;
            ctx.lineWidth = 1.4;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";
            ctx.beginPath();
            ctx.moveTo(1, 1);
            ctx.lineTo(width / 2, height - 1);
            ctx.lineTo(width - 1, 1);
            ctx.stroke();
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
        }
    }

    background: Item {
        Rectangle {
            anchors.fill: parent
            radius: Theme.radiusMedium
            color: control.enabled ? Theme.background1 : Theme.background3
            border.width: 1
            border.color: !control.enabled ? Theme.stroke2 : Theme.stroke1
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
        }
    }

    popup: Popup {
        y: control.height + Theme.spaceXS
        width: control.width
        implicitHeight: Math.min(contentItem.implicitHeight + Theme.spaceS, 9 * control.rowHeight + Theme.spaceS)
        padding: Theme.spaceXS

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

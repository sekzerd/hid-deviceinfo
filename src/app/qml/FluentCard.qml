import QtQuick 2.14
import QtQuick.Layouts 1.14
import QtGraphicalEffects 1.14
import HidTool 1.0

/*
 * Fluent 2 surface card with an optional title and a subtle elevation.
 *
 * Children are placed inside the card body (a ColumnLayout), so they should
 * use Layout attached properties.
 */
Item {
    id: card

    property string title: ""

    default property alias contentData: body.data

    implicitWidth: 320
    implicitHeight: column.implicitHeight + Theme.cardPadding * 2

    DropShadow {
        anchors.fill: surface
        source: surface
        radius: Theme.shadowBlur
        samples: 33
        color: Theme.shadowColor
        verticalOffset: 2
        horizontalOffset: 0
    }

    Rectangle {
        id: surface
        anchors.fill: parent
        radius: Theme.radiusXLarge
        color: Theme.background1
        border.width: 1
        border.color: Theme.stroke2
    }

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: Theme.cardPadding
        spacing: Theme.spaceS

        Text {
            visible: card.title.length > 0
            Layout.fillWidth: true
            text: card.title
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSizeSubtitle2
            font.weight: Font.DemiBold
            color: Theme.foreground1
        }

        Rectangle {
            visible: card.title.length > 0
            Layout.fillWidth: true
            implicitHeight: 1
            color: Theme.stroke2
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spaceS
        }
    }
}

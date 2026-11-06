import QtQuick 2.14
import HidTool 1.0

/*
 * Fluent 2 status badge: a small rounded pill with a status dot.
 */
Rectangle {
    id: badge

    property bool active: false
    property string activeText: qsTr("已连接")
    property string inactiveText: qsTr("未连接")

    implicitWidth: row.implicitWidth + Theme.spaceM
    implicitHeight: 22
    radius: Theme.radiusMedium
    color: badge.active ? Theme.successBackground : Theme.subtleBackground

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Theme.spaceXS

        Rectangle {
            width: 5
            height: 5
            radius: 2.5
            anchors.verticalCenter: parent.verticalCenter
            color: badge.active ? Theme.success : Theme.foreground3
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: badge.active ? badge.activeText : badge.inactiveText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSizeCaption + 1
            font.weight: Font.DemiBold
            color: badge.active ? Theme.success : Theme.foreground3
        }
    }
}

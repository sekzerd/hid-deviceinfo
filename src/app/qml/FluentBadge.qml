import QtQuick 2.14
import HidTool 1.0

/*
 * Fluent 2 status badge: a small rounded pill with a status dot.
 */
Rectangle {
    id: badge

    property bool active: false
    property string activeText: qsTr("Connected")
    property string inactiveText: qsTr("Disconnected")

    implicitWidth: row.implicitWidth + Theme.spaceM
    implicitHeight: 22
    radius: Theme.radiusMedium
    color: badge.active ? Theme.successBackground : Theme.subtleBackground

    Behavior on color {
        ColorAnimation {
            duration: 180
            easing.type: Easing.OutCubic
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Theme.spaceXS

        Rectangle {
            id: dot
            width: 5
            height: 5
            radius: 2.5
            anchors.verticalCenter: parent.verticalCenter
            color: badge.active ? Theme.success : Theme.foreground3

            Behavior on color {
                ColorAnimation {
                    duration: 180
                    easing.type: Easing.OutCubic
                }
            }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: badge.active ? badge.activeText : badge.inactiveText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSizeCaption + 1
            font.weight: Font.DemiBold
            color: badge.active ? Theme.success : Theme.foreground3

            Behavior on color {
                ColorAnimation {
                    duration: 180
                    easing.type: Easing.OutCubic
                }
            }
        }
    }

    // Breathe the status dot a few times when a device connects.
    SequentialAnimation {
        id: pulse
        loops: 3

        NumberAnimation {
            target: dot
            property: "opacity"
            from: 1
            to: 0.35
            duration: 700
            easing.type: Easing.InOutSine
        }
        NumberAnimation {
            target: dot
            property: "opacity"
            from: 0.35
            to: 1
            duration: 700
            easing.type: Easing.InOutSine
        }
    }

    onActiveChanged: {
        if (badge.active) {
            pulse.restart();
        } else {
            pulse.stop();
            dot.opacity = 1;
        }
    }
}

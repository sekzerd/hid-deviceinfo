import QtQuick 2.14
import QtQuick.Controls 2.14
import HidTool 1.0

/*
 * Fluent 2 language switch.
 *
 * The label shows the language that will be activated next: "中" while the UI
 * is English and "EN" while it is Chinese. The choice is stored in AppConfig,
 * and changing it retranslates the running UI without a restart.
 */
Button {
    id: control

    readonly property bool chinese: AppConfig.language === "zh"

    implicitWidth: 34
    implicitHeight: Theme.controlHeight
    padding: 0
    hoverEnabled: true
    activeFocusOnTab: true

    scale: control.pressed ? 0.9 : 1.0
    Behavior on scale {
        NumberAnimation {
            duration: 120
            easing.type: Easing.OutCubic
        }
    }

    contentItem: Text {
        // Language names are intentionally not translated.
        text: control.chinese ? "EN" : "中"
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSizeCaption + 1
        font.weight: Font.DemiBold
        color: !control.enabled ? Theme.foregroundDisabled : control.hovered ? Theme.foreground1 : Theme.foreground2
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        Behavior on color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
            }
        }
    }

    background: Rectangle {
        radius: Theme.radiusMedium
        color: !control.enabled ? "transparent" : control.pressed ? Theme.subtlePressed : control.hovered ? Theme.subtleHover : "transparent"

        Behavior on color {
            ColorAnimation {
                duration: 120
                easing.type: Easing.OutCubic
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

    ToolTip.visible: hovered
    ToolTip.text: control.chinese ? qsTr("Switch to English") : qsTr("Switch to Chinese")
    ToolTip.delay: 600

    onClicked: {
        AppConfig.language = control.chinese ? "en" : "zh";
        AppConfig.save();
    }
}

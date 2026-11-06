import QtQuick 2.14
import QtQuick.Window 2.14
import QtQuick.Controls 2.14
import QtQuick.Layouts 1.14
import QtQml 2.14
import HidTool 1.0

Window {
    id: root

    visible: true
    width: 800
    height: 600
    minimumWidth: 800
    minimumHeight: 600
    title: qsTr("HID 设备信息")
    color: Theme.background3

    property var device: HidBackend.currentDevice
    property bool autoReadEnable: false
    property string errorMessage: ""

    Binding {
        target: Theme
        property: "dark"
        value: AppConfig.darkMode
    }

    function deviceValue(key) {
        if (!device)
            return "";
        var value = device[key];
        return value === undefined || value === null ? "" : value;
    }

    function formatHex4(value) {
        if (value === undefined || value === null || value === "")
            return "";
        var text = Number(value).toString(16).toUpperCase();
        while (text.length < 4)
            text = "0" + text;
        return text;
    }

    function displayValue(key) {
        var value = deviceValue(key);
        return value === "" || value === undefined || value === null ? "—" : value;
    }

    function reportSummary() {
        if (!device || deviceValue("path") === "")
            return "";
        return "IN " + deviceValue("inputReportLength") + "  ·  OUT " + deviceValue("outputReportLength") + "  ·  FEATURE " + deviceValue("featureReportLength");
    }

    function doRead() {
        var hex = HidBackend.readHex(50);
        if (hex.length === 0)
            return;
        editRead.append(hex);
        AppConfig.readBuffer = editRead.text;
    }

    Flickable {
        id: page
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: contentLayout.height + Theme.spaceL * 2

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded

            contentItem: Rectangle {
                implicitWidth: 6
                radius: 3
                color: Theme.stroke1
            }

            background: Rectangle {
                implicitWidth: 6
                color: "transparent"
            }
        }

        ColumnLayout {
            id: contentLayout
            x: Theme.spaceL
            y: Theme.spaceL
            width: page.width - Theme.spaceL * 2
            height: Math.max(page.height - Theme.spaceL * 2, contentLayout.implicitHeight)
            spacing: Theme.spaceS

            // ------------------------------------------------------------ //
            // Page header                                                  //
            // ------------------------------------------------------------ //
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spaceS

                Rectangle {
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 36
                    radius: Theme.radiusXLarge
                    color: Theme.brand

                    Text {
                        anchors.centerIn: parent
                        text: "HID"
                        color: Theme.foregroundOnBrand
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        font.weight: Font.Bold
                        font.letterSpacing: 0.5
                    }
                }

                ColumnLayout {
                    spacing: Theme.spaceXXS

                    Text {
                        text: qsTr("HID 设备信息")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSizeTitle3
                        font.weight: Font.DemiBold
                        color: Theme.foreground1
                    }

                    Text {
                        text: qsTr("查看 USB HID 设备详情并调试数据收发")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSizeCaption + 1
                        color: Theme.foreground3
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                RowLayout {
                    spacing: 6

                    FluentBadge {
                        Layout.alignment: Qt.AlignVCenter
                        active: root.deviceValue("path") !== ""
                    }

                    ThemeToggle {
                        Layout.alignment: Qt.AlignVCenter
                        onClicked: {
                            AppConfig.darkMode = !AppConfig.darkMode;
                            AppConfig.save();
                        }
                    }
                }
            }

            // ------------------------------------------------------------ //
            // Device selection                                             //
            // ------------------------------------------------------------ //
            FluentCard {
                Layout.fillWidth: true

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    FluentComboBox {
                        id: deviceBox
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        model: HidBackend.devices
                        textRole: "path"
                        onActivated: HidBackend.openDevice(currentIndex)
                    }

                    FluentButton {
                        text: qsTr("重新加载")
                        variant: "secondary"
                        onClicked: HidBackend.refresh()
                    }

                    Rectangle {
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: 18
                        Layout.alignment: Qt.AlignVCenter
                        color: Theme.stroke2
                    }

                    Text {
                        text: "VID"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSizeCaption
                        color: Theme.foreground3
                        Layout.alignment: Qt.AlignVCenter
                    }

                    FluentTextField {
                        Layout.preferredWidth: 82
                        text: AppConfig.vid
                        onTextEdited: AppConfig.vid = text
                    }

                    Text {
                        text: "PID"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSizeCaption
                        color: Theme.foreground3
                        Layout.alignment: Qt.AlignVCenter
                    }

                    FluentTextField {
                        Layout.preferredWidth: 82
                        text: AppConfig.pid
                        onTextEdited: AppConfig.pid = text
                    }

                    FluentButton {
                        text: qsTr("查找设备")
                        variant: "primary"
                        onClicked: HidBackend.refreshByVidPid(AppConfig.vid, AppConfig.pid)
                    }
                }
            }

            // ------------------------------------------------------------ //
            // Device information                                           //
            // ------------------------------------------------------------ //
            FluentCard {
                Layout.fillWidth: true
                title: qsTr("设备信息")

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.spaceS

                        Text {
                            Layout.preferredWidth: 64
                            text: qsTr("设备路径")
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSizeBody
                            color: Theme.foreground3
                            verticalAlignment: Text.AlignVCenter
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            implicitHeight: 28
                            radius: Theme.radiusMedium
                            color: Theme.background3

                            Text {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                text: root.displayValue("path")
                                font.family: Theme.monoFontFamily
                                font.pixelSize: 11
                                color: Theme.foreground1
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideMiddle
                            }
                        }
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        columnSpacing: Theme.spaceM
                        rowSpacing: 4

                        InfoLabel {
                            text: "VID"
                        }
                        InfoValue {
                            text: root.formatHex4(root.deviceValue("vendorId"))
                        }

                        InfoLabel {
                            text: "PID"
                        }
                        InfoValue {
                            text: root.formatHex4(root.deviceValue("productId"))
                        }

                        InfoLabel {
                            text: qsTr("产品名称")
                        }
                        InfoValue {
                            text: root.displayValue("product")
                        }

                        InfoLabel {
                            text: qsTr("制造商")
                        }
                        InfoValue {
                            text: root.displayValue("manufacturer")
                        }

                        InfoLabel {
                            text: qsTr("接口号")
                        }
                        InfoValue {
                            text: root.deviceValue("interfaceNumber")
                        }

                        InfoLabel {
                            text: qsTr("版本号")
                        }
                        InfoValue {
                            text: root.deviceValue("releaseNumber")
                        }

                        InfoLabel {
                            text: qsTr("用途")
                        }
                        InfoValue {
                            text: root.deviceValue("usage")
                        }

                        InfoLabel {
                            text: qsTr("用途页")
                        }
                        InfoValue {
                            text: root.deviceValue("usagePage")
                        }

                        InfoLabel {
                            text: qsTr("序列号")
                        }
                        InfoValue {
                            text: root.displayValue("serialNumber")
                        }

                        InfoLabel {
                            text: qsTr("报告长度")
                        }
                        InfoValue {
                            text: root.reportSummary()
                        }
                    }
                }
            }

            // ------------------------------------------------------------ //
            // Data transfer                                                //
            // ------------------------------------------------------------ //
            FluentCard {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 180
                title: qsTr("数据传输")

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Theme.spaceM

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: qsTr("发送")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSizeBody
                                font.weight: Font.DemiBold
                                color: Theme.foreground1
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            Text {
                                text: qsTr("十六进制，空格分隔")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSizeCaption
                                color: Theme.foreground3
                            }
                        }

                        FluentTextArea {
                            id: editWrite
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredHeight: 72
                            Layout.minimumHeight: 56
                            placeholderText: qsTr("例如 01 02 0A")
                            text: AppConfig.writeBuffer
                            onTextChanged: AppConfig.writeBuffer = text
                        }

                        RowLayout {
                            Layout.fillWidth: true

                            Item {
                                Layout.fillWidth: true
                            }

                            FluentButton {
                                text: qsTr("发送")
                                variant: "primary"
                                onClicked: {
                                    if (editWrite.text.trim().length === 0)
                                        return;
                                    HidBackend.writeHex(editWrite.text);
                                }
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        Layout.topMargin: 2
                        Layout.bottomMargin: 2
                        color: Theme.stroke2
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 6

                        RowLayout {
                            Layout.fillWidth: true

                            Text {
                                text: qsTr("接收")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSizeBody
                                font.weight: Font.DemiBold
                                color: Theme.foreground1
                            }

                            Item {
                                Layout.fillWidth: true
                            }

                            Text {
                                text: qsTr("只读")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSizeCaption
                                color: Theme.foreground3
                            }
                        }

                        FluentTextArea {
                            id: editRead
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredHeight: 72
                            Layout.minimumHeight: 56
                            readOnly: true
                            text: AppConfig.readBuffer
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.spaceS

                            Item {
                                Layout.fillWidth: true
                            }

                            FluentCheckBox {
                                text: qsTr("自动读取")
                                onCheckedChanged: root.autoReadEnable = checked
                            }

                            FluentButton {
                                text: qsTr("读取")
                                variant: "secondary"
                                onClicked: root.doRead()
                            }
                        }
                    }
                }
            }
        }
    }

    Timer {
        id: autoReadTimer
        interval: 100
        repeat: true
        running: root.autoReadEnable
        onTriggered: root.doRead()
    }

    // Fluent 2 style notification toast for backend errors.
    Rectangle {
        id: errorToast
        z: 100
        visible: root.errorMessage !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Theme.spaceL
        width: Math.min(parent.width - Theme.spaceL * 2, 640)
        implicitHeight: toastRow.implicitHeight + Theme.spaceS * 2
        radius: Theme.radiusLarge
        color: Theme.dangerBackground
        border.width: 1
        border.color: Theme.dangerBorder

        RowLayout {
            id: toastRow
            anchors.fill: parent
            anchors.margins: Theme.spaceS
            spacing: 6

            Text {
                text: "\u26A0"
                font.pixelSize: Theme.fontSizeBody
                color: Theme.danger
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                Layout.fillWidth: true
                text: root.errorMessage
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSizeCaption
                color: Theme.danger
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }

            Rectangle {
                Layout.preferredWidth: 20
                Layout.preferredHeight: 20
                Layout.alignment: Qt.AlignVCenter
                radius: Theme.radiusMedium
                color: closeArea.containsMouse ? Theme.dangerHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "\u2715"
                    font.pixelSize: 11
                    color: Theme.danger
                }

                MouseArea {
                    id: closeArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.errorMessage = ""
                }
            }
        }
    }

    Timer {
        id: errorTimer
        interval: 8000
        running: root.errorMessage !== ""
        onTriggered: root.errorMessage = ""
    }

    Connections {
        target: HidBackend

        onDevicesReloaded: {
            root.errorMessage = "";
            if (deviceBox.count > 0) {
                deviceBox.currentIndex = 0;
                HidBackend.openDevice(0);
            } else {
                HidBackend.closeDevice();
            }
        }

        onCurrentDeviceChanged: {
            if (HidBackend.currentDevice.path)
                root.errorMessage = "";
        }

        onErrorOccurred: root.errorMessage = message
    }

    Component.onCompleted: HidBackend.refresh()

    onClosing: AppConfig.save()
}

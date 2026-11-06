import QtQuick 2.14
import QtQuick.Layouts 1.14
import HidTool 1.0

Text {
    Layout.fillWidth: true
    Layout.minimumWidth: 0
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSizeBody
    color: Theme.foreground1
    verticalAlignment: Text.AlignVCenter
    elide: Text.ElideRight
}

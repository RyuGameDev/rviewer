import QtQuick
import QtQuick.Controls.Basic
AbstractButton {
    id: button
    required property string glyph
    required property string description
    property int extent: 32
    width: extent; height: extent
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    Accessible.name: description
    ToolTip.visible: hovered && !pressed
    ToolTip.delay: 650
    ToolTip.text: description
    background: Rectangle {
        radius: 4
        color: button.down ? "#52ffffff" : (button.hovered ? "#29ffffff" : "transparent")
    }
    contentItem: Item {
        Image {
            anchors.centerIn: parent
            width: Math.min(18, button.width * 0.68); height: width
            source: "qrc:/assets/icons/" + button.glyph + ".svg"
            sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
            opacity: button.enabled ? 1 : 0.36
        }
    }
}
